#include "selection.h"

#include <glad/gl.h>
#include <iostream>

GLuint compileShader(GLenum type, const char* source);

namespace {
    GLuint selectionVAO = 0;
    GLuint selectionProgram = 0;
}

bool initSelection() {
    const char* vertexSource = R"(
        #version 330 core

        uniform vec3 bodyPosition;
        uniform float bodyRadius;
        uniform float framebufferHeight;

        uniform mat4 view;
        uniform mat4 projection;

        void main() {
            const float PI = 3.14159265359;

            int segment = gl_VertexID / 2;

            float angle =
                2.0 * PI * float(segment) / 128.0;

            vec4 center =
                view * vec4(bodyPosition, 1.0);

            float innerRadius = bodyRadius * 1.16;

            float thickness =
                4.0 * max(-center.z, 0.1) /
                (projection[1][1] * framebufferHeight);

            float radius = innerRadius;

            if (gl_VertexID % 2 == 1) {
                radius += thickness;
            }

            vec2 offset = vec2(
                cos(angle),
                sin(angle)
            ) * radius;

            gl_Position = projection *
                (center + vec4(offset, 0.0, 0.0));
        }
    )";

    const char* fragmentSource = R"(
        #version 330 core

        out vec4 FragColor;

        void main() {
            FragColor = vec4(0.35, 0.83, 1.0, 1.0);
        }
    )";

    GLuint vertexShader =
        compileShader(GL_VERTEX_SHADER, vertexSource);

    GLuint fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    selectionProgram = glCreateProgram();

    glAttachShader(selectionProgram, vertexShader);
    glAttachShader(selectionProgram, fragmentShader);
    glLinkProgram(selectionProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint success;

    glGetProgramiv(
        selectionProgram,
        GL_LINK_STATUS,
        &success
    );

    if (!success) {
        glDeleteProgram(selectionProgram);
        selectionProgram = 0;

        std::cerr << "Selection initialization failed\n";

        return false;
    }

    glGenVertexArrays(1, &selectionVAO);

    std::cout << "Selection initialized\n";

    return true;
}

void drawSelection(
    const glm::vec3& position,
    float radius,
    const glm::mat4& view,
    const glm::mat4& projection,
    int framebufferHeight
) {
    if (selectionProgram == 0 || framebufferHeight <= 0) {
        return;
    }

    GLboolean cullEnabled = glIsEnabled(GL_CULL_FACE);

    GLboolean depthWrite;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWrite);

    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);

    glUseProgram(selectionProgram);

    glUniform3fv(
        glGetUniformLocation(selectionProgram, "bodyPosition"),
        1, &position[0]
    );

    glUniform1f(
        glGetUniformLocation(selectionProgram, "bodyRadius"),
        radius
    );

    glUniform1f(
        glGetUniformLocation(selectionProgram, "framebufferHeight"),
        static_cast<float>(framebufferHeight)
    );

    glUniformMatrix4fv(
        glGetUniformLocation(selectionProgram, "view"),
        1, GL_FALSE, &view[0][0]
    );

    glUniformMatrix4fv(
        glGetUniformLocation(selectionProgram, "projection"),
        1, GL_FALSE, &projection[0][0]
    );

    glBindVertexArray(selectionVAO);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 258);
    glBindVertexArray(0);

    glDepthMask(depthWrite);

    if (cullEnabled) {
        glEnable(GL_CULL_FACE);
    }
}

void destroySelection() {
    glDeleteVertexArrays(1, &selectionVAO);
    glDeleteProgram(selectionProgram);
}