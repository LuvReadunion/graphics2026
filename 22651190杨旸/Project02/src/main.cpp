
#include <glad/gl.h>
#include <algorithm>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "orbit.h"
#include "starfield.h"
#include "sphere.h"
#include "texture.h"
#include "label.h"
#include "halo.h"
#include "hud.h"
#include "selection.h"
#include <iostream>
#include <cstddef>
#include <cmath>

// 顶点着色器


const char* vertexShaderSource = R"(
#version 330 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aUV;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;

void main()
{
    FragPos = vec3(model * vec4(aPosition, 1.0));

    Normal = mat3(transpose(inverse(model))) * aNormal;

    TexCoord = aUV;

    gl_Position = projection * view * model
                * vec4(aPosition, 1.0);
}
)";



// 片段着色器


const char* fragmentShaderSource = R"(
#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

uniform sampler2D planetTexture;
uniform vec3 lightPos;
uniform bool isSun;

out vec4 FragColor;

void main()
{
    // 获取纹理颜色
    vec3 textureColor =
        texture(planetTexture, TexCoord).rgb;

    // 太阳自身发光，不受普通光照模型影响
    if (isSun)
    {
        FragColor = vec4(textureColor, 1.0);
        return;
    }

    // 环境光
    float ambientStrength = 0.18;
    vec3 ambient = ambientStrength * textureColor;

    // 漫反射
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);

    float diff = max(dot(norm, lightDir), 0.0);

    vec3 diffuse = diff * textureColor;

    // 最终颜色
    vec3 result = ambient + diffuse;

    FragColor = vec4(result, 1.0);
}
)";



// 编译着色器
GLuint compileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        char log[1024];
        glGetShaderInfoLog(shader, 1024, nullptr, log);

        std::cerr << "Shader compilation failed:\n"
                  << log << std::endl;

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

// 创建着色器程序
GLuint createShaderProgram()
{
    GLuint vertex = compileShader(
        GL_VERTEX_SHADER, vertexShaderSource
    );

    GLuint fragment = compileShader(
        GL_FRAGMENT_SHADER, fragmentShaderSource
    );

    if (!vertex || !fragment)
    {
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        return 0;
    }

    GLuint program = glCreateProgram();

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success)
    {
        char log[1024];
        glGetProgramInfoLog(program, 1024, nullptr, log);

        std::cerr << "Shader linking failed:\n"
                  << log << std::endl;

        glDeleteProgram(program);
        return 0;
    }

    return program;
}

// 计算射线与球体的最近交点距离
// 如果没有相交，则返回 -1
float raySphereIntersection(
    const glm::vec3& rayOrigin,
    const glm::vec3& rayDirection,
    const glm::vec3& sphereCenter,
    float sphereRadius)
{
    glm::vec3 oc = rayOrigin - sphereCenter;

    float a = glm::dot(rayDirection, rayDirection);
    float b = glm::dot(oc, rayDirection);

    float c = glm::dot(oc, oc)
              - sphereRadius * sphereRadius;

    float discriminant = b * b - a * c;

    if (discriminant < 0.0f)
        return -1.0f;

    float root = std::sqrt(discriminant);

    float t1 = (-b - root) / a;
    float t2 = (-b + root) / a;

    if (t1 >= 0.0f)
        return t1;

    if (t2 >= 0.0f)
        return t2;

    return -1.0f;
}

