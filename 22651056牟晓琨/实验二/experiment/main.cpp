#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// 相机参数
glm::vec3 cameraPos = glm::vec3(0.0f, 3.5f, 8.0f);
glm::vec3 cameraTarget = glm::vec3(0.0f, 1.5f, 0.0f); 
float yaw = -90.0f;
float pitch = -10.0f;
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;
bool isWireframe = false;

double mouseX, mouseY;

struct Sphere {
    glm::vec3 position;
    float radius;
    GLuint VAO, VBO, EBO;
    int indexCount;
    GLuint textureID;
    std::string name;
};

unsigned int loadTexture(const char* path, glm::vec3 fallbackColor) {
    unsigned int textureID;
    glGenTextures(1, &textureID);
    int width, height, nrComponents;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format = (nrComponents == 4) ? GL_RGBA : GL_RGB;
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        stbi_image_free(data);
    } else {
        std::cout << "Failed to load texture: " << path << " - Using fallback color." << std::endl;
        unsigned char colorData[] = { (unsigned char)(fallbackColor.r * 255), (unsigned char)(fallbackColor.g * 255), (unsigned char)(fallbackColor.b * 255) };
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, colorData);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        stbi_image_free(data);
    }
    return textureID;
}

void generateSphere(float radius, int sectors, int stacks, std::vector<float>& vertices, std::vector<unsigned int>& indices) {
    for (int i = 0; i <= stacks; ++i) {
        float V = (float)i / (float)stacks;
        float phi = V * glm::pi<float>();
        for (int j = 0; j <= sectors; ++j) {
            float U = (float)j / (float)sectors;
            float theta = U * (glm::pi<float>() * 2.0f);
            float x = cos(theta) * sin(phi);
            float y = cos(phi);
            float z = sin(theta) * sin(phi);
            vertices.push_back(x * radius); vertices.push_back(y * radius); vertices.push_back(z * radius);
            vertices.push_back(x); vertices.push_back(y); vertices.push_back(z);
            vertices.push_back(U); vertices.push_back(V);
        }
    }
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < sectors; ++j) {
            int first = i * (sectors + 1) + j;
            int second = first + sectors + 1;
            indices.push_back(first); indices.push_back(second); indices.push_back(first + 1);
            indices.push_back(second); indices.push_back(second + 1); indices.push_back(first + 1);
        }
    }
}

