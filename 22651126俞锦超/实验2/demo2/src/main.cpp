// ============================================================
// 第二次作业：太阳光照 + 图片纹理映射 + 鼠标选择
//
// 模块划分：
//   interaction/  鼠标拖动旋转、滚轮缩放、点击拾取射线
//   lighting/     太阳平行光参数与 uniform 上传
//   texture/      PNG 解码、OpenGL 纹理创建（图片纹理映射）
//   shader/       GLSL 编译、main 槽位为空时回退到 base 默认着色器
//   scene/        球体/地面网格与场景物体
//   render/       3D 绘制流程（光照 + 纹理 + 选中高亮）
//   ui/           点阵字体 HUD 与物体名称标签
//
// 所有鼠标/键盘事件的消费与分发都集中在本文件，模块之间不互相监听事件。
// ============================================================

#include "interaction/Camera.h"
#include "interaction/MouseController.h"
#include "interaction/Picking.h"
#include "lighting/Lighting.h"
#include "render/Renderer.h"
#include "scene/Scene.h"
#include "texture/ImageLoader.h"
#include "ui/TextRenderer.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace {

constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;

struct Options {
    std::string screenshotPath;  // 非空时渲染若干帧后截图退出
    int frames = 4;
    int select = 0;              // 初始选中的 pickId
    bool hasClick = false;       // 启动时模拟一次鼠标点击（便于自动化验证）
    double clickX = 0.0;
    double clickY = 0.0;
};

// 所有 GL 资源都放在这里，确保在销毁窗口前析构。
struct AppState {
    explicit AppState(GLFWwindow* w) : window(w), mouse(camera) {}

    GLFWwindow* window = nullptr;
    OrbitCamera camera;
    MouseController mouse;

    Scene scene;
    Lighting lighting;
    Renderer renderer;
    TextRenderer text;

    std::vector<PickTarget> pickTargets;
    int selectedPickId = 0;
    std::string selectedName = "RED SPHERE";
    std::string shaderDir;
    std::string assetDir;
};

// 优先使用当前目录下的 shader/assets（build 目录中已复制一份），
// 否则回退到编译期记录的源码路径。
std::string resolveDir(const std::string& local, const std::string& builtin) {
    std::error_code ec;
    if (std::filesystem::exists(local, ec)) {
        return local;
    }
    return builtin;
}

void updateWindowTitle(AppState& app) {
    const std::string title = "Experiment 2 - Selected: " + app.selectedName;
    glfwSetWindowTitle(app.window, title.c_str());
}

// 处理所有已经结束的“单击”（由 MouseController 判定不是拖拽）。
void processClicks(AppState& app, int framebufferWidth, int framebufferHeight) {
    int windowWidth = 0;
    int windowHeight = 0;
    glfwGetWindowSize(app.window, &windowWidth, &windowHeight);
    if (windowWidth <= 0 || windowHeight <= 0) {
        return;
    }

    double cursorX = 0.0;
    double cursorY = 0.0;
    while (app.mouse.consumeClick(cursorX, cursorY)) {
        // 窗口坐标 -> 帧缓冲坐标（处理 HiDPI 缩放）。
        const float pixelX = static_cast<float>(cursorX * framebufferWidth / windowWidth);
        const float pixelY = static_cast<float>(cursorY * framebufferHeight / windowHeight);

        const glm::mat4 view = app.camera.viewMatrix();
        const glm::mat4 projection = app.camera.projectionMatrix(
            static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight));

        const Ray ray = screenRay(pixelX, pixelY, framebufferWidth, framebufferHeight,
                                  view, projection);
        const int hitId = pickClosest(ray, app.pickTargets);

        app.selectedPickId = hitId;
        if (const SceneObject* object = app.scene.findPickObject(hitId)) {
            app.selectedName = object->name;
        } else {
            app.selectedName = "NONE";
        }
        std::printf("[interaction] 点击命中: %s\n", app.selectedName.c_str());
        updateWindowTitle(app);
    }
}

