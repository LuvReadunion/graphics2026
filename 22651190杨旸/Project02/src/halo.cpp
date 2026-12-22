#include "halo.h"

#include <glad/gl.h>
#include <iostream>

GLuint compileShader(GLenum type, const char* source);

namespace {
    GLuint haloVAO = 0;
    GLuint haloVBO = 0;
    GLuint haloProgram = 0;
}

bool initSunHalo() {
    const char* vertexSource = R"(
        #version 330 core

        layout(location = 0) in vec2 aPosition;

        uniform vec3 sunPosition;
        uniform float haloRadius;

        uniform mat4 view;
        uniform mat4 projection;

        out vec2 LocalPosition;

        void main() {
            LocalPosition = aPosition;

            vec4 center = view * vec4(sunPosition, 1.0);

            vec4 offset = vec4(
                aPosition * haloRadius,
                0.0,
                0.0
            );

            gl_Position = projection * (center + offset);
        }
    )";

    const char* fragmentSource = R"(
        #version 330 core

        in vec2 LocalPosition;
        out vec4 FragColor;

        void main() {
            float r = length(LocalPosition);

           float intensity = 1.4 * exp(-2.8 * r * r);

intensity *= 1.0 - smoothstep(0.6, 1.0, r);

vec3 glowColor = vec3(1.0, 0.58, 0.18);

            FragColor = vec4(glowColor, intensity);
        }
    )";

    GLuint vertexShader =
        compileShader(GL_VERTEX_SHADER, vertexSource);

    GLuint fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    haloProgram = glCreateProgram();

    glAttachShader(haloProgram, vertexShader);
    glAttachShader(haloProgram, fragmentShader);
    glLinkProgram(haloProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint success;
    glGetProgramiv(haloProgram, GL_LINK_STATUS, &success);

    if (!success) {
        std::cerr << "Failed to initialize sun halo\n";
        glDeleteProgram(haloProgram);
        haloProgram = 0;
        return false;
    }

    float vertices[] = {
        -1.0f, -1.0f,
         1.0f, -1.0f,
        -1.0f,  1.0f,
         1.0f,  1.0f
    };

    glGenVertexArrays(1, &haloVAO);
    glGenBuffers(1, &haloVBO);

    glBindVertexArray(haloVAO);

    glBindBuffer(GL_ARRAY_BUFFER, haloVBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        2 * sizeof(float),
        nullptr
    );

    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    std::cout << "Sun halo initialized\n";

    return true;
}

void drawSunHalo(
    const glm::vec3& sunPosition,
    float sunRadius,
    const glm::mat4& view,
    const glm::mat4& projection
) {
    if (haloProgram == 0) {
        return;
    }

    GLboolean depthEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean cullEnabled = glIsEnabled(GL_CULL_FACE);
    GLboolean blendEnabled = glIsEnabled(GL_BLEND);

    GLint srcRGB, dstRGB, srcAlpha, dstAlpha;

    glGetIntegerv(GL_BLEND_SRC_RGB, &srcRGB);
    glGetIntegerv(GL_BLEND_DST_RGB, &dstRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &dstAlpha);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    glUseProgram(haloProgram);

    glUniform3fv(
        glGetUniformLocation(haloProgram, "sunPosition"),
        1, &sunPosition[0]
    );

    glUniform1f(
        glGetUniformLocation(haloProgram, "haloRadius"),
        sunRadius * 2.0f
    );

    glUniformMatrix4fv(
        glGetUniformLocation(haloProgram, "view"),
        1, GL_FALSE, &view[0][0]
    );

    glUniformMatrix4fv(
        glGetUniformLocation(haloProgram, "projection"),
        1, GL_FALSE, &projection[0][0]
    );

    glBindVertexArray(haloVAO);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);

    glBlendFuncSeparate(
        srcRGB, dstRGB, srcAlpha, dstAlpha
    );

    if (!blendEnabled) glDisable(GL_BLEND);
    if (depthEnabled) glEnable(GL_DEPTH_TEST);
    if (cullEnabled) glEnable(GL_CULL_FACE);
}

void destroySunHalo() {
    glDeleteVertexArrays(1, &haloVAO);
    glDeleteBuffers(1, &haloVBO);
    glDeleteProgram(haloProgram);
}