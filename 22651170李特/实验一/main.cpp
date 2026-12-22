#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

constexpr float pi = 3.14159265f;

struct Vec3 {
    float x, y, z;

    Vec3 operator-(Vec3 other) const
    {
        return {x - other.x, y - other.y, z - other.z};
    }
};

struct View {
    int model = 1;
    float pitch = 22.0f;
    float yaw = -30.0f;
    bool dragging = false;
    double lastX = 0.0;
    double lastY = 0.0;
};

static void vertex(Vec3 point)
{
    glVertex3f(point.x, point.y, point.z);
}

static void normal(Vec3 a, Vec3 b)
{
    const Vec3 cross{a.y * b.z - a.z * b.y,
                     a.z * b.x - a.x * b.z,
                     a.x * b.y - a.y * b.x};
    const float length = std::sqrt(cross.x * cross.x + cross.y * cross.y + cross.z * cross.z);
    glNormal3f(cross.x / length, cross.y / length, cross.z / length);
}

static void drawCube()
{
    constexpr Vec3 corners[] = {
        {-.64f, -.64f, -.64f}, { .64f, -.64f, -.64f},
        { .64f,  .64f, -.64f}, {-.64f,  .64f, -.64f},
        {-.64f, -.64f,  .64f}, { .64f, -.64f,  .64f},
        { .64f,  .64f,  .64f}, {-.64f,  .64f,  .64f}
    };
    constexpr int faces[][4] = {
        {4, 5, 6, 7}, {1, 0, 3, 2}, {0, 4, 7, 3},
        {5, 1, 2, 6}, {7, 6, 2, 3}, {0, 1, 5, 4}
    };
    constexpr float colors[][3] = {
        {.94f, .33f, .28f}, {.33f, .68f, .96f}, {.66f, .45f, .88f},
        {.99f, .60f, .25f}, {.32f, .78f, .65f}, {.87f, .75f, .31f}
    };

    glBegin(GL_QUADS);
    for (int face = 0; face < 6; ++face) {
        const auto& indices = faces[face];
        const Vec3 origin = corners[indices[0]];
        normal(corners[indices[1]] - origin, corners[indices[2]] - origin);
        glColor3fv(colors[face]);
        for (int index : indices) {
            vertex(corners[index]);
        }
    }
    glEnd();
}

// The shoulders are wider than the base. Depressions at the poles shape the
// stem cavity and the base, and five shallow lobes break the circular outline.
static Vec3 applePoint(float latitude, float longitude)
{
    const float vertical = std::cos(latitude);
    const float ring = std::sin(latitude);
    const float radius = .79f * ring * (1.0f + .17f * vertical)
                       * (1.0f + .045f * std::cos(5.0f * longitude) * ring);
    const float top = std::max(vertical, 0.0f);
    const float bottom = std::min(vertical, 0.0f);
    return {radius * std::cos(longitude),
            .77f * vertical - .23f * std::pow(top, 18.0f) + .10f * std::pow(-bottom, 16.0f),
            radius * std::sin(longitude)};
}

static void appleVertex(float latitude, float longitude)
{
    constexpr float step = .001f;
    if (latitude < step || latitude > pi - step) {
        glNormal3f(0, latitude < step ? 1.0f : -1.0f, 0);
    } else {
        normal(applePoint(latitude, longitude + step) - applePoint(latitude, longitude - step),
               applePoint(latitude + step, longitude) - applePoint(latitude - step, longitude));
    }
    const float streak = .5f + .5f * std::cos(9.0f * longitude + 2.0f * latitude);
    const float variation = streak * std::sin(latitude);
    glColor3f(.76f + .16f * variation, .074f + .05f * variation, .066f);
    vertex(applePoint(latitude, longitude));
}