// 把世界坐标投影到屏幕像素坐标；返回 false 表示在相机背后。
bool projectToScreen(const glm::vec3& world, const glm::mat4& view, const glm::mat4& projection,
                     int width, int height, float& outX, float& outY) {
    const glm::vec4 clip = projection * view * glm::vec4(world, 1.0f);
    if (clip.w <= 0.0001f) {
        return false;
    }
    const glm::vec3 ndc = glm::vec3(clip) / clip.w;
    outX = (ndc.x * 0.5f + 0.5f) * static_cast<float>(width);
    outY = (1.0f - (ndc.y * 0.5f + 0.5f)) * static_cast<float>(height);
    return true;
}

void drawHud(AppState& app, int width, int height) {
    app.text.begin(width, height);

    // 根据分辨率自适应 HUD 缩放
    const float uiScale = std::max(1.5f, static_cast<float>(width) / 640.0f);
    const float titleScale = uiScale * 1.15f;
    const float bodyScale = uiScale * 0.9f;

    const std::string line1 = "EXPERIMENT 2  -  SUN LIGHT + IMAGE TEXTURE";
    const std::string line2 = "SUN: DIRECTIONAL LIGHT   TEXTURE: ASSETS/CHECKER.PNG";
    const std::string line3 = "LEFT DRAG: ORBIT   SCROLL: ZOOM   R: RESET   CLICK: SELECT";
    const std::string line4 = "SELECTED: " + app.selectedName;

    const float lineGap = app.text.textHeight(bodyScale) * 1.45f;
    const float panelX = 16.0f;
    const float panelY = 16.0f;
    const float padding = 14.0f;
    const float contentWidth = std::max({app.text.textWidth(line1, titleScale),
                                         app.text.textWidth(line2, bodyScale),
                                         app.text.textWidth(line3, bodyScale),
                                         app.text.textWidth(line4, bodyScale)});
    const float panelWidth = contentWidth + padding * 2.0f;
    const float panelHeight = app.text.textHeight(titleScale) + lineGap * 3.0f + padding * 2.0f;

    app.text.drawRect(panelX, panelY, panelWidth, panelHeight, glm::vec4(0.02f, 0.03f, 0.05f, 0.72f));

    float cursorY = panelY + padding;
    app.text.drawText(panelX + padding, cursorY, titleScale, line1, glm::vec4(1.0f));
    cursorY += lineGap;
    app.text.drawText(panelX + padding, cursorY, bodyScale, line2, glm::vec4(0.72f, 0.78f, 0.86f, 1.0f));
    cursorY += lineGap;
    app.text.drawText(panelX + padding, cursorY, bodyScale, line3, glm::vec4(0.72f, 0.78f, 0.86f, 1.0f));
    cursorY += lineGap;
    app.text.drawText(panelX + padding, cursorY, bodyScale, line4,
                      glm::vec4(0.45f, 0.78f, 1.0f, 1.0f));

    // 在选中物体上方绘制名称标签（点击选择的即时反馈）。
    if (const SceneObject* object = app.scene.findPickObject(app.selectedPickId)) {
        const float radius = glm::length(glm::vec3(object->model[0]));
        const glm::vec3 world = glm::vec3(object->model[3]) +
                                glm::vec3(0.0f, radius + 0.18f, 0.0f);

        float screenX = 0.0f;
        float screenY = 0.0f;
        const float aspect = static_cast<float>(width) / static_cast<float>(height);
        const glm::mat4 view = app.camera.viewMatrix();
        const glm::mat4 projection = app.camera.projectionMatrix(aspect);

        if (projectToScreen(world, view, projection, width, height, screenX, screenY)) {
            const float labelScale = uiScale * 0.85f;
            const float textWidth = app.text.textWidth(object->name, labelScale);
            const float textHeight = app.text.textHeight(labelScale);
            float labelX = screenX - textWidth * 0.5f;
            float labelY = screenY - textHeight - 10.0f;
            labelX = std::clamp(labelX, 8.0f, std::max(8.0f, static_cast<float>(width) - textWidth - 8.0f));
            labelY = std::clamp(labelY, 8.0f, std::max(8.0f, static_cast<float>(height) - textHeight - 8.0f));

            app.text.drawRect(labelX - 8.0f, labelY - 6.0f, textWidth + 16.0f, textHeight + 12.0f,
                              glm::vec4(0.01f, 0.02f, 0.03f, 0.65f));
            app.text.drawText(labelX, labelY, labelScale, object->name,
                              glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
        }
    }

    app.text.end();
}

// 从默认帧缓冲读取像素并保存为 PNG（开发/验证用）。
bool captureScreenshot(const std::string& path, int width, int height, std::string& error) {
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // OpenGL 原点在左下角，PNG 原点在左上角，翻转行序。
    const size_t rowBytes = static_cast<size_t>(width) * 3;
    std::vector<unsigned char> flipped(pixels.size());
    for (int y = 0; y < height; ++y) {
        std::memcpy(flipped.data() + static_cast<size_t>(y) * rowBytes,
                    pixels.data() + static_cast<size_t>(height - 1 - y) * rowBytes,
                    rowBytes);
    }
    return ImageLoader::savePNG(path, width, height, 3, flipped.data(), error);
}

// ---------------- GLFW 事件回调：统一转发到 AppState ----------------

void cursorPosCallback(GLFWwindow* window, double x, double y) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (app != nullptr) {
        app->mouse.onCursorPos(x, y);
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (app != nullptr) {
        app->mouse.onMouseButton(button, action);
    }
}

void scrollCallback(GLFWwindow* window, double /*xOffset*/, double yOffset) {
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (app != nullptr) {
        app->mouse.onScroll(yOffset);
    }
}

void keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    if (action != GLFW_PRESS) {
        return;
    }
    auto* app = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if ((key == GLFW_KEY_R) && app != nullptr) {
        app->camera.reset();
        std::printf("[interaction] 视角已重置\n");
    }
}

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--screenshot" && i + 1 < argc) {
            options.screenshotPath = argv[++i];
        } else if (arg == "--frames" && i + 1 < argc) {
            options.frames = std::max(1, std::atoi(argv[++i]));
        } else if (arg == "--select" && i + 1 < argc) {
            options.select = std::atoi(argv[++i]);
        } else if (arg == "--click" && i + 2 < argc) {
            options.hasClick = true;
            options.clickX = std::atof(argv[++i]);
            options.clickY = std::atof(argv[++i]);
        } else if (arg == "--help") {
            std::printf(
                "用法: %s [--screenshot out.png] [--frames N] [--select ID] [--click X Y]\n"
                "  --screenshot  渲染若干帧后保存截图并退出\n"
                "  --select      启动时选中的球体 (0=红球, 1=纹理球, -1=无)\n"
                "  --click       启动时在窗口坐标 (X, Y) 模拟一次左键单击\n",
                argv[0]);
            std::exit(0);
        }
    }
    return options;
}

}  // namespace

