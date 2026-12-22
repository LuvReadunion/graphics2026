#include "app.hpp"
#include <iostream>
#include <cstdio>

App app;

void onKey(GLFWwindow* window, int key, int, int action, int) {
    if (action == GLFW_RELEASE) return;
    if (key == GLFW_KEY_COMMA || key == GLFW_KEY_PERIOD) {
        app.paused = true;
        app.days += key == GLFW_KEY_COMMA ? -0.1 : 0.1;
        if (std::abs(app.days) < 1e-9) app.days = 0;
    }
    if (action != GLFW_PRESS) return;
    if (key >= GLFW_KEY_1 && key <= GLFW_KEY_4) app.render.mode = key - GLFW_KEY_0;
    switch (key) {
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, true); break;
        case GLFW_KEY_R: app = App{}; break;
        case GLFW_KEY_G: app.render.coarse = !app.render.coarse; break;
        case GLFW_KEY_W: app.render.wireframe = !app.render.wireframe; break;
        case GLFW_KEY_O: app.render.orbits = !app.render.orbits; break;
        case GLFW_KEY_H: app.showUI = !app.showUI; break;
        case GLFW_KEY_SLASH: app.showUI = true; app.help = !app.help; break;
        case GLFW_KEY_SPACE: app.paused = !app.paused; break;
        case GLFW_KEY_LEFT_BRACKET: app.speed = std::max(0.125f, app.speed/2); break;
        case GLFW_KEY_RIGHT_BRACKET: app.speed = std::min(32.f, app.speed*2); break;
        case GLFW_KEY_E: app.eclipse(); break;
        case GLFW_KEY_S: app.render.mode = 3; app.render.shadows = !app.render.shadows; break;
        case GLFW_KEY_F:
            app.focus(app.view.focus == app.selection ? None : app.selection);
            break;
        case GLFW_KEY_0: app.focus(None); break;
    }
}

void onMove(GLFWwindow*, double x, double y) {
    if (!app.pressing) return;
    double dx = x - app.startX, dy = y - app.startY;
    if (dx*dx + dy*dy > 16) app.dragging = true;
    if (!app.dragging) return;
    app.view.yaw = app.startYaw - float(dx)*0.006f;
    app.view.pitch = std::clamp(app.startPitch + float(dy)*0.006f, -1.54f, 1.54f);
}

void onMouse(GLFWwindow* window, int button, int action, int) {
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    if (action == GLFW_PRESS) {
        app.pressing = true;
        app.dragging = false;
        app.startX = x; app.startY = y;
        app.startYaw = app.view.yaw; app.startPitch = app.view.pitch;
    } else if (app.pressing) {
        onMove(window, x, y);
        app.pressing = false;
        if (app.dragging) return;
        int w, h;
        glfwGetWindowSize(window, &w, &h);
        if (w <= 0 || h <= 0) return;
        int mode = app.showUI ? Hud::modeAt(x, y, h) : 0;
        if (mode) { app.render.mode = mode; return; }
        Scene s = sceneAt(app.days);
        Camera cam(s, app.view, float(w)/h);
        app.selection = pick(s, cam, x, y, w, h);
        app.showUI = true;
    }
}

void onScroll(GLFWwindow*, double, double dy) {
    app.view.zoom = std::clamp(app.view.zoom * std::exp(0.09f * float(dy)), 0.38f, 4.f);
}

void run(GLFWwindow* window, bool check) {
    Graphics graphics;
    Hud hud;
    glfwSetKeyCallback(window, onKey);
    glfwSetMouseButtonCallback(window, onMouse);
    glfwSetCursorPosCallback(window, onMove);
    glfwSetScrollCallback(window, onScroll);
    std::string previousTitle;
    double previous = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        int width, height, w, h;
        glfwGetFramebufferSize(window, &width, &height);
        glfwGetWindowSize(window, &w, &h);
        if (!width || !height || !w || !h) { glfwWaitEventsTimeout(0.1); continue; }

        double now = glfwGetTime();
        double dt = std::min(0.1, now - previous);
        previous = now;
        if (!app.paused) app.days += dt * app.speed * 0.45;

        // 暂停时显示精确到 0.1 日的时间，便于逐步比较同一时刻的效果。
        const char* names[] = {"太阳 Sun", "地球 Earth", "月球 Moon", "日地月系统"};
        std::string title = names[app.selection];
        if (app.paused) {
            char time[80];
            std::snprintf(time, sizeof(time), "    ·    模拟时间  %.1f 天", app.days);
            title += time;
        }
        if (title != previousTitle) {
            glfwSetWindowTitle(window, title.c_str());
            previousTitle = title;
        }

        Scene s = sceneAt(app.days);
        Camera cam(s, app.view, float(width)/height);
        glViewport(0, 0, width, height);
        graphics.draw(s, cam, app.render, app.days);
        if (app.showUI) hud.draw(app, s, cam, w, h);
        if (check) {
            glFinish();
            if (glGetError() != GL_NO_ERROR) throw std::runtime_error("OpenGL 绘制失败");
            std::cout << "OK  " << glGetString(GL_RENDERER) << "  " << glGetString(GL_VERSION) << '\n';
            return;
        }
        glfwSwapBuffers(window);
        if (app.paused) glfwWaitEventsTimeout(0.12);
        else glfwPollEvents();
    }
}

int main(int argc, char** argv) {
    glfwSetErrorCallback([](int, const char* message) { std::cerr << message << '\n'; });
    if (!glfwInit()) return 1;
    bool check = argc == 2 && std::string(argv[1]) == "--check";
    if (check) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    GLFWwindow* window = glfwCreateWindow(1200, 750, "日地月系统", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwSetWindowSizeLimits(window, 720, 460, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    int status = 0;
    try { run(window, check); }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; status = 1; }
    glfwDestroyWindow(window);
    glfwTerminate();
    return status;
}
