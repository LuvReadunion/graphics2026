
#include "orbit.h"

#include <glad/gl.h>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <vector>
#include <cmath>
#include <iostream>

// 复用 main.cpp 中的着色器编译函数
GLuint compileShader(GLenum type, const char* source);

static GLuint orbitProgram = 0;
static GLuint orbitVAO = 0;
static GLuint orbitVBO = 0;

static constexpr int SEGMENTS = 256;
static constexpr float PI = 3.14159265358979323846f;

bool initOrbits()
{
    // 顶点着色器
    const char* vs = R"(
        #version 330 core

        layout(location = 0) in vec3 aPosition;

        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;

        void main()
        {
            gl_Position = projection * view * model
                        * vec4(aPosition, 1.0);
        }
    )";

    // 片段着色器
    const char* fs = R"(
        #version 330 core

        uniform vec3 orbitColor;

        out vec4 FragColor;

        void main()
        {
            FragColor = vec4(orbitColor, 1.0);
        }
    )";

    GLuint vertex = compileShader(
        GL_VERTEX_SHADER, vs
    );

    GLuint fragment = compileShader(
        GL_FRAGMENT_SHADER, fs
    );

    if (!vertex || !fragment)
    {
        if (vertex) glDeleteShader(vertex);
        if (fragment) glDeleteShader(fragment);
        return false;
    }

    orbitProgram = glCreateProgram();

    glAttachShader(orbitProgram, vertex);
    glAttachShader(orbitProgram, fragment);
    glLinkProgram(orbitProgram);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success;

    glGetProgramiv(
        orbitProgram, GL_LINK_STATUS, &success
    );

    if (!success)
    {
        glDeleteProgram(orbitProgram);
        orbitProgram = 0;
        return false;
    }

    // 生成 XZ 平面上的单位圆
    std::vector<float> vertices;

    for (int i = 0; i < SEGMENTS; ++i)
    {
        float angle = 2.0f * PI * i / SEGMENTS;

        vertices.push_back(std::cos(angle));
        vertices.push_back(0.0f);
        vertices.push_back(std::sin(angle));
    }

    // 上传轨道顶点
    glGenVertexArrays(1, &orbitVAO);
    glGenBuffers(1, &orbitVBO);

    glBindVertexArray(orbitVAO);
    glBindBuffer(GL_ARRAY_BUFFER, orbitVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(float),
        vertices.data(),
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        3 * sizeof(float),
        nullptr
    );

    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    std::cout << "Orbit initialization: OK\n";

    return true;
}

void drawOrbit(
    const glm::vec3& center,
    float radius,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& color)
{
    if (!orbitProgram)
        return;

    // 将单位圆缩放并移动到指定位置
    glm::mat4 model(1.0f);

    model = glm::translate(model, center);

    model = glm::scale(
        model, glm::vec3(radius)
    );

    glUseProgram(orbitProgram);

    glUniformMatrix4fv(
        glGetUniformLocation(orbitProgram, "model"),
        1, GL_FALSE,
        glm::value_ptr(model)
    );

    glUniformMatrix4fv(
        glGetUniformLocation(orbitProgram, "view"),
        1, GL_FALSE,
        glm::value_ptr(view)
    );

    glUniformMatrix4fv(
        glGetUniformLocation(orbitProgram, "projection"),
        1, GL_FALSE,
        glm::value_ptr(projection)
    );

    glUniform3fv(
        glGetUniformLocation(orbitProgram, "orbitColor"),
        1,
        glm::value_ptr(color)
    );

    glBindVertexArray(orbitVAO);

    glDrawArrays(
        GL_LINE_LOOP,
        0,
        SEGMENTS
    );

    glBindVertexArray(0);
}

void destroyOrbits()
{
    glDeleteVertexArrays(1, &orbitVAO);
    glDeleteBuffers(1, &orbitVBO);
    glDeleteProgram(orbitProgram);
}
