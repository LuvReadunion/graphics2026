#include <GLFW/glfw3.h>
#include <stdio.h>

// 窗口宽度和高度
#define WIDTH 640
#define HEIGHT 480

int main(void)
{
    // 1. 初始化 GLFW
    if (!glfwInit()) {
        printf("GLFW 初始化失败！\n");
        return -1;
    }

    // 2. 创建窗口
    GLFWwindow* window = glfwCreateWindow(
        WIDTH,
        HEIGHT,
        "My OpenGL Square",
        NULL,
        NULL
    );

    if (!window) {
        printf("窗口创建失败！\n");
        glfwTerminate();
        return -1;
    }

    // 3. 设置当前 OpenGL 上下文
    glfwMakeContextCurrent(window);

    // 4. 设置背景颜色为黑色
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    // 5. 主循环
    while (!glfwWindowShouldClose(window))
    {
        // 清空屏幕
        glClear(GL_COLOR_BUFFER_BIT);

        // 设置投影坐标范围
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(-1, 1, -1, 1, -1, 1);

        // 设置模型视图矩阵
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        // 设置正方形颜色：红色
        glColor3f(1.0f, 0.0f, 0.0f);

        // 绘制正方形
        glBegin(GL_POLYGON);
            glVertex2f(-0.5f, -0.5f);
            glVertex2f( 0.5f, -0.5f);
            glVertex2f( 0.5f,  0.5f);
            glVertex2f(-0.5f,  0.5f);
        glEnd();

        // 显示绘制结果
        glfwSwapBuffers(window);

        // 处理键盘和窗口事件
        glfwPollEvents();

        // 按 ESC 退出
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
    }

    // 6. 释放资源
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