int main()
{
    // 1. 初始化窗口与 OpenGL
    if (!glfwInit())
        return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,
                   GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

    GLFWwindow* window = glfwCreateWindow(
        1000, 800, "Project02 - Solar System",
        nullptr, nullptr
    );

    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGL(glfwGetProcAddress))
    {
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    glfwSwapInterval(1);

    // 启用深度测试与背面剔除
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    // 2. 生成球体网格
    SphereMesh sphere = createSphere(1.0f, 64, 32);

    std::cout << "Sphere vertices: "
              << sphere.vertices.size() << std::endl;

    std::cout << "Sphere triangles: "
              << sphere.indices.size() / 3 << std::endl;

    // 3. 创建着色器程序
    GLuint shaderProgram = createShaderProgram();

    if (!shaderProgram)
    {
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }


    // 加载三个天体的纹理
    GLuint sunTexture = loadTexture("textures/sun.jpg");
    GLuint earthTexture = loadTexture("textures/earth.jpg");
    GLuint moonTexture = loadTexture("textures/moon.jpg");

    if (!sunTexture || !earthTexture || !moonTexture)
    {
        glDeleteTextures(1, &sunTexture);
        glDeleteTextures(1, &earthTexture);
        glDeleteTextures(1, &moonTexture);

        glDeleteProgram(shaderProgram);
        glfwDestroyWindow(window);
        glfwTerminate();

        return -1;
    }

    glUseProgram(shaderProgram);

    glUniform1i(
        glGetUniformLocation(shaderProgram, "planetTexture"),
        0
    );

    GLuint VAO, VBO, EBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    // 上传顶点数据
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sphere.vertices.size() * sizeof(SphereVertex),
        sphere.vertices.data(),
        GL_STATIC_DRAW
    );

    // 上传索引数据
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        sphere.indices.size() * sizeof(std::uint32_t),
        sphere.indices.data(),
        GL_STATIC_DRAW
    );

    // 顶点位置
    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        sizeof(SphereVertex),
        reinterpret_cast<void*>(
            offsetof(SphereVertex, position))
    );
    glEnableVertexAttribArray(0);

    // 法向量
    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE,
        sizeof(SphereVertex),
        reinterpret_cast<void*>(
            offsetof(SphereVertex, normal))
    );
    glEnableVertexAttribArray(1);

    // 纹理坐标
    glVertexAttribPointer(
        2, 2, GL_FLOAT, GL_FALSE,
        sizeof(SphereVertex),
        reinterpret_cast<void*>(
            offsetof(SphereVertex, uv))
    );
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    // 获取矩阵变量的位置
    GLint modelLoc =
        glGetUniformLocation(shaderProgram, "model");

    GLint viewLoc =
        glGetUniformLocation(shaderProgram, "view");

    GLint projectionLoc =
        glGetUniformLocation(shaderProgram, "projection");

    if (!initLabels())
    {
        std::cerr << "Label initialization failed\n";
    }
    if (!initOrbits())
    {
        std::cerr << "Orbit initialization failed\n";
    }
    if (!initStarfield())
    {
        std::cerr << "Starfield initialization failed\n";
    }
    if (!initSunHalo())
    {
        std::cerr << "Sun halo initialization failed\n";
    }
    if (!initSelection())
    {
        std::cerr << "Selection initialization failed\n";
    }
    if (!initHUD())
    {
        std::cerr << "HUD initialization failed\n";
    }
    bool wireframe = false;

    // 摄像机参数
    float cameraYaw = 0.0f;
    float cameraPitch = 32.0f;
    float cameraDistance = 19.0f;

    // 鼠标状态
    double lastMouseX = 0.0;
    double lastMouseY = 0.0;

    bool wasRightPressed = false;
    bool wasLeftPressed = false;
    std::string selectedName = "None";

    const float sunRadius = 1.5f;
    const float earthRadius = 0.9f;
    const float moonRadius = 0.32f;

    // 动画时间控制
    float simulationTime = 0.0f;
    double lastFrameTime = glfwGetTime();

    bool paused = false;
    bool wasSpacePressed = false;

    // 设置滚轮缩放
    glfwSetWindowUserPointer(window, &cameraDistance);

    glfwSetScrollCallback(
        window,
        [](GLFWwindow* window, double, double yoffset)
        {
            auto* distance = static_cast<float*>(
                glfwGetWindowUserPointer(window)
            );

            *distance -= static_cast<float>(yoffset) * 1.2f;

            *distance = std::clamp(
                *distance, 8.0f, 35.0f
            );
        }
    );


    std::cout << "Shader compilation: OK\n";
    std::cout << "GPU mesh upload: completed\n";
    std::cout << "Press 1 for wireframe mode\n";
    std::cout << "Press 2 for solid mode\n";
    std::cout << "Press ESC to exit\n";

    // 5. 渲染循环
    while (!glfwWindowShouldClose(window))
    {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE)
            == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, true);
        }

        if (glfwGetKey(window, GLFW_KEY_1)
            == GLFW_PRESS)
            wireframe = true;

        if (glfwGetKey(window, GLFW_KEY_2)
            == GLFW_PRESS)
            wireframe = false;

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);

        if (width == 0 || height == 0)
        {
            glfwPollEvents();
            continue;
        }

        glViewport(0, 0, width, height);

        glClearColor(0.006f, 0.009f, 0.018f, 1.0f);
        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );



        // 计算两帧之间的时间差
        double currentFrameTime = glfwGetTime();

        float deltaTime = static_cast<float>(
            currentFrameTime - lastFrameTime
        );

        lastFrameTime = currentFrameTime;

        deltaTime = std::min(deltaTime, 0.1f);

        // 空格键：暂停或继续
        bool spacePressed =
            glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;

        if (spacePressed && !wasSpacePressed)
        {
            paused = !paused;
        }

        wasSpacePressed = spacePressed;

        // 更新模拟时间
        if (!paused)
        {
            simulationTime += deltaTime;
        }

        float time = simulationTime;

        // 获取鼠标位置
        double mouseX, mouseY;

        glfwGetCursorPos(window, &mouseX, &mouseY);

        bool rightPressed =
            glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT)
            == GLFW_PRESS;

        // 鼠标右键拖动，旋转摄像机
        if (rightPressed && wasRightPressed)
        {
            float dx = static_cast<float>(mouseX - lastMouseX);
            float dy = static_cast<float>(mouseY - lastMouseY);

            cameraYaw -= dx * 0.25f;
            cameraPitch += dy * 0.25f;
        }

        lastMouseX = mouseX;
        lastMouseY = mouseY;
        wasRightPressed = rightPressed;

        // 方向键控制摄像机
        float cameraSpeed = 60.0f * deltaTime;

        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
            cameraYaw -= cameraSpeed;

        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
            cameraYaw += cameraSpeed;

        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
            cameraPitch += cameraSpeed;

        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
            cameraPitch -= cameraSpeed;

        // 限制俯仰角
        cameraPitch = std::clamp(
            cameraPitch, -85.0f, 85.0f
        );

        // R 键恢复初始视角
        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
        {
            cameraYaw = 0.0f;
            cameraPitch = 32.0f;
            cameraDistance = 19.0f;
        }


