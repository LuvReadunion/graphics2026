#include <windows.h>
#include <GL/freeglut.h>
#include <GL/glext.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#define PI 3.14159265358979323846f
#define BODY_COUNT 3
#define SLICES 96
#define STACKS 48
#define NEAR_PLANE 0.1f

/* The Windows OpenGL library exports 1.1 entry points directly. */
#define SHADER_API(X) \
    X(PFNGLCREATESHADERPROC, glCreateShader) \
    X(PFNGLSHADERSOURCEPROC, glShaderSource) \
    X(PFNGLCOMPILESHADERPROC, glCompileShader) \
    X(PFNGLGETSHADERIVPROC, glGetShaderiv) \
    X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) \
    X(PFNGLDELETESHADERPROC, glDeleteShader) \
    X(PFNGLCREATEPROGRAMPROC, glCreateProgram) \
    X(PFNGLATTACHSHADERPROC, glAttachShader) \
    X(PFNGLLINKPROGRAMPROC, glLinkProgram) \
    X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) \
    X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) \
    X(PFNGLDELETEPROGRAMPROC, glDeleteProgram) \
    X(PFNGLUSEPROGRAMPROC, glUseProgram) \
    X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) \
    X(PFNGLUNIFORM1IPROC, glUniform1i) \
    X(PFNGLUNIFORM1FPROC, glUniform1f) \
    X(PFNGLUNIFORM3FPROC, glUniform3f)
#define DECLARE_GL(type, name) static type name;
SHADER_API(DECLARE_GL)
#undef DECLARE_GL

typedef struct { float x, y, z; } Vec3;

typedef struct {
    const char *name;
    const wchar_t *map_path;
    Vec3 center;
    float radius, meridian, shine;
    GLuint texture;
} Body;

typedef struct {
    Vec3 eye, right, up, back;
    float half_width, half_height;
} Camera;

static Body bodies[BODY_COUNT] = {
    {"Sun",   L"assets\\sun.bmp",   {-3.50f, 0.0f,  0.0f}, 1.65f, -25.0f, 0.00f, 0},
    {"Earth", L"assets\\earth.bmp", { 0.95f, 0.0f,  0.0f}, 1.16f, -28.0f, 0.08f, 0},
    {"Moon",  L"assets\\moon.bmp",  { 3.62f, 0.0f, -0.50f}, 0.63f,  12.0f, 0.02f, 0}
};

static const Body *const sun = &bodies[0];
static GLuint program, sphere;
static GLint sun_position, emissive, lighting, shine;
static int width = 1080, height = 650;
static float yaw, pitch, distance;
static int selected = -1, lighting_enabled = 1;
static int mouse_down, dragging, press_x, press_y, last_x, last_y;
static wchar_t executable_dir[MAX_PATH];
static char diagnostic[2300];