static void drawApple()
{
    constexpr int rings = 32;
    constexpr int segments = 64;
    for (int ring = 0; ring < rings; ++ring) {
        const float upper = pi * ring / rings;
        const float lower = pi * (ring + 1) / rings;
        glBegin(GL_TRIANGLE_STRIP);
        for (int slice = 0; slice <= segments; ++slice) {
            const float longitude = 2.0f * pi * (slice % segments) / segments;
            appleVertex(upper, longitude);
            appleVertex(lower, longitude);
        }
        glEnd();
    }

    glColor3f(.39f, .20f, .09f);
    glBegin(GL_QUAD_STRIP);
    for (int slice = 0; slice <= 24; ++slice) {
        const float angle = 2.0f * pi * slice / 24;
        const float x = std::cos(angle);
        const float z = std::sin(angle);
        glNormal3f(x, 0, z);
        glVertex3f(.040f * x, .52f, .040f * z);
        glVertex3f(.08f + .029f * x, .98f, .029f * z);
    }
    glEnd();
    glNormal3f(0, 1, 0);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(.08f, .98f, 0);
    for (int slice = 0; slice <= 24; ++slice) {
        const float angle = 2.0f * pi * slice / 24;
        glVertex3f(.08f + .029f * std::cos(angle), .98f, .029f * std::sin(angle));
    }
    glEnd();

    // A raised central vein joins the two sides of the leaf.
    const Vec3 base{.055f, .86f, 0};
    const Vec3 vein{.31f, 1.00f, .055f};
    const Vec3 tip{.65f, 1.07f, .06f};
    const Vec3 nearEdge{.33f, .93f, .24f};
    const Vec3 farEdge{.33f, .90f, -.14f};
    glBegin(GL_TRIANGLES);
    glColor3f(.32f, .66f, .12f);
    normal(nearEdge - base, vein - base);
    vertex(base); vertex(nearEdge); vertex(vein);
    normal(nearEdge - vein, tip - vein);
    vertex(vein); vertex(nearEdge); vertex(tip);
    glColor3f(.22f, .53f, .09f);
    normal(vein - base, farEdge - base);
    vertex(base); vertex(vein); vertex(farEdge);
    normal(tip - vein, farEdge - vein);
    vertex(vein); vertex(tip); vertex(farEdge);
    glEnd();
}

static View& viewFor(GLFWwindow* window)
{
    return *static_cast<View*>(glfwGetWindowUserPointer(window));
}

static void keyPressed(GLFWwindow* window, int key, int, int action, int)
{
    if (action != GLFW_PRESS) return;
    auto& view = viewFor(window);
    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if (key == GLFW_KEY_1 || key == GLFW_KEY_2) {
        view.model = key == GLFW_KEY_1 ? 1 : 2;
        glfwSetWindowTitle(window, view.model == 1
            ? "OpenGL Lab 1 | Cube | 1 Cube  2 Apple  R Reset  Drag to rotate"
            : "OpenGL Lab 1 | Apple | 1 Cube  2 Apple  R Reset  Drag to rotate");
    } else if (key == GLFW_KEY_R) {
        view.pitch = 22.0f;
        view.yaw = -30.0f;
    }
}

static void mouseButton(GLFWwindow* window, int button, int action, int)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    auto& view = viewFor(window);
    view.dragging = action == GLFW_PRESS;
    glfwGetCursorPos(window, &view.lastX, &view.lastY);
}

static void cursorMoved(GLFWwindow* window, double x, double y)
{
    auto& view = viewFor(window);
    if (!view.dragging) return;
    view.yaw = std::remainder(view.yaw + static_cast<float>(x - view.lastX) * .45f, 360.0f);
    view.pitch = std::clamp(view.pitch + static_cast<float>(y - view.lastY) * .45f, -89.0f, 89.0f);
    view.lastX = x;
    view.lastY = y;
}

static void render(const View& view, int width, int height)
{
    const float aspect = static_cast<float>(width) / height;
    const float halfWidth = 1.38f * std::max(aspect, 1.0f);
    const float halfHeight = 1.38f * std::max(1.0f / aspect, 1.0f);
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-halfWidth, halfWidth, -halfHeight, halfHeight, 1.0, 8.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    const GLfloat lightDirection[] = {-0.6f, 0.9f, 1.0f, 0.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, lightDirection);
    glTranslatef(0, 0, -4);
    glRotatef(view.pitch, 1, 0, 0);
    glRotatef(view.yaw, 0, 1, 0);
    if (view.model == 1) {
        drawCube();
    } else {
        drawApple();
    }
}

int main()
{
    glfwSetErrorCallback([](int error, const char* message) {
        std::fprintf(stderr, "GLFW error %d: %s\n", error, message);
    });
    if (!glfwInit()) return 1;
    // OpenGL 2.1 supports the fixed-function calls used by this first exercise.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_SAMPLES, 4);
    GLFWwindow* window = glfwCreateWindow(900, 650,
        "OpenGL Lab 1 | Cube | 1 Cube  2 Apple  R Reset  Drag to rotate", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    std::printf("OpenGL: %s\nRenderer: %s\nGLFW: %s\n",
        reinterpret_cast<const char*>(glGetString(GL_VERSION)),
        reinterpret_cast<const char*>(glGetString(GL_RENDERER)),
        glfwGetVersionString());
    std::fflush(stdout);

    View view;
    glfwSetWindowUserPointer(window, &view);
    glfwSetKeyCallback(window, keyPressed);
    glfwSetMouseButtonCallback(window, mouseButton);
    glfwSetCursorPosCallback(window, cursorMoved);
    glClearColor(.09f, .12f, .17f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    while (!glfwWindowShouldClose(window)) {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width > 0 && height > 0) {
            render(view, width, height);
            glfwSwapBuffers(window);
        }
        glfwWaitEvents();
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