// 三个天体的位置

        // 太阳固定在世界坐标原点
        glm::vec3 sunPos(0.0f, 0.0f, 0.0f);

        // 公转半径
        float earthOrbitRadius = 4.5f;
        float moonOrbitRadius = 1.5f;

        // 公转角度
        float earthAngle = time * 0.20f;
        float moonAngle = time * 0.80f;

        // 地球绕太阳公转
        glm::vec3 earthPos = sunPos + glm::vec3(
            earthOrbitRadius * std::cos(earthAngle),
            0.0f,
            earthOrbitRadius * std::sin(earthAngle)
        );

        // 月球绕地球公转
        glm::vec3 moonPos = earthPos + glm::vec3(
            moonOrbitRadius * std::cos(moonAngle),
            0.0f,
            moonOrbitRadius * std::sin(moonAngle)
        );


// 摄像机观察矩阵

        // 将角度转换为弧度
        float yaw = glm::radians(cameraYaw);
        float pitch = glm::radians(cameraPitch);

        // 根据球坐标计算摄像机位置
        glm::vec3 cameraPos;

        cameraPos.x =
            cameraDistance * std::cos(pitch) * std::sin(yaw);

        cameraPos.y =
            cameraDistance * std::sin(pitch);

        cameraPos.z =
            cameraDistance * std::cos(pitch) * std::cos(yaw);

        // 生成观察矩阵
        glm::mat4 view = glm::lookAt(
            cameraPos,
            glm::vec3(0.0f, 0.0f, 0.0f),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

// 透视投影矩阵
glm::mat4 projection = glm::perspective(
    glm::radians(45.0f),
    static_cast<float>(width) / height,
    0.1f,
    100.0f
);

// 鼠标左键拾取天体
bool leftPressed =
    glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT)
    == GLFW_PRESS;