static Vec3 subtract(Vec3 a, Vec3 b)
{
    return (Vec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

static float dot(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static float clamp(float value, float low, float high)
{
    return fmaxf(low, fminf(high, value));
}

static Camera camera(void)
{
    float s = sinf(yaw), c = cosf(yaw);
    float sp = sinf(pitch), cp = cosf(pitch);
    float aspect = (float)width / height;
    Camera view = {
        .eye = {distance * s * cp, distance * sp, distance * c * cp},
        .right = {c, 0.0f, -s},
        .up = {-s * sp, cp, -c * sp},
        .back = {s * cp, sp, c * cp},
        .half_width = 0.39f * fmaxf(1.4f, aspect),
    };
    view.half_height = view.half_width / aspect;
    return view;
}

static void set_view(Camera view)
{
    const GLfloat rotation[] = {
        view.right.x, view.up.x, view.back.x, 0.0f,
        view.right.y, view.up.y, view.back.y, 0.0f,
        view.right.z, view.up.z, view.back.z, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f,
    };
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-NEAR_PLANE * view.half_width, NEAR_PLANE * view.half_width,
              -NEAR_PLANE * view.half_height, NEAR_PLANE * view.half_height, NEAR_PLANE, 80.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(rotation);
    glTranslatef(-view.eye.x, -view.eye.y, -view.eye.z);
}

static int pick_body(int x, int y)
{
    Camera view = camera();
    float u = (2.0f * (x + 0.5f) / width - 1.0f) * view.half_width;
    float v = (1.0f - 2.0f * (y + 0.5f) / height) * view.half_height;
    Vec3 ray = {
        u * view.right.x + v * view.up.x - view.back.x,
        u * view.right.y + v * view.up.y - view.back.y,
        u * view.right.z + v * view.up.z - view.back.z,
    };
    float a = dot(ray, ray);
    float nearest = INFINITY;
    int hit = -1;

    for (int i = 0; i < BODY_COUNT; ++i) {
        Vec3 offset = subtract(view.eye, bodies[i].center);
        float b = dot(ray, offset);
        float c = dot(offset, offset) - bodies[i].radius * bodies[i].radius;
        float discriminant = b * b - a * c;
        if (discriminant < 0.0f) continue;
        float root = sqrtf(discriminant);
        float t = (-b - root) / a;
        if (t < NEAR_PLANE) t = (-b + root) / a;
        if (t >= NEAR_PLANE && t < nearest) {
            nearest = t;
            hit = i;
        }
    }
    return hit;
}

static FILE *open_asset(const wchar_t *relative_path)
{
    wchar_t path[MAX_PATH];
    if (swprintf(path, MAX_PATH, L"%ls%ls", executable_dir, relative_path) < 0) return NULL;
    return _wfopen(path, L"rb");
}

static uint32_t read_u32(const unsigned char *bytes)
{
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 |
           (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
}

/* Read uncompressed, bottom-up 24-bit BMPs. Each BGR row is padded to 4 bytes. */
static GLuint load_texture(const wchar_t *path)
{
    FILE *file = open_asset(path);
    if (!file) return 0;

    unsigned char header[54];
    GLuint texture = 0;
    if (fread(header, 1, sizeof(header), file) == sizeof(header)) {
        uint32_t offset = read_u32(header + 10);
        uint32_t w = read_u32(header + 18), h = read_u32(header + 22);
        if (header[0] == 'B' && header[1] == 'M' && read_u32(header + 14) == 40 &&
            read_u32(header + 26) == 0x00180001u && read_u32(header + 30) == 0 &&
            w > 0 && w <= 8192 && h > 0 && h <= 8192 && offset >= sizeof(header) &&
            offset <= INT32_MAX && fseek(file, (long)offset, SEEK_SET) == 0) {
            size_t stride = (3u * w + 3u) & ~3u;
            unsigned char *pixels = malloc(stride * h);
            if (pixels && fread(pixels, stride, h, file) == h) {
                glGenTextures(1, &texture);
                glBindTexture(GL_TEXTURE_2D, texture);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
                if (gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB8, (GLsizei)w, (GLsizei)h,
                                      GL_BGR, GL_UNSIGNED_BYTE, pixels) != 0) {
                    glDeleteTextures(1, &texture);
                    texture = 0;
                }
            }
            free(pixels);
        }
    }
    fclose(file);
    return texture;
}

static GLuint compile_shader(GLenum type, const wchar_t *path)
{
    FILE *file = open_asset(path);
    if (!file) {
        snprintf(diagnostic, sizeof(diagnostic), "Cannot read %ls.", path);
        return 0;
    }
    char source[8192];
    size_t length = fread(source, 1, sizeof(source) - 1, file);
    int complete = feof(file) && !ferror(file);
    fclose(file);
    if (!complete || length == 0) {
        snprintf(diagnostic, sizeof(diagnostic), "Invalid shader file %ls.", path);
        return 0;
    }
    source[length] = '\0';
    const GLchar *text = source;
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, NULL);
    glCompileShader(shader);
    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok) return shader;

    char log[2048];
    glGetShaderInfoLog(shader, sizeof(log), NULL, log);
    snprintf(diagnostic, sizeof(diagnostic), "%ls\n%s", path, log);
    glDeleteShader(shader);
    return 0;
}

static GLuint make_program(void)
{
#define LOAD_GL(type, name) \
    name = (type)(void (*)(void))glutGetProcAddress(#name); \
    if (!name) { \
        snprintf(diagnostic, sizeof(diagnostic), "OpenGL 2.1 is required (missing %s).", #name); \
        return 0; \
    }
    SHADER_API(LOAD_GL)
#undef LOAD_GL

    GLuint vertex = compile_shader(GL_VERTEX_SHADER, L"assets\\sphere.vert");
    if (!vertex) return 0;
    GLuint fragment = compile_shader(GL_FRAGMENT_SHADER, L"assets\\sphere.frag");
    if (!fragment) {
        glDeleteShader(vertex);
        return 0;
    }
    GLuint linked = glCreateProgram();
    glAttachShader(linked, vertex);
    glAttachShader(linked, fragment);
    glLinkProgram(linked);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint ok;
    glGetProgramiv(linked, GL_LINK_STATUS, &ok);
    if (ok) return linked;
    glGetProgramInfoLog(linked, sizeof(diagnostic), NULL, diagnostic);
    glDeleteProgram(linked);
    return 0;
}

static void sphere_vertex(float u, float v)
{
    float longitude = (2.0f * u - 1.0f) * PI;
    float latitude = (v - 0.5f) * PI;
    float radial = cosf(latitude);
    Vec3 normal = {radial * sinf(longitude), sinf(latitude), radial * cosf(longitude)};
    glNormal3f(normal.x, normal.y, normal.z);
    glTexCoord2f(u, v);
    glVertex3f(normal.x, normal.y, normal.z);
}

static GLuint make_sphere(void)
{
    GLuint list = glGenLists(1);
    if (!list) return 0;
    glNewList(list, GL_COMPILE);
    for (int row = 0; row < STACKS; ++row) {
        glBegin(GL_QUAD_STRIP);
        for (int column = 0; column <= SLICES; ++column) {
            float u = (float)column / SLICES;
            sphere_vertex(u, (float)row / STACKS);
            sphere_vertex(u, (float)(row + 1) / STACKS);
        }
        glEnd();
    }
    glEndList();
    return list;
}

static void draw_bodies(Camera view)
{
    Vec3 light = subtract(sun->center, view.eye);
    glUseProgram(program);
    glUniform3f(sun_position, dot(light, view.right), dot(light, view.up), dot(light, view.back));
    glUniform1i(lighting, lighting_enabled);

    for (int i = 0; i < BODY_COUNT; ++i) {
        const Body *body = &bodies[i];
        glUniform1i(emissive, body == sun);
        glUniform1f(shine, body->shine);
        glBindTexture(GL_TEXTURE_2D, body->texture);
        glPushMatrix();
        glTranslatef(body->center.x, body->center.y, body->center.z);
        glRotatef(body->meridian, 0.0f, 1.0f, 0.0f);
        glScalef(body->radius, body->radius, body->radius);
        glCallList(sphere);
        glPopMatrix();
    }
    glUseProgram(0);
}

static void draw_grid(void)
{
    const float y = -1.85f;
    const float limit = 10.0f;
    glBegin(GL_LINES);
    for (int i = -9; i <= 9; ++i) {
        float line = (float)i;
        float opacity = 0.18f * (1.0f - fabsf(line) / limit);
        glColor4f(0.24f, 0.46f, 0.60f, 0.0f); glVertex3f(-limit, y, line);
        glColor4f(0.24f, 0.46f, 0.60f, opacity); glVertex3f(0.0f, y, line);
        glVertex3f(0.0f, y, line);
        glColor4f(0.24f, 0.46f, 0.60f, 0.0f); glVertex3f(limit, y, line);

        glVertex3f(line, y, -limit);
        glColor4f(0.24f, 0.46f, 0.60f, opacity); glVertex3f(line, y, 0.0f);
        glVertex3f(line, y, 0.0f);
        glColor4f(0.24f, 0.46f, 0.60f, 0.0f); glVertex3f(line, y, limit);
    }
    glEnd();

    if (selected < 0) return;
    const Body *body = &bodies[selected];
    glColor4f(0.48f, 0.80f, 0.94f, 0.92f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < SLICES; ++i) {
        float angle = 2.0f * PI * i / SLICES;
        float r = body->radius + 0.22f;
        glVertex3f(body->center.x + r * cosf(angle), y + 0.008f,
                   body->center.z + r * sinf(angle));
    }
    glEnd();
}

static void set_screen_view(void)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void rectangle(float x1, float y1, float x2, float y2)
{
    glRectf(x1, y1, x2, y2);
}

static void draw_background(void)
{
    glBegin(GL_QUADS);
    glColor3f(0.025f, 0.042f, 0.079f);
    glVertex2i(0, 0);
    glVertex2i(width, 0);
    glColor3f(0.056f, 0.096f, 0.145f);
    glVertex2i(width, height);
    glVertex2i(0, height);
    glEnd();

    uint32_t seed = 17;
    glBegin(GL_POINTS);
    for (int i = 0; i < 125; ++i) {
        seed = 1664525u * seed + 1013904223u;
        float x = (float)(seed >> 16) / 65536.0f;
        seed = 1664525u * seed + 1013904223u;
        float y = (float)(seed >> 16) / 65536.0f;
        float alpha = 0.13f + 0.42f * (float)(seed & 255u) / 255.0f;
        glColor4f(0.55f, 0.70f, 0.90f, alpha);
        glVertex2f(x * width, y * height * 0.79f);
    }
    glEnd();
}

static void label(float x, float baseline, void *font, const char *text)
{
    glRasterPos2f(x, baseline);
    glutBitmapString(font, (const unsigned char *)text);
}

static void draw_overlay(void)
{
    const int compact = width < 650;
    const int inset = compact ? 14 : 26;
    const int footer_height = compact ? 59 : 46;
    glColor4f(0.028f, 0.048f, 0.080f, 0.94f);
    rectangle(0, 0, width, 74);
    rectangle(0, height - footer_height, width, height);

    glColor3f(0.15f, 0.25f, 0.33f);
    rectangle(0, 73, width, 74);
    rectangle(0, height - footer_height, width, height - footer_height + 1);
    glColor3f(1.0f, 0.64f, 0.26f);
    rectangle(inset, 23, inset + 3, 53);

    glColor3f(0.92f, 0.96f, 1.0f);
    label(inset + 14, 35, GLUT_BITMAP_HELVETICA_18, "Sun, Earth and Moon");
    glColor3f(0.60f, 0.71f, 0.80f);
    label(inset + 14, 54, GLUT_BITMAP_HELVETICA_12,
          lighting_enabled ? "LIGHTING ON" : "TEXTURE ONLY");

    if (width >= 335) {
        int panel_x = width - inset - 105;
        glColor3f(0.10f, 0.18f, 0.24f);
        rectangle(panel_x - 10, 14, width - inset, 60);
        glColor3f(0.64f, 0.77f, 0.85f);
        label(panel_x, 31, GLUT_BITMAP_HELVETICA_12, "SELECTED BODY");
        glColor3f(0.82f, 0.95f, 1.0f);
        label(panel_x, 51, GLUT_BITMAP_HELVETICA_18, selected < 0 ? "None" : bodies[selected].name);
    } else if (selected >= 0) {
        glColor3f(0.82f, 0.95f, 1.0f);
        label(inset + 117, 54, GLUT_BITMAP_HELVETICA_12, bodies[selected].name);
    }

    glColor3f(0.72f, 0.80f, 0.87f);
    label(inset, height - footer_height + 21, GLUT_BITMAP_HELVETICA_12,
          "Click  Select     Drag  Orbit     Wheel  Zoom");
    label(compact ? inset : inset + 264, height - footer_height + (compact ? 42 : 21),
          GLUT_BITMAP_HELVETICA_12, "L  Lighting     R  Reset     Esc  Quit");
}

static void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    set_screen_view();
    draw_background();

    Camera view = camera();
    set_view(view);
    glEnable(GL_DEPTH_TEST);
    draw_bodies(view);
    glDepthMask(GL_FALSE);
    draw_grid();
    glDepthMask(GL_TRUE);

    glDisable(GL_DEPTH_TEST);
    set_screen_view();
    draw_overlay();
    glutSwapBuffers();
}

static void reset_view(void)
{
    yaw = -0.05f;
    pitch = 0.21f;
    distance = 12.8f;
    selected = -1;
    lighting_enabled = 1;
}

static void reshape(int w, int h)
{
    width = w > 0 ? w : 1;
    height = h > 0 ? h : 1;
    glViewport(0, 0, width, height);
    glutPostRedisplay();
}

static void mouse(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) return;
    if (state == GLUT_DOWN) {
        mouse_down = 1;
        dragging = 0;
        press_x = last_x = x;
        press_y = last_y = y;
    } else if (mouse_down) {
        mouse_down = 0;
        const int footer_height = width < 650 ? 59 : 46;
        if (!dragging && x >= 0 && x < width && y >= 74 && y < height - footer_height) {
            selected = pick_body(x, y);
            glutPostRedisplay();
        }
    }
}

static void motion(int x, int y)
{
    if (!mouse_down) return;
    if (!dragging && abs(x - press_x) <= 4 && abs(y - press_y) <= 4) return;
    dragging = 1;
    yaw = remainderf(yaw - (x - last_x) * 0.007f, 2.0f * PI);
    pitch = clamp(pitch + (y - last_y) * 0.007f, -0.85f, 1.28f);
    last_x = x;
    last_y = y;
    glutPostRedisplay();
}

static void wheel(int wheel_number, int direction, int x, int y)
{
    (void)wheel_number;
    (void)x;
    (void)y;
    distance = clamp(distance * (direction > 0 ? 0.92f : 1.0f / 0.92f), 9.5f, 22.0f);
    glutPostRedisplay();
}

static void keyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;
    switch (key) {
    case 'l': case 'L': lighting_enabled = !lighting_enabled; break;
    case 'r': case 'R': reset_view(); break;
    case 27: glutLeaveMainLoop(); return;
    default: return;
    }
    glutPostRedisplay();
}

