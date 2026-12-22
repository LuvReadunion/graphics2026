#include <GLFW/glfw3.h>
#include <math.h>
#include <stdio.h>

#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif

#define PI_F 3.14159265358979323846f

typedef struct {
    GLfloat x;
    GLfloat y;
    GLfloat z;
} Vec3;

/* 全局窗口句柄与交互状态 */
static GLFWwindow *g_window = NULL;

static float  g_rotX = 16.0f;
static float  g_rotY = -32.0f;
static float  g_distance = 4.6f;
static int    g_dragging = 0;
static double g_lastX = 0.0;
static double g_lastY = 0.0;

static int    g_showWireframe = 0;
static int    g_autoRotate = 0;
static double g_lastFrameTime = 0.0;

static Vec3 v3(GLfloat x, GLfloat y, GLfloat z)
{
    Vec3 r = {x, y, z};
    return r;
}

static Vec3 v3Sub(Vec3 a, Vec3 b)
{
    return v3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static Vec3 v3Cross(Vec3 a, Vec3 b)
{
    return v3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

static float v3Dot(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static Vec3 v3Normalize(Vec3 v)
{
    float len = sqrtf(v3Dot(v, v));
    if (len > 1e-6f)
    {
        v.x /= len;
        v.y /= len;
        v.z /= len;
    }
    return v;
}

/* 绘制三角形并依据朝外参考向量同步校正法线方向与逆时针绕序 */
static void emitTri(Vec3 a, Vec3 b, Vec3 c, Vec3 outwardHint, int solidMode)
{
    Vec3 n = v3Cross(v3Sub(b, a), v3Sub(c, a));
    int flip = (v3Dot(n, outwardHint) < 0.0f);
    if (flip)
    {
        n = v3(-n.x, -n.y, -n.z);
    }

    if (solidMode)
    {
        n = v3Normalize(n);
        glNormal3f(n.x, n.y, n.z);
    }

    glBegin(GL_TRIANGLES);
        glVertex3f(a.x, a.y, a.z);
        if (flip)
        {
            glVertex3f(c.x, c.y, c.z);
            glVertex3f(b.x, b.y, b.z);
        }
        else
        {
            glVertex3f(b.x, b.y, b.z);
            glVertex3f(c.x, c.y, c.z);
        }
    glEnd();
}

/* 绘制四边形并依据朝外参考向量同步校正法线方向与逆时针绕序 */
static void emitQuad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 outwardHint, int solidMode)
{
    Vec3 n = v3Cross(v3Sub(b, a), v3Sub(c, a));
    int flip = (v3Dot(n, outwardHint) < 0.0f);
    if (flip)
    {
        n = v3(-n.x, -n.y, -n.z);
    }

    if (solidMode)
    {
        n = v3Normalize(n);
        glNormal3f(n.x, n.y, n.z);
    }

    glBegin(GL_QUADS);
        glVertex3f(a.x, a.y, a.z);
        if (flip)
        {
            glVertex3f(d.x, d.y, d.z);
            glVertex3f(c.x, c.y, c.z);
            glVertex3f(b.x, b.y, b.z);
        }
        else
        {
            glVertex3f(b.x, b.y, b.z);
            glVertex3f(c.x, c.y, c.z);
            glVertex3f(d.x, d.y, d.z);
        }
    glEnd();
}

/* 绘制沿指定轴线的低多边形棱柱（用于桅杆、横桁） */
static void drawPrism(Vec3 p0, Vec3 p1, float r0, float r1, int sides, Vec3 color, int solidMode)
{
    Vec3 axis = v3Sub(p1, p0);
    Vec3 dir = v3Normalize(axis);
    Vec3 ref = (fabsf(dir.y) < 0.9f) ? v3(0.0f, 1.0f, 0.0f) : v3(1.0f, 0.0f, 0.0f);
    Vec3 u = v3Normalize(v3Cross(dir, ref));
    Vec3 w = v3Normalize(v3Cross(dir, u));

    if (solidMode)
    {
        glColor3f(color.x, color.y, color.z);
    }

    for (int i = 0; i < sides; ++i)
    {
        float a0 = 2.0f * PI_F * (float)i / (float)sides;
        float a1 = 2.0f * PI_F * (float)(i + 1) / (float)sides;
        float am = 0.5f * (a0 + a1);

        Vec3 dir0 = v3(u.x * cosf(a0) + w.x * sinf(a0),
                       u.y * cosf(a0) + w.y * sinf(a0),
                       u.z * cosf(a0) + w.z * sinf(a0));
        Vec3 dir1 = v3(u.x * cosf(a1) + w.x * sinf(a1),
                       u.y * cosf(a1) + w.y * sinf(a1),
                       u.z * cosf(a1) + w.z * sinf(a1));
        Vec3 hint = v3(u.x * cosf(am) + w.x * sinf(am),
                       u.y * cosf(am) + w.y * sinf(am),
                       u.z * cosf(am) + w.z * sinf(am));

        Vec3 b0 = v3(p0.x + dir0.x * r0, p0.y + dir0.y * r0, p0.z + dir0.z * r0);
        Vec3 b1 = v3(p0.x + dir1.x * r0, p0.y + dir1.y * r0, p0.z + dir1.z * r0);
        Vec3 t1 = v3(p1.x + dir1.x * r1, p1.y + dir1.y * r1, p1.z + dir1.z * r1);
        Vec3 t0 = v3(p1.x + dir0.x * r1, p1.y + dir0.y * r1, p1.z + dir0.z * r1);

        emitQuad(b0, b1, t1, t0, hint, solidMode);
        emitTri(p0, b1, b0, v3(-dir.x, -dir.y, -dir.z), solidMode);
        emitTri(p1, t0, t1, dir, solidMode);
    }
}

/* 绘制船体：4 截面流线型双色低多边形船身、木质甲板、稳向龙骨与船舵 */
static void drawHull(int solidMode)
{
    /* 沿 X 轴（船尾 -> 船头）共 4 个截面 */
    const float sx[4] = {-1.08f, -0.35f,  0.48f,  1.28f};
    /* 上舷缘（甲板边）高度与半宽 */
    const float topY[4] = {-0.26f, -0.30f, -0.24f, -0.08f};
    const float topW[4] = { 0.34f,  0.48f,  0.42f,  0.00f};
    /* 水线折棱高度与半宽 */
    const float midY[4] = {-0.50f, -0.54f, -0.49f, -0.36f};
    const float midW[4] = { 0.27f,  0.40f,  0.32f,  0.00f};
    /* 船底龙骨线高度与半宽 */
    const float botY[4] = {-0.64f, -0.68f, -0.63f, -0.52f};
    const float botW[4] = { 0.14f,  0.20f,  0.14f,  0.00f};

    /* 1. 左右两舷上层（深海军蓝）与下层（赭红船底） */
    for (int side = -1; side <= 1; side += 2)
    {
        float s = (float)side;

        /* 上层船舷（海军蓝） */
        if (solidMode) glColor3f(0.16f, 0.30f, 0.49f);
        for (int i = 0; i < 3; ++i)
        {
            Vec3 t0 = v3(sx[i],     topY[i],     s * topW[i]);
            Vec3 t1 = v3(sx[i + 1], topY[i + 1], s * topW[i + 1]);
            Vec3 m1 = v3(sx[i + 1], midY[i + 1], s * midW[i + 1]);
            Vec3 m0 = v3(sx[i],     midY[i],     s * midW[i]);
            emitQuad(t0, t1, m1, m0, v3(i == 2 ? 0.35f : 0.0f, 0.10f, s), solidMode);
        }

        /* 下层船底斜板（暖赭红） */
        if (solidMode) glColor3f(0.68f, 0.25f, 0.21f);
        for (int i = 0; i < 3; ++i)
        {
            Vec3 m0 = v3(sx[i],     midY[i],     s * midW[i]);
            Vec3 m1 = v3(sx[i + 1], midY[i + 1], s * midW[i + 1]);
            Vec3 b1 = v3(sx[i + 1], botY[i + 1], s * botW[i + 1]);
            Vec3 b0 = v3(sx[i],     botY[i],     s * botW[i]);
            emitQuad(m0, m1, b1, b0, v3(i == 2 ? 0.30f : 0.0f, -0.45f, s), solidMode);
        }
    }

    /* 2. 平坦船底板（赭红色） */
    if (solidMode) glColor3f(0.58f, 0.21f, 0.18f);
    for (int i = 0; i < 2; ++i)
    {
        Vec3 bl0 = v3(sx[i],     botY[i],     -botW[i]);
        Vec3 br0 = v3(sx[i],     botY[i],      botW[i]);
        Vec3 br1 = v3(sx[i + 1], botY[i + 1],  botW[i + 1]);
        Vec3 bl1 = v3(sx[i + 1], botY[i + 1], -botW[i + 1]);
        emitQuad(bl0, br0, br1, bl1, v3(0.0f, -1.0f, 0.0f), solidMode);
    }
    emitTri(v3(sx[2], botY[2], -botW[2]),
            v3(sx[2], botY[2],  botW[2]),
            v3(sx[3], botY[3],  0.0f),
            v3(0.0f, -1.0f, 0.0f), solidMode);

    /* 3. 船尾封板（分上下两块与船舷呼应） */
    if (solidMode) glColor3f(0.14f, 0.26f, 0.43f);
    emitQuad(v3(sx[0], topY[0], -topW[0]),
             v3(sx[0], topY[0],  topW[0]),
             v3(sx[0], midY[0],  midW[0]),
             v3(sx[0], midY[0], -midW[0]),
             v3(-1.0f, 0.0f, 0.0f), solidMode);

    if (solidMode) glColor3f(0.62f, 0.23f, 0.19f);
    emitQuad(v3(sx[0], midY[0], -midW[0]),
             v3(sx[0], midY[0],  midW[0]),
             v3(sx[0], botY[0],  botW[0]),
             v3(sx[0], botY[0], -botW[0]),
             v3(-1.0f, 0.0f, 0.0f), solidMode);

    /* 4. 浅橡木色甲板（无缝封闭上表面） */
    if (solidMode) glColor3f(0.82f, 0.66f, 0.45f);
    for (int i = 0; i < 2; ++i)
    {
        Vec3 tl0 = v3(sx[i],     topY[i],     -topW[i]);
        Vec3 tr0 = v3(sx[i],     topY[i],      topW[i]);
        Vec3 tr1 = v3(sx[i + 1], topY[i + 1],  topW[i + 1]);
        Vec3 tl1 = v3(sx[i + 1], topY[i + 1], -topW[i + 1]);
        emitQuad(tl0, tl1, tr1, tr0, v3(0.0f, 1.0f, 0.0f), solidMode);
    }
    emitTri(v3(sx[2], topY[2], -topW[2]),
            v3(sx[3], topY[3],  0.0f),
            v3(sx[2], topY[2],  topW[2]),
            v3(0.0f, 1.0f, 0.0f), solidMode);

    /* 5. 船底龙骨鳍（增强仰视与侧视轮廓辨识度） */
    {
        const float kw = 0.032f;
        Vec3 k0 = v3(-0.32f, -0.66f, 0.0f);
        Vec3 k1 = v3( 0.28f, -0.64f, 0.0f);
        Vec3 k2 = v3( 0.08f, -0.94f, 0.0f);
        Vec3 k3 = v3(-0.26f, -0.94f, 0.0f);

        if (solidMode) glColor3f(0.46f, 0.17f, 0.15f);
        for (int side = -1; side <= 1; side += 2)
        {
            float z = (float)side * kw;
            emitQuad(v3(k0.x, k0.y, z), v3(k1.x, k1.y, z),
                     v3(k2.x, k2.y, z), v3(k3.x, k3.y, z),
                     v3(0.0f, 0.0f, (float)side), solidMode);
        }
        emitQuad(v3(k1.x, k1.y, -kw), v3(k1.x, k1.y, kw),
                 v3(k2.x, k2.y,  kw), v3(k2.x, k2.y, -kw),
                 v3(1.0f, -0.4f, 0.0f), solidMode);
        emitQuad(v3(k3.x, k3.y, -kw), v3(k3.x, k3.y, kw),
                 v3(k0.x, k0.y,  kw), v3(k0.x, k0.y, -kw),
                 v3(-1.0f, 0.0f, 0.0f), solidMode);
        emitQuad(v3(k3.x, k3.y, -kw), v3(k2.x, k2.y, -kw),
                 v3(k2.x, k2.y,  kw), v3(k3.x, k3.y,  kw),
                 v3(0.0f, -1.0f, 0.0f), solidMode);
    }

    /* 6. 船尾舵片 */
    {
        const float rw = 0.022f;
        Vec3 r0 = v3(-0.98f, -0.60f, 0.0f);
        Vec3 r1 = v3(-0.80f, -0.62f, 0.0f);
        Vec3 r2 = v3(-0.86f, -0.84f, 0.0f);
        Vec3 r3 = v3(-1.02f, -0.82f, 0.0f);

        if (solidMode) glColor3f(0.40f, 0.24f, 0.14f);
        for (int side = -1; side <= 1; side += 2)
        {
            float z = (float)side * rw;
            emitQuad(v3(r0.x, r0.y, z), v3(r1.x, r1.y, z),
                     v3(r2.x, r2.y, z), v3(r3.x, r3.y, z),
                     v3(0.0f, 0.0f, (float)side), solidMode);
        }
        emitQuad(v3(r3.x, r3.y, -rw), v3(r2.x, r2.y, -rw),
                 v3(r2.x, r2.y,  rw), v3(r3.x, r3.y,  rw),
                 v3(0.0f, -1.0f, 0.0f), solidMode);
        emitQuad(v3(r0.x, r0.y, -rw), v3(r0.x, r0.y,  rw),
                 v3(r3.x, r3.y,  rw), v3(r3.x, r3.y, -rw),
                 v3(-1.0f, 0.0f, 0.0f), solidMode);
    }
}

/* 绘制中后部梯形船舱、胡桃木舱顶与舷窗 */
static void drawCabin(int solidMode)
{
    const float x0 = -0.80f, x1 = -0.06f;
    const float tx0 = -0.74f, tx1 = -0.14f;
    const float yb = -0.30f, yt = -0.04f;
    const float wb = 0.27f, wt = 0.22f;

    /* 乳白色舱壁（前、后、左、右四面微斜梯形墙） */
    if (solidMode) glColor3f(0.95f, 0.94f, 0.91f);
    /* 右舷 (+Z) */
    emitQuad(v3(x0, yb, wb), v3(x1, yb, wb), v3(tx1, yt, wt), v3(tx0, yt, wt),
             v3(0.0f, 0.2f, 1.0f), solidMode);
    /* 左舷 (-Z) */
    emitQuad(v3(x1, yb, -wb), v3(x0, yb, -wb), v3(tx0, yt, -wt), v3(tx1, yt, -wt),
             v3(0.0f, 0.2f, -1.0f), solidMode);
    /* 前壁 (+X) */
    emitQuad(v3(x1, yb, wb), v3(x1, yb, -wb), v3(tx1, yt, -wt), v3(tx1, yt, wt),
             v3(1.0f, 0.2f, 0.0f), solidMode);
    /* 后壁 (-X) */
    emitQuad(v3(x0, yb, -wb), v3(x0, yb, wb), v3(tx0, yt, wt), v3(tx0, yt, -wt),
             v3(-1.0f, 0.2f, 0.0f), solidMode);

    /* 略微挑檐的胡桃木舱顶 */
    if (solidMode) glColor3f(0.56f, 0.35f, 0.20f);
    {
        const float rx0 = tx0 - 0.03f, rx1 = tx1 + 0.03f;
        const float rw = wt + 0.025f;
        const float ry0 = yt, ry1 = yt + 0.035f;

        emitQuad(v3(rx0, ry1, -rw), v3(rx1, ry1, -rw), v3(rx1, ry1, rw), v3(rx0, ry1, rw),
                 v3(0.0f, 1.0f, 0.0f), solidMode);
        emitQuad(v3(rx0, ry0,  rw), v3(rx1, ry0,  rw), v3(rx1, ry1, rw), v3(rx0, ry1, rw),
                 v3(0.0f, 0.0f, 1.0f), solidMode);
        emitQuad(v3(rx1, ry0, -rw), v3(rx0, ry0, -rw), v3(rx0, ry1, -rw), v3(rx1, ry1, -rw),
                 v3(0.0f, 0.0f, -1.0f), solidMode);
        emitQuad(v3(rx1, ry0,  rw), v3(rx1, ry0, -rw), v3(rx1, ry1, -rw), v3(rx1, ry1, rw),
                 v3(1.0f, 0.0f, 0.0f), solidMode);
        emitQuad(v3(rx0, ry0, -rw), v3(rx0, ry0,  rw), v3(rx0, ry1,  rw), v3(rx0, ry1, -rw),
                 v3(-1.0f, 0.0f, 0.0f), solidMode);
    }

    /* 两侧舷窗（深蓝玻璃，略微外偏移 0.012 防共面闪烁） */
    if (solidMode)
    {
        glColor3f(0.15f, 0.28f, 0.44f);
        const float winX[2][2] = {{-0.64f, -0.46f}, {-0.38f, -0.20f}};
        const float wy0 = -0.21f, wy1 = -0.11f;
        for (int side = -1; side <= 1; side += 2)
        {
            float s = (float)side;
            float z0 = s * (wb + (wt - wb) * ((wy0 - yb) / (yt - yb)) + 0.010f);
            float z1 = s * (wb + (wt - wb) * ((wy1 - yb) / (yt - yb)) + 0.010f);
            for (int w = 0; w < 2; ++w)
            {
                emitQuad(v3(winX[w][0], wy0, z0),
                         v3(winX[w][1], wy0, z0),
                         v3(winX[w][1], wy1, z1),
                         v3(winX[w][0], wy1, z1),
                         v3(0.0f, 0.15f, s), solidMode);
            }
        }
    }
}

/* 绘制带鼓风弧度的低多边形主帆、前三角帆与桅顶三角旗 */
static void drawSailsAndRigging(int solidMode)
{
    /* 主桅杆与水平横桁 */
    drawPrism(v3(0.14f, -0.28f, 0.0f), v3(0.14f, 1.44f, 0.0f),
              0.036f, 0.022f, 8, v3(0.46f, 0.30f, 0.17f), solidMode);
    drawPrism(v3(0.14f, 0.06f, 0.0f), v3(-0.96f, 0.06f, 0.0f),
              0.022f, 0.018f, 6, v3(0.48f, 0.32f, 0.18f), solidMode);

    /* 1. 主帆（5 行 x 4 列曲面网格，向 +Z 方向鼓风弯曲） */
    {
        const int rows = 5;
        const int cols = 4;
        Vec3 grid[6][5];

        for (int r = 0; r <= rows; ++r)
        {
            float v = (float)r / (float)rows; /* 0 = 横桁底边, 1 = 桅顶 */
            float y = 0.10f + v * 1.24f;
            float xFront = 0.11f;
            float xBack = -0.94f + v * (0.11f - (-0.94f)); /* 顶部收尖到桅杆 */
            float rowBulge = sinf(v * PI_F);

            for (int c = 0; c <= cols; ++c)
            {
                float u = (float)c / (float)cols;
                float x = xFront + u * (xBack - xFront);
                float bulge = 0.22f * sinf(u * PI_F) * rowBulge * (1.0f - 0.15f * v);
                grid[r][c] = v3(x, y, bulge);
            }
        }

        for (int r = 0; r < rows; ++r)
        {
            /* 第 2 层主帆使用珊瑚红航海条纹，其余为暖象牙白 */
            if (solidMode)
            {
                if (r == 1)
                    glColor3f(0.84f, 0.26f, 0.22f);
                else
                    glColor3f(0.97f, 0.95f, 0.90f);
            }

            for (int c = 0; c < cols; ++c)
            {
                if (r == rows - 1)
                {
                    /* 最顶层收敛为三角面 */
                    emitTri(grid[r][c], grid[r][c + 1], grid[r + 1][0],
                            v3(0.0f, 0.2f, 1.0f), solidMode);
                }
                else
                {
                    emitQuad(grid[r][c], grid[r][c + 1], grid[r + 1][c + 1], grid[r + 1][c],
                             v3(0.0f, 0.1f, 1.0f), solidMode);
                }
            }
        }
    }

    /* 2. 前三角帆（Jib，从桅杆上部拉向船头尖端，带柔和鼓风） */
    {
        const int rows = 4;
        const int cols = 3;
        Vec3 grid[5][4];

        Vec3 topPt   = v3(0.16f,  1.26f, 0.0f);
        Vec3 bowPt   = v3(1.22f, -0.06f, 0.0f);
        Vec3 innerPt = v3(0.24f,  0.04f, 0.0f);

        for (int r = 0; r <= rows; ++r)
        {
            float v = (float)r / (float)rows;
            Vec3 leftEdge  = v3(innerPt.x + v * (topPt.x - innerPt.x),
                                innerPt.y + v * (topPt.y - innerPt.y), 0.0f);
            Vec3 rightEdge = v3(bowPt.x   + v * (topPt.x - bowPt.x),
                                bowPt.y   + v * (topPt.y - bowPt.y), 0.0f);
            float rowBulge = sinf(v * PI_F);

            for (int c = 0; c <= cols; ++c)
            {
                float u = (float)c / (float)cols;
                float x = leftEdge.x + u * (rightEdge.x - leftEdge.x);
                float y = leftEdge.y + u * (rightEdge.y - leftEdge.y);
                float z = 0.16f * sinf(u * PI_F) * rowBulge;
                grid[r][c] = v3(x, y, z);
            }
        }

        if (solidMode) glColor3f(0.95f, 0.89f, 0.74f);
        for (int r = 0; r < rows; ++r)
        {
            for (int c = 0; c < cols; ++c)
            {
                if (r == rows - 1)
                {
                    emitTri(grid[r][c], grid[r][c + 1], grid[r + 1][0],
                            v3(0.1f, 0.2f, 1.0f), solidMode);
                }
                else
                {
                    emitQuad(grid[r][c], grid[r][c + 1], grid[r + 1][c + 1], grid[r + 1][c],
                             v3(0.1f, 0.1f, 1.0f), solidMode);
                }
            }
        }
    }

    /* 3. 桅顶飘扬的鲜红色三角旗 */
    if (solidMode) glColor3f(0.86f, 0.20f, 0.18f);
    {
        Vec3 fTop = v3( 0.14f, 1.44f, 0.00f);
        Vec3 fBot = v3( 0.14f, 1.33f, 0.00f);
        Vec3 fMidT = v3(-0.08f, 1.41f, 0.04f);
        Vec3 fMidB = v3(-0.08f, 1.35f, 0.04f);
        Vec3 fTip = v3(-0.30f, 1.38f, 0.01f);

        emitQuad(fTop, fMidT, fMidB, fBot, v3(0.0f, 0.0f, 1.0f), solidMode);
        emitTri(fMidT, fTip, fMidB, v3(0.0f, 0.0f, 1.0f), solidMode);
    }

    /* 4. 前后斜拉桅索（仅实心模式绘制细线段） */
    if (solidMode)
    {
        glDisable(GL_LIGHTING);
        glLineWidth(1.4f);
        glColor3f(0.32f, 0.34f, 0.38f);
        glBegin(GL_LINES);
            /* 前支索 */
            glVertex3f(0.14f, 1.34f, 0.0f);
            glVertex3f(1.26f, -0.08f, 0.0f);
            /* 后支索 */
            glVertex3f(0.14f, 1.34f, 0.0f);
            glVertex3f(-1.06f, -0.26f, 0.0f);
        glEnd();
        glEnable(GL_LIGHTING);
    }
}

static void drawSailboat(int solidMode)
{
    drawHull(solidMode);
    drawCabin(solidMode);
    drawSailsAndRigging(solidMode);
}

/* 基于 glFrustum 自行封装透视投影，不依赖 GLU */
static void myPerspective(GLfloat fovYDeg, GLfloat aspect, GLfloat zNear, GLfloat zFar)
{
    GLfloat halfH = zNear * tanf(fovYDeg * PI_F / 360.0f);
    GLfloat halfW = halfH * aspect;
    glFrustum(-halfW, halfW, -halfH, halfH, zNear, zFar);
}

static void resetViewState(void)
{
    g_rotX = 16.0f;
    g_rotY = -32.0f;
    g_distance = 4.6f;
    g_showWireframe = 0;
    g_autoRotate = 0;
}

static void myMouseButtonCallback(GLFWwindow *window, int button, int action, int mods)
{
    (void)mods;
    if (button != GLFW_MOUSE_BUTTON_LEFT)
    {
        return;
    }

    if (action == GLFW_PRESS)
    {
        g_dragging = 1;
        glfwGetCursorPos(window, &g_lastX, &g_lastY);
    }
    else if (action == GLFW_RELEASE)
    {
        g_dragging = 0;
    }
}

static void myCursorPosCallback(GLFWwindow *window, double xpos, double ypos)
{
    (void)window;
    if (!g_dragging)
    {
        return;
    }

    float dx = (float)(xpos - g_lastX);
    float dy = (float)(ypos - g_lastY);
    g_lastX = xpos;
    g_lastY = ypos;

    g_rotY += dx * 0.45f;
    g_rotX += dy * 0.45f;

    if (g_rotX > 85.0f) g_rotX = 85.0f;
    if (g_rotX < -85.0f) g_rotX = -85.0f;
}

static void myScrollCallback(GLFWwindow *window, double xoffset, double yoffset)
{
    (void)window;
    (void)xoffset;

    g_distance -= (float)yoffset * 0.30f;
    if (g_distance < 2.4f) g_distance = 2.4f;
    if (g_distance > 8.5f) g_distance = 8.5f;
}

static void myKeyCallback(GLFWwindow *window, int key, int scancode, int action, int mods)
{
    (void)scancode;
    (void)mods;
    if (action != GLFW_PRESS)
    {
        return;
    }

    switch (key)
    {
        case GLFW_KEY_W:
            g_showWireframe = !g_showWireframe;
            break;
        case GLFW_KEY_SPACE:
            g_autoRotate = !g_autoRotate;
            break;
        case GLFW_KEY_R:
            resetViewState();
            break;
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            break;
        default:
            break;
    }
}

int myInit(void)
{
    if (!glfwInit())
    {
        fprintf(stderr, "Failed to initialize GLFW.\n");
        return -1;
    }

    glfwWindowHint(GLFW_SAMPLES, 4);
    g_window = glfwCreateWindow(800, 600, "Low-Poly Sailboat", NULL, NULL);
    if (!g_window)
    {
        fprintf(stderr, "Failed to create GLFW window.\n");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(g_window);
    glfwSwapInterval(1);

    glfwSetMouseButtonCallback(g_window, myMouseButtonCallback);
    glfwSetCursorPosCallback(g_window, myCursorPosCallback);
    glfwSetScrollCallback(g_window, myScrollCallback);
    glfwSetKeyCallback(g_window, myKeyCallback);

    /* 柔和晴空浅蓝灰背景，突出船体、风帆色彩与网格边线 */
    glClearColor(0.90f, 0.94f, 0.97f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_FLAT);

    /* 开启双面光照，保证从左右两舷观察薄片风帆均有清晰受光明暗 */
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);

    {
        const GLfloat globalAmbient[4] = {0.34f, 0.35f, 0.38f, 1.0f};
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);

        /* 右上方暖阳光主光源 */
        const GLfloat l0Ambient[4]  = {0.14f, 0.14f, 0.14f, 1.0f};
        const GLfloat l0Diffuse[4]  = {0.86f, 0.85f, 0.82f, 1.0f};
        const GLfloat l0Specular[4] = {0.16f, 0.16f, 0.16f, 1.0f};
        glLightfv(GL_LIGHT0, GL_AMBIENT, l0Ambient);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, l0Diffuse);
        glLightfv(GL_LIGHT0, GL_SPECULAR, l0Specular);

        /* 左下方天空冷色补光 */
        const GLfloat l1Ambient[4]  = {0.06f, 0.07f, 0.09f, 1.0f};
        const GLfloat l1Diffuse[4]  = {0.32f, 0.36f, 0.42f, 1.0f};
        const GLfloat l1Specular[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        glLightfv(GL_LIGHT1, GL_AMBIENT, l1Ambient);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, l1Diffuse);
        glLightfv(GL_LIGHT1, GL_SPECULAR, l1Specular);
    }

    g_lastFrameTime = glfwGetTime();
    return 0;
}