if (leftPressed && !wasLeftPressed)
{
    int windowWidth, windowHeight;

    glfwGetWindowSize(
        window, &windowWidth, &windowHeight
    );

    if (windowWidth > 0 && windowHeight > 0)
    {
        // 将鼠标坐标转换为标准化设备坐标
        float ndcX =
            2.0f * static_cast<float>(mouseX)
            / windowWidth - 1.0f;

        float ndcY =
            1.0f - 2.0f * static_cast<float>(mouseY)
            / windowHeight;

        // 计算观察投影矩阵的逆矩阵
        glm::mat4 inverseVP =
            glm::inverse(projection * view);

        // 将近裁剪面上的点转换到世界坐标系
        glm::vec4 nearPoint = inverseVP * glm::vec4(
            ndcX, ndcY, -1.0f, 1.0f
        );

        // 将远裁剪面上的点转换到世界坐标系
        glm::vec4 farPoint = inverseVP * glm::vec4(
            ndcX, ndcY, 1.0f, 1.0f
        );

        // 齐次坐标归一化
        nearPoint /= nearPoint.w;
        farPoint /= farPoint.w;

        // 生成世界坐标系中的射线
        glm::vec3 rayOrigin = glm::vec3(nearPoint);

        glm::vec3 rayDirection = glm::normalize(
            glm::vec3(farPoint) - rayOrigin
        );

        // 保存距离最近的天体
        float nearestDistance = glm::length(
            glm::vec3(farPoint) - rayOrigin
        );

        selectedName = "None";
        // 检测单个天体
        auto testPlanet = [&](const glm::vec3& center,
                              float radius,
                              const char* name)
        {
            float distance = raySphereIntersection(
                rayOrigin,
                rayDirection,
                center,
                radius
            );

            if (distance >= 0.0f &&
                distance < nearestDistance)
            {
                nearestDistance = distance;
                selectedName = name;
            }
        };

        // 分别检测三个天体
        testPlanet(sunPos, sunRadius, "Sun");
        testPlanet(earthPos, earthRadius, "Earth");
        testPlanet(moonPos, moonRadius, "Moon");

        // 更新窗口标题
        std::string title =
            "Project02 - Solar System | Selected: "
            + selectedName;

        glfwSetWindowTitle(window, title.c_str());

        // 在控制台输出选中结果
        std::cout << "Selected: "
                  << selectedName << std::endl;
    }
}

wasLeftPressed = leftPressed;
        // 获取 Retina 屏幕缩放比例
        int logicalWidth, logicalHeight;

        glfwGetWindowSize(
            window, &logicalWidth, &logicalHeight
        );

        float pixelScale = logicalWidth > 0
            ? static_cast<float>(width) / logicalWidth
            : 1.0f;

        // 绘制星空背景
        drawStarfield(view, projection, pixelScale);
        if (!wireframe) {
            drawSunHalo(
                sunPos,
                sunRadius,
                view,
                projection
            );
        }

glUseProgram(shaderProgram);

glUniformMatrix4fv(
    viewLoc, 1, GL_FALSE,
    glm::value_ptr(view)
);

glUniformMatrix4fv(
    projectionLoc, 1, GL_FALSE,
    glm::value_ptr(projection)
);