static void release_resources(void)
{
    for (int i = 0; i < BODY_COUNT; ++i) {
        if (bodies[i].texture) glDeleteTextures(1, &bodies[i].texture);
    }
    if (sphere) glDeleteLists(sphere, 1);
    if (program) glDeleteProgram(program);
}

static int init_scene(void)
{
    DWORD length = GetModuleFileNameW(NULL, executable_dir, MAX_PATH);
    if (!length || length >= MAX_PATH) {
        snprintf(diagnostic, sizeof(diagnostic), "Cannot resolve the executable directory.");
        return 0;
    }
    wchar_t *separator = wcsrchr(executable_dir, L'\\');
    if (!separator) {
        snprintf(diagnostic, sizeof(diagnostic), "Cannot resolve the asset directory.");
        return 0;
    }
    separator[1] = L'\0';

    program = make_program();
    if (!program) return 0;
    sun_position = glGetUniformLocation(program, "sunPositionEye");
    emissive = glGetUniformLocation(program, "emissive");
    lighting = glGetUniformLocation(program, "lightingEnabled");
    shine = glGetUniformLocation(program, "shine");
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "surfaceMap"), 0);
    glUseProgram(0);

    for (int i = 0; i < BODY_COUNT; ++i) {
        bodies[i].texture = load_texture(bodies[i].map_path);
        if (!bodies[i].texture) {
            snprintf(diagnostic, sizeof(diagnostic), "Cannot load %ls (24-bit BMP).", bodies[i].map_path);
            return 0;
        }
    }
    sphere = make_sphere();
    if (!sphere) {
        snprintf(diagnostic, sizeof(diagnostic), "Cannot allocate the sphere mesh.");
        return 0;
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_MULTISAMPLE);
    reset_view();
    return 1;
}

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_MULTISAMPLE);
    glutInitWindowSize(width, height);
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
    int window = glutCreateWindow("Sun, Earth and Moon | Experiment 2");
    if (!init_scene()) {
        fprintf(stderr, "%s\n", diagnostic);
        MessageBoxA(NULL, diagnostic, "Experiment 2", MB_ICONERROR);
        release_resources();
        glutDestroyWindow(window);
        return EXIT_FAILURE;
    }

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutMouseWheelFunc(wheel);
    glutKeyboardFunc(keyboard);
    glutCloseFunc(release_resources);
    glutMainLoop();
    return EXIT_SUCCESS;
}
