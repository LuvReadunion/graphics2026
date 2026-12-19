#include "viewer.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

typedef struct {
    char name[96];
    Vec3 diffuse, emission;
} Material;

typedef struct {
    Vec3 *data;
    int count, capacity;
} VectorList;

typedef struct { int position, normal; } Corner;

static BOOL appendVector(VectorList *list, Vec3 value)
{
    if (list->count >= 4000000) return FALSE;
    if (list->count == list->capacity) {
        int capacity = list->capacity ? list->capacity * 2 : 1024;
        Vec3 *next = realloc(list->data, (size_t)capacity * sizeof *next);
        if (!next) return FALSE;
        list->data = next;
        list->capacity = capacity;
    }
    list->data[list->count++] = value;
    return TRUE;
}

static BOOL vector(const char *s, Vec3 *value)
{
    return s && sscanf_s(s, "%f %f %f", &value->x, &value->y, &value->z) == 3 &&
           fabsf(value->x) <= 1e9f && fabsf(value->y) <= 1e9f && fabsf(value->z) <= 1e9f;
}

static float maximum(Vec3 v) { return fmaxf(v.x, fmaxf(v.y, v.z)); }

// Only a sibling MTL is read. Unknown or missing materials use the default color.
static int readMaterials(const wchar_t *obj, const char *name, Material *materials, int limit)
{
    if (!name || strpbrk(name, "/\\:")) return 0;
    wchar_t file[2048], leaf[256];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name, -1, leaf, 256)) return 0;
    const wchar_t *ext = wcsrchr(leaf, L'.');
    if (!ext || _wcsicmp(ext, L".mtl") != 0) return 0;
    size_t dir = wcslen(obj);
    while (dir && obj[dir-1] != L'\\' && obj[dir-1] != L'/') --dir;
    if (dir + wcslen(leaf) >= 2048) return 0;
    wmemcpy(file, obj, dir);
    wcscpy_s(file + dir, 2048 - dir, leaf);
    FILE *input = NULL;
    if (_wfopen_s(&input, file, L"rb")) return 0;
    char line[1024];
    int count = 0;
    while (fgets(line, sizeof line, input)) {
        char *rest = NULL;
        char *word = strtok_s(line, " \t\r\n", &rest);
        if (!word) continue;
        if (!strcmp(word, "newmtl")) {
            char *id = strtok_s(NULL, " \t\r\n", &rest);
            if (count == limit || !id || strlen(id) >= sizeof materials[0].name) break;
            Material *mat = &materials[count++];
            *mat = (Material){.diffuse = {0.76f, 0.78f, 0.81f}};
            strcpy_s(mat->name, sizeof mat->name, id);
        } else if (count > 0) {
            Vec3 value;
            if (!vector(rest, &value)) continue;
            if (!strcmp(word, "Kd")) materials[count-1].diffuse = value;
            if (!strcmp(word, "Ke")) materials[count-1].emission = value;
        }
    }
    fclose(input);
    return count;
}

static BOOL indexOf(char **cursor, int count, int *index)
{
    char *end;
    errno = 0;
    long n = strtol(*cursor, &end, 10);
    if (end == *cursor || errno == ERANGE || !n || n > count || n < -count) return FALSE;
    *index = n > 0 ? n - 1 : count + n;
    *cursor = end;
    return TRUE;
}

static BOOL parseCorner(char *s, int positions, int texcoords, int normals, Corner *out)
{
    out->normal = -1;
    if (!indexOf(&s, positions, &out->position)) return FALSE;
    if (!*s) return TRUE;
    if (*s++ != '/') return FALSE;
    if (*s != '/') {
        int uv;
        if (!indexOf(&s, texcoords, &uv)) return FALSE;
        if (!*s) return TRUE;
    }
    return *s++ == '/' && indexOf(&s, normals, &out->normal) && !*s;
}

static BOOL triangle(Mesh *mesh, int *capacity, const Corner tri[3],
                     const Vec3 *vertices, const Vec3 *normals, const Material *mat)
{
    Vec3 a = vertices[tri[0].position];
    Vec3 b = sub(vertices[tri[1].position], a);
    Vec3 c = sub(vertices[tri[2].position], a);
    Vec3 normal = unit((Vec3){b.y*c.z - b.z*c.y, b.z*c.x - b.x*c.z, b.x*c.y - b.y*c.x});
    if (dot(normal, normal) < 0.5f) return TRUE;
    if (mesh->count >= 6000000) return FALSE;
    if (mesh->count + 3 > *capacity) {
        int size = *capacity ? *capacity * 2 : 3072;
        Vertex *next = realloc(mesh->vertices, (size_t)size * sizeof *next);
        if (!next) return FALSE;
        mesh->vertices = next;
        *capacity = size;
    }

    Vec3 color = mat->diffuse;
    float glow = fminf(1, maximum(mat->emission) / fmaxf(maximum(color), 0.001f));
    for (int i = 0; i < 3; ++i) {
        Vec3 n = tri[i].normal < 0 ? normal : normals[tri[i].normal];
        if (dot(n, n) < 0.5f) n = normal;
        mesh->vertices[mesh->count++] = (Vertex){
            vertices[tri[i].position], n, {color.x, color.y, color.z, glow}
        };
    }
    return TRUE;
}