// 将太阳位置传递给着色器
glUniform3fv(
    glGetUniformLocation(shaderProgram, "lightPos"),
    1,
    glm::value_ptr(sunPos)
);

// 线框和实体模式切换
glPolygonMode(
    GL_FRONT_AND_BACK,
    wireframe ? GL_LINE : GL_FILL
);

glBindVertexArray(VAO);

// 通用天体绘制函数
auto drawPlanet = [&](glm::vec3 position,
                      float radius,
                      float rotation,
                      GLuint texture,
                      bool sun)
{
    glm::mat4 model(1.0f);

    // 平移到天体所在位置
    model = glm::translate(model, position);

    // 绕 Y 轴自转
    model = glm::rotate(
        model,
        rotation,
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    // 调整天体大小
    model = glm::scale(
        model,
        glm::vec3(radius)
    );

    glUniformMatrix4fv(
        modelLoc, 1, GL_FALSE,
        glm::value_ptr(model)
    );

    glUniform1i(
        glGetUniformLocation(shaderProgram, "isSun"),
        sun ? 1 : 0
    );

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);

    glDrawElements(
        GL_TRIANGLES,
        static_cast<GLsizei>(sphere.indices.size()),
        GL_UNSIGNED_INT,
        nullptr
    );
};


        // 绘制太阳
        drawPlanet(
            sunPos, sunRadius,
            time * 0.1f,
            sunTexture, true
        );

        // 绘制地球
        drawPlanet(
            earthPos, earthRadius,
            time * 0.4f,
            earthTexture, false
        );

        // 绘制月球
        drawPlanet(
            moonPos, moonRadius,
            time * 0.15f,
            moonTexture, false
        );



        glBindVertexArray(0);

        // 绘制地球公转轨道
        drawOrbit(
            sunPos,
            earthOrbitRadius,
            view,
            projection,
            glm::vec3(0.25f, 0.38f, 0.55f)
        );

        // 绘制月球公转轨道
        drawOrbit(
            earthPos,
            moonOrbitRadius,
            view,
            projection,
            glm::vec3(0.35f, 0.38f, 0.45f)
        );


        // 获取窗口逻辑尺寸，适配 Retina 屏幕
        int labelWidth, labelHeight;

        glfwGetWindowSize(
            window, &labelWidth, &labelHeight
        );
        if (!wireframe)
        {
            if (selectedName == "Sun")
            {
                drawSelection(
                    sunPos, sunRadius,
                    view, projection, height
                );
            }
            else if (selectedName == "Earth")
            {
                drawSelection(
                    earthPos, earthRadius,
                    view, projection, height
                );
            }
            else if (selectedName == "Moon")
            {
                drawSelection(
                    moonPos, moonRadius,
                    view, projection, height
                );
            }
        }
        // 在选中的天体上方绘制浮动标签
        if (selectedName == "Sun")
        {
            drawLabel(
                "Sun", sunPos, sunRadius,
                view, projection,
                labelWidth, labelHeight
            );
        }
        else if (selectedName == "Earth")
        {
            drawLabel(
                "Earth", earthPos, earthRadius,
                view, projection,
                labelWidth, labelHeight
            );
        }
        else if (selectedName == "Moon")
        {
            drawLabel(
                "Moon", moonPos, moonRadius,
                view, projection,
                labelWidth, labelHeight
            );
        }

        drawHUD(
     selectedName,
     paused,
     labelWidth,
     labelHeight
 );
        glfwSwapBuffers(window);
        glfwPollEvents();

    }

    // 6. 释放 GPU 资源
    destroyLabels();
    destroyOrbits();
    destroyStarfield();
    destroySunHalo();
    destroySelection();
    destroyHUD();
    glDeleteTextures(1, &sunTexture);
    glDeleteTextures(1, &earthTexture);
    glDeleteTextures(1, &moonTexture);
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