void setupSphere(Sphere& sphere, int sectors = 36, int stacks = 18) {
    std::vector<float> vertices;
    std::vector<unsigned int> indices;
    generateSphere(sphere.radius, sectors, stacks, vertices, indices);
    sphere.indexCount = indices.size();

    glGenVertexArrays(1, &sphere.VAO);
    glGenBuffers(1, &sphere.VBO);
    glGenBuffers(1, &sphere.EBO);

    glBindVertexArray(sphere.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, sphere.VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sphere.EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) != GLFW_PRESS) {
        firstMouse = true;
        return;
    }
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);
    if (firstMouse) {
        lastX = xpos; lastY = ypos; firstMouse = false;
    }
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; 
    lastX = xpos; lastY = ypos;

    float sensitivity = 0.2f;
    yaw += xoffset * sensitivity;
    pitch += yoffset * sensitivity;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) {
        glfwGetCursorPos(window, &mouseX, &mouseY);
        
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = glm::lookAt(cameraPos, cameraTarget, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::vec4 viewport = glm::vec4(0.0f, 0.0f, (float)SCR_WIDTH, (float)SCR_HEIGHT);
        
        float glY = SCR_HEIGHT - mouseY;
        glm::vec3 rayStart = glm::unProject(glm::vec3(mouseX, glY, 0.0f), view, projection, viewport);
        glm::vec3 rayEnd = glm::unProject(glm::vec3(mouseX, glY, 1.0f), view, projection, viewport);
        glm::vec3 rayDir = glm::normalize(rayEnd - rayStart);

        Sphere sun = { glm::vec3(-2.0f, 1.2f, 0.0f), 1.2f, 0,0,0,0,0, "Sun (Red Sphere)" };
        Sphere earth = { glm::vec3(2.0f, 0.6f, 0.0f), 0.6f, 0,0,0,0,0, "Earth (Blue Sphere)" };

        auto raySphereIntersect = [](glm::vec3 rayOrigin, glm::vec3 rayDir, glm::vec3 sphereCenter, float sphereRadius) {
            glm::vec3 L = sphereCenter - rayOrigin;
            float tca = glm::dot(L, rayDir);
            if (tca < 0) return false;
            float d2 = glm::dot(L, L) - tca * tca;
            return d2 <= (sphereRadius * sphereRadius);
        };

        if (raySphereIntersect(rayStart, rayDir, sun.position, sun.radius)) {
            glfwSetWindowTitle(window, sun.name.c_str());
        } else if (raySphereIntersect(rayStart, rayDir, earth.position, earth.radius)) {
            glfwSetWindowTitle(window, earth.name.c_str());
        } else {
            glfwSetWindowTitle(window, "Clicked Empty Space");
        }
    }
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_W && action == GLFW_PRESS) {
        isWireframe = !isWireframe;
        if (isWireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        else glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
out vec3 FragPos; out vec3 Normal; out vec2 TexCoords;
uniform mat4 model; uniform mat4 view; uniform mat4 projection;
void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;  
    TexCoords = aTexCoords;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;
in vec3 FragPos; in vec3 Normal; in vec2 TexCoords;

uniform sampler2D texture_diffuse1;
uniform vec3 lightPos;     
uniform vec3 viewPos;      
uniform vec3 lightColor;   
uniform bool isLightSource; 
uniform bool isGrid; // 是否是地面

void main() {
    vec3 finalTexColor;
    
    // 如果是地面，程序化生成抗锯齿网格
    if (isGrid) {
        vec3 baseColor = vec3(0.05, 0.15, 0.05); // 深绿色底色
        float gridScale = 1.0; 
        vec2 coord = FragPos.xz * gridScale; 
        
        // fwidth 计算导数，实现抗锯齿
        vec2 derivative = fwidth(coord); 
        vec2 grid = abs(fract(coord - 0.5) - 0.5) / derivative;
        float line = min(grid.x, grid.y);
        
        // 距离淡出效果 (5.0 到 30.0 的距离内逐渐隐去网格线)
        float distanceToCam = length(viewPos - FragPos);
        float fade = 1.0 - smoothstep(5.0, 30.0, distanceToCam); 
        
        if (line < 1.0 && fade > 0.0) {
            vec3 lineColor = vec3(0.2, 0.8, 0.2); // 亮绿色网格线
            finalTexColor = mix(baseColor, lineColor, fade);
        } else {
            finalTexColor = baseColor;
        }
    } else {
        // 球体正常采样纹理
        finalTexColor = vec3(texture(texture_diffuse1, TexCoords));
    }

    // 太阳自发光
    if (isLightSource) { 
        FragColor = vec4(finalTexColor * 1.5, 1.0); 
        return; 
    }

    // 光照计算
    float ambientStrength = 0.2;
    vec3 ambient = ambientStrength * lightColor;

    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    
    // 距离衰减
    float distance = length(lightPos - FragPos);
    float constant = 1.0;
    float linear = 0.09;    
    float quadratic = 0.032; 
    float attenuation = 1.0 / (constant + linear * distance + quadratic * (distance * distance));    
    
    vec3 diffuse = diff * lightColor * attenuation;

    // 高光
    float specularStrength = 0.5;
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
    vec3 specular = specularStrength * spec * lightColor * attenuation;

    vec3 result = (ambient + diffuse + specular) * finalTexColor;
    FragColor = vec4(result, 1.0);
}
)";

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "3D Spheres - Lighting & Texture", NULL, NULL);
    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE;
    glewInit();

    glEnable(GL_DEPTH_TEST);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetKeyCallback(window, key_callback);

    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    Sphere sun = { glm::vec3(-2.0f, 1.2f, 0.0f), 1.2f, 0,0,0,0,0, "Sun (Red Sphere)" };
    Sphere earth = { glm::vec3(2.0f, 0.6f, 0.0f), 0.6f, 0,0,0,0,0, "Earth (Blue Sphere)" };
    
    setupSphere(sun);
    setupSphere(earth);
    
    sun.textureID = loadTexture("textures/sun.jpg", glm::vec3(1.0f, 0.2f, 0.2f));
    earth.textureID = loadTexture("textures/earth.jpg", glm::vec3(0.2f, 0.5f, 1.0f));

    // 地面顶点数据
    float planeVertices[] = {
        // positions          // normals         // texcoords (虽然不用贴图了，但结构保留)
         10.0f, 0.0f,  10.0f, 0.0f, 1.0f, 0.0f,  5.0f,  0.0f,
        -10.0f, 0.0f,  10.0f, 0.0f, 1.0f, 0.0f,  0.0f,  0.0f,
        -10.0f, 0.0f, -10.0f, 0.0f, 1.0f, 0.0f,  0.0f,  5.0f,
         10.0f, 0.0f,  10.0f, 0.0f, 1.0f, 0.0f,  5.0f,  0.0f,
        -10.0f, 0.0f, -10.0f, 0.0f, 1.0f, 0.0f,  0.0f,  5.0f,
         10.0f, 0.0f, -10.0f, 0.0f, 1.0f, 0.0f,  5.0f,  5.0f
    };
    unsigned int planeVAO, planeVBO;
    glGenVertexArrays(1, &planeVAO);
    glGenBuffers(1, &planeVBO);
    glBindVertexArray(planeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(planeVertices), planeVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    
    // 注意：不需要 planeTexture 了！

    while (!glfwWindowShouldClose(window)) {
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);

        glm::vec3 front;
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        cameraPos = cameraTarget - glm::normalize(front) * 8.0f; 

        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = glm::lookAt(cameraPos, cameraTarget, glm::vec3(0.0f, 1.0f, 0.0f));

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
        
        glUniform3fv(glGetUniformLocation(shaderProgram, "lightPos"), 1, glm::value_ptr(sun.position));
        glUniform3fv(glGetUniformLocation(shaderProgram, "viewPos"), 1, glm::value_ptr(cameraPos));
        glUniform3f(glGetUniformLocation(shaderProgram, "lightColor"), 1.0f, 1.0f, 1.0f);

        // 1. 绘制地面 (程序化网格)
        glm::mat4 model = glm::mat4(1.0f);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniform1i(glGetUniformLocation(shaderProgram, "isLightSource"), false);
        glUniform1i(glGetUniformLocation(shaderProgram, "isGrid"), true); // 开启网格
        glBindVertexArray(planeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // 2. 绘制太阳
        glUniform1i(glGetUniformLocation(shaderProgram, "isGrid"), false); // 关闭网格
        model = glm::mat4(1.0f);
        model = glm::translate(model, sun.position);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniform1i(glGetUniformLocation(shaderProgram, "isLightSource"), true); 
        glBindTexture(GL_TEXTURE_2D, sun.textureID);
        glBindVertexArray(sun.VAO);
        glDrawElements(GL_TRIANGLES, sun.indexCount, GL_UNSIGNED_INT, 0);

        // 3. 绘制地球
        model = glm::mat4(1.0f);
        model = glm::translate(model, earth.position);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniform1i(glGetUniformLocation(shaderProgram, "isLightSource"), false);
        glBindTexture(GL_TEXTURE_2D, earth.textureID);
        glBindVertexArray(earth.VAO);
        glDrawElements(GL_TRIANGLES, earth.indexCount, GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();
    return 0;
}