void myDisplay(void)
{
    double now = glfwGetTime();
    float dt = (float)(now - g_lastFrameTime);
    g_lastFrameTime = now;

    if (g_autoRotate && !g_dragging)
    {
        g_rotY += dt * 28.0f;
        if (g_rotY >= 360.0f) g_rotY -= 360.0f;
    }

    int fbWidth = 0;
    int fbHeight = 0;
    glfwGetFramebufferSize(g_window, &fbWidth, &fbHeight);
    if (fbWidth <= 0 || fbHeight <= 0)
    {
        return;
    }

    glViewport(0, 0, fbWidth, fbHeight);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    myPerspective(38.0f, (GLfloat)fbWidth / (GLfloat)fbHeight, 0.1f, 100.0f);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, -0.18f, -g_distance);

    /* 相机空间双方向光源 */
    {
        const GLfloat light0Pos[4] = {1.5f, 2.2f, 2.0f, 0.0f};
        const GLfloat light1Pos[4] = {-1.8f, -0.8f, 1.0f, 0.0f};
        glLightfv(GL_LIGHT0, GL_POSITION, light0Pos);
        glLightfv(GL_LIGHT1, GL_POSITION, light1Pos);
    }

    glRotatef(g_rotX, 1.0f, 0.0f, 0.0f);
    glRotatef(g_rotY, 0.0f, 1.0f, 0.0f);

    /* 第一遍：实心绘制帆船 */
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    if (g_showWireframe)
    {
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.0f, 1.0f);
    }

    glEnable(GL_LIGHTING);
    drawSailboat(1);

    /* 第二遍：按需叠加多边形网格边线 */
    if (g_showWireframe)
    {
        glDisable(GL_POLYGON_OFFSET_FILL);
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_LINE_SMOOTH);
        glLineWidth(1.2f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glColor4f(0.14f, 0.18f, 0.24f, 0.78f);

        drawSailboat(0);

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDisable(GL_LINE_SMOOTH);
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }
}

void myClose(void)
{
    if (g_window)
    {
        glfwDestroyWindow(g_window);
        g_window = NULL;
    }
    glfwTerminate();
}

int main(void)
{
    if (myInit() != 0)
    {
        return -1;
    }

    while (!glfwWindowShouldClose(g_window))
    {
        myDisplay();
        glfwSwapBuffers(g_window);
        glfwPollEvents();
    }

    myClose();
    return 0;
}
