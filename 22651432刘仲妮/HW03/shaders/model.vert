#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec3 aColor;
layout (location = 3) in vec3 aEmission;

uniform mat4 view;
uniform mat4 projection;

out vec3 pos;
out vec3 normal;
out vec3 color;
out vec3 emission;

void main()
{
    // 读模型时已经做了平移和等比缩放，顶点现在就在世界坐标系里。
    pos = aPos;
    normal = aNormal;
    color = aColor;
    emission = aEmission;
    gl_Position = projection * view * vec4(pos, 1.0);
}