static void centerMesh(Mesh *mesh)
{
    Vec3 low = mesh->vertices[0].position, high = low;
    for (int i = 1; i < mesh->count; ++i) {
        Vec3 p = mesh->vertices[i].position;
        low = (Vec3){fminf(low.x,p.x), fminf(low.y,p.y), fminf(low.z,p.z)};
        high = (Vec3){fmaxf(high.x,p.x), fmaxf(high.y,p.y), fmaxf(high.z,p.z)};
    }
    Vec3 center = scale(add(low, high), 0.5f);
    float radius = 0;
    for (int i = 0; i < mesh->count; ++i) {
        Vec3 p = sub(mesh->vertices[i].position, center);
        radius = fmaxf(radius, sqrtf(dot(p, p)));
        mesh->vertices[i].position = p;
    }
    for (int i = 0; i < mesh->count; ++i)
        mesh->vertices[i].position = scale(mesh->vertices[i].position, 1 / radius);
    mesh->floor = (low.y - center.y) / radius;
}

BOOL loadObj(const wchar_t *path, Mesh *mesh, wchar_t error[256])
{
    FILE *file = NULL;
    if (_wfopen_s(&file, path, L"rb")) {
        wcscpy_s(error, 256, L"无法打开 OBJ 文件，请检查文件路径。");
        return FALSE;
    }
    VectorList positions = {0}, normals = {0};
    int texcoords = 0, capacity = 0, numMaterials = 0, lineNo = 0;
    Material materials[256];
    const Material fallback = {.diffuse = {0.69f, 0.78f, 0.82f}};
    const Material *current = &fallback;
    Mesh result = {0};
    char line[32768];
    BOOL ok = FALSE;
    const char *delim = " \t\r\n";

    while (fgets(line, sizeof line, file)) {
        ++lineNo;
        if (!strchr(line, '\n') && !feof(file)) goto fail;
        line[strcspn(line, "#")] = '\0';
        char *start = line;
        if (lineNo == 1 && strncmp(line, "\xEF\xBB\xBF", 3) == 0) start += 3;
        char *rest = NULL;
        char *tag = strtok_s(start, delim, &rest);
        if (!tag) continue;
        if (!strcmp(tag, "v") || !strcmp(tag, "vn")) {
            Vec3 value;
            if (!vector(rest, &value)) goto fail;
            if (tag[1] == 'n') {
                if (!appendVector(&normals, unit(value))) goto fail;
            } else if (!appendVector(&positions, value)) goto fail;
        } else if (!strcmp(tag, "vt")) {
            if (texcoords == 4000000) goto fail;
            ++texcoords;
        } else if (!strcmp(tag, "mtllib")) {
            numMaterials = readMaterials(path, strtok_s(NULL, delim, &rest), materials, 256);
            current = &fallback;
        } else if (!strcmp(tag, "usemtl")) {
            char *name = strtok_s(NULL, delim, &rest);
            current = &fallback;
            for (int i = 0; name && i < numMaterials; ++i) {
                if (!strcmp(materials[i].name, name)) { current = &materials[i]; break; }
            }
        } else if (!strcmp(tag, "f")) {
            // A triangle fan needs only the first and the two most recent corners.
            Corner tri[3];
            int corners = 0;
            for (char *s = strtok_s(NULL, delim, &rest); s; s = strtok_s(NULL, delim, &rest)) {
                if (!parseCorner(s, positions.count, texcoords, normals.count,
                                 &tri[corners < 2 ? corners : 2])) goto fail;
                if (++corners >= 3) {
                    if (!triangle(&result, &capacity, tri, positions.data, normals.data, current)) goto fail;
                    tri[1] = tri[2];
                }
            }
            if (corners < 3) goto fail;
        }
    }
    if (ferror(file) || result.count == 0) goto fail;
    result.positions = positions.count;
    centerMesh(&result);
    *mesh = result;
    ok = TRUE;
fail:
    if (!ok) {
        swprintf_s(error, 256, L"OBJ 读取失败（第 %d 行）。请检查三角面、凸多边形、索引和文件规模。", lineNo);
        free(result.vertices);
    }
    free(positions.data);
    free(normals.data);
    fclose(file);
    return ok;
}