int main(int argc, char** argv) {
    const Options options = parseOptions(argc, argv);

    if (!glfwInit()) {
        std::fprintf(stderr, "GLFW 初始化失败\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(kWindowWidth, kWindowHeight,
                                          "Experiment 2 - Lighting & Texture", nullptr, nullptr);
    if (window == nullptr) {
        std::fprintf(stderr, "创建窗口失败\n");
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(options.screenshotPath.empty() ? 1 : 0);

    glewExperimental = GL_TRUE;
    const GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK) {
        // WSLg 通过 EGL 提供 OpenGL，没有 GLX display，GLEW 会返回
        // GLEW_ERROR_NO_GLX_DISPLAY；但核心 GL 函数指针已经加载完成。
        const bool usableWithoutGlx =
            glewStatus == GLEW_ERROR_NO_GLX_DISPLAY &&
            glGenVertexArrays != nullptr && glCreateShader != nullptr;
        if (!usableWithoutGlx) {
            std::fprintf(stderr, "GLEW 初始化失败: %s\n", glewGetErrorString(glewStatus));
            glfwDestroyWindow(window);
            glfwTerminate();
            return 1;
        }
        std::fprintf(stderr, "警告: 当前环境无 GLX display（WSLg/EGL），GLEW 继续以核心函数运行\n");
    }
    // GLEW 在 core profile 下可能留下一个无效枚举错误，先清掉。
    while (glGetError() != GL_NO_ERROR) {
    }

    std::printf("OpenGL: %s\n", glGetString(GL_VERSION));
    std::printf("Renderer: %s\n", glGetString(GL_RENDERER));

    // GL 资源在 AppState 生命周期内创建和销毁，必须在窗口销毁之前。
    int exitCode = 0;
    {
        AppState app(window);
        glfwSetWindowUserPointer(window, &app);

        app.shaderDir = resolveDir("shader", EXPERIMENT_SHADER_DIR);
        app.assetDir = resolveDir("assets", EXPERIMENT_ASSET_DIR);

        std::string error;
        bool ready = true;
        if (!app.scene.load(app.assetDir, error)) {
            std::fprintf(stderr, "场景加载失败: %s\n", error.c_str());
            ready = false;
        }
        if (ready && !app.renderer.init(app.shaderDir, error)) {
            std::fprintf(stderr, "渲染器初始化失败: %s\n", error.c_str());
            ready = false;
        }
        if (ready && !app.text.init(error)) {
            std::fprintf(stderr, "UI 初始化失败: %s\n", error.c_str());
            ready = false;
        }

        if (!ready) {
            // 不在这里销毁窗口：先让 AppState 析构释放 GL 资源。
            exitCode = 1;
        } else {
            app.pickTargets = app.scene.pickTargets();
            app.selectedPickId = options.select;
            if (const SceneObject* object = app.scene.findPickObject(options.select)) {
                app.selectedName = object->name;
            } else {
                app.selectedName = "NONE";
            }

            glfwSetCursorPosCallback(window, cursorPosCallback);
            glfwSetMouseButtonCallback(window, mouseButtonCallback);
            glfwSetScrollCallback(window, scrollCallback);
            glfwSetKeyCallback(window, keyCallback);

            // 初始化最后一次光标位置，避免第一次按下时使用 (0,0)。
            double initialX = 0.0;
            double initialY = 0.0;
            glfwGetCursorPos(window, &initialX, &initialY);
            app.mouse.onCursorPos(initialX, initialY);

            // 自动化验证：把一次“按下+松开”喂给 MouseController，
            // 后续由主循环的 processClicks 走与真实鼠标完全相同的拾取路径。
            if (options.hasClick) {
                app.mouse.onCursorPos(options.clickX, options.clickY);
                app.mouse.onMouseButton(GLFW_MOUSE_BUTTON_LEFT, GLFW_PRESS);
                app.mouse.onMouseButton(GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE);
            }

            updateWindowTitle(app);

            int frameIndex = 0;
            bool screenshotSaved = false;

            while (!glfwWindowShouldClose(window)) {
                glfwPollEvents();

                int framebufferWidth = 0;
                int framebufferHeight = 0;
                glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
                if (framebufferWidth <= 0 || framebufferHeight <= 0) {
                    glfwWaitEventsTimeout(0.05);
                    continue;
                }

                processClicks(app, framebufferWidth, framebufferHeight);

                glViewport(0, 0, framebufferWidth, framebufferHeight);
                glClearColor(0.03f, 0.045f, 0.06f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

                // 3D：光照 + 纹理 + 选中高亮
                app.renderer.drawScene(app.scene, app.lighting, app.camera,
                                       static_cast<float>(framebufferWidth) /
                                           static_cast<float>(framebufferHeight),
                                       app.selectedPickId);

                // 2D：HUD 和名称标签
                drawHud(app, framebufferWidth, framebufferHeight);

                ++frameIndex;
                if (!options.screenshotPath.empty() && frameIndex >= options.frames) {
                    std::string captureError;
                    if (captureScreenshot(options.screenshotPath, framebufferWidth,
                                          framebufferHeight, captureError)) {
                        std::printf("[screenshot] 已保存: %s\n", options.screenshotPath.c_str());
                        screenshotSaved = true;
                    } else {
                        std::fprintf(stderr, "截图失败: %s\n", captureError.c_str());
                    }
                    glfwSetWindowShouldClose(window, GLFW_TRUE);
                }

                glfwSwapBuffers(window);
            }

            if (!options.screenshotPath.empty() && !screenshotSaved) {
                std::fprintf(stderr, "截图未生成\n");
            }
        }
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
