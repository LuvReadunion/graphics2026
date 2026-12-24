#define GL_SILENCE_DEPRECATION

#include <GLFW/glfw3.h>
#include <vector>
#include <cmath>
#include <algorithm>

struct Vec3
{
    float x, y, z;
};

struct Face
{
    Vec3 color;
    std::vector<Vec3> vertices;
};

struct ViewState
{
    float angleX = 25.0f;
    float angleY = 35.0f;

    double extent = 2.2;

    bool dragging = false;

    double lastX = 0.0;
    double lastY = 0.0;

    bool wireframe = false;
};

ViewState view;

std::vector<Face> makeTruncatedCube()
{
    const float k = std::sqrt(2.0f) - 1.0f;

    std::vector<Face> faces;

    const float octagon[8][2] = {
        {-k, -1}, { k, -1},
        { 1, -k}, { 1,  k},
        { k,  1}, {-k,  1},
        {-1,  k}, {-1, -k}
    };

    const Vec3 colors[3] = {
        {0.28f, 0.55f, 0.81f},
        {0.30f, 0.71f, 0.65f},
        {0.54f, 0.47f, 0.77f}
    };

    for (int axis = 0; axis < 3; ++axis)
    {
        for (float side : {-1.0f, 1.0f})
        {
            Face face;
            face.color = colors[axis];

            for (const auto& point : octagon)
            {
                float u = point[0];
                float v = point[1];

                if (axis == 0)
                    face.vertices.push_back({side, u, v});

                if (axis == 1)
                    face.vertices.push_back({v, side, u});

                if (axis == 2)
                    face.vertices.push_back({u, v, side});
            }

            if (side < 0)
                std::reverse(face.vertices.begin(),
                             face.vertices.end());

            faces.push_back(face);
        }
    }

    for (float x : {-1.0f, 1.0f})
    {
        for (float y : {-1.0f, 1.0f})
        {
            for (float z : {-1.0f, 1.0f})
            {
                Face face;

                face.color = {0.95f, 0.68f, 0.44f};

                face.vertices = {
                    {k*x, y, z},
                    {x, k*y, z},
                    {x, y, k*z}
                };

                if (x*y*z < 0)
                    std::reverse(face.vertices.begin(),
                                 face.vertices.end());

                faces.push_back(face);
            }
        }
    }

    return faces;
}

void drawModel(const std::vector<Face>& faces)
{
    for (const Face& face : faces)
    {
        glColor3f(
            face.color.x,
            face.color.y,
            face.color.z
        );

        glBegin(GL_POLYGON);

        for (const Vec3& vertex : face.vertices)
        {
            glVertex3f(
                vertex.x,
                vertex.y,
                vertex.z
            );
        }

        glEnd();
    }
}

void mouseButtonCallback(
    GLFWwindow* window,
    int button,
    int action,
    int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        if (action == GLFW_PRESS)
        {
            view.dragging = true;

            glfwGetCursorPos(
                window,
                &view.lastX,
                &view.lastY
            );
        }
        else if (action == GLFW_RELEASE)
        {
            view.dragging = false;
        }
    }
}

void cursorPosCallback(
    GLFWwindow* window,
    double xpos,
    double ypos)
{
    if (!view.dragging)
        return;

    double dx = xpos - view.lastX;
    double dy = ypos - view.lastY;

    view.angleY += static_cast<float>(dx * 0.4);
    view.angleX += static_cast<float>(dy * 0.4);

    view.lastX = xpos;
    view.lastY = ypos;
}

void scrollCallback(
    GLFWwindow* window,
    double xoffset,
    double yoffset)
{
    view.extent *= std::pow(1.12, -yoffset);

    view.extent = std::clamp(
        view.extent,
        0.8,
        6.0
    );
}

void keyCallback(
    GLFWwindow* window,
    int key,
    int scancode,
    int action,
    int mods)
{
    if (action != GLFW_PRESS)
        return;

    if (key == GLFW_KEY_W)
    {
        view.wireframe = !view.wireframe;
    }

    if (key == GLFW_KEY_R)
    {
        view.angleX = 25.0f;
        view.angleY = 35.0f;
        view.extent = 2.2;
        view.wireframe = false;
    }

    if (key == GLFW_KEY_ESCAPE)
    {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
}

int main()
{
    if (!glfwInit())
        return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);

    GLFWwindow* window = glfwCreateWindow(
        800, 600, "Truncated Cube",
        nullptr, nullptr
    );

    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetKeyCallback(window, keyCallback);

    glClearColor(0.06f, 0.08f, 0.11f, 1.0f);

    glEnable(GL_DEPTH_TEST);

    std::vector<Face> model = makeTruncatedCube();

    while (!glfwWindowShouldClose(window))
    {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);

        if (width == 0 || height == 0)
        {
            glfwWaitEventsTimeout(0.05);
            continue;
        }

        glViewport(0, 0, width, height);

        glClear(GL_COLOR_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT);

        double aspect =
            static_cast<double>(width) / height;

        double top =
            view.extent * std::max(1.0, 1.0 / aspect);

        double right = top * aspect;

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();

        glOrtho(
            -right, right,
            -top, top,
            1.0, 20.0
        );

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        glTranslatef(0.0f, 0.0f, -6.0f);

        glRotatef(view.angleX, 1.0f, 0.0f, 0.0f);
        glRotatef(view.angleY, 0.0f, 1.0f, 0.0f);

        glPolygonMode(
            GL_FRONT_AND_BACK,
            view.wireframe ? GL_LINE : GL_FILL
        );

        drawModel(model);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}

