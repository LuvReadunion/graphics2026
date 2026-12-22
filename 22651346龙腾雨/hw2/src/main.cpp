// ============================================================================
// hw2：太阳系 3D 模型 (Modern OpenGL 3.3 Core + GLFW)
// 核心特性：
//   1. 参数方程生成 3D 球体（位置、法向量、无缝 UV 纹理坐标）+ 土星光环
//   2. 太阳中心点光源 + 自发光太阳 + 独立 GLSL 自定义 Blinn-Phong 光照与衰减
//   3. stb_image.h 本地行星 JPG/PNG 纹理映射（含详细错误提示与安全回退）
//   4. 屏幕反投影 + 射线-球体求交 (Ray-Sphere Intersection) 鼠标拾取天体
//      同步反馈：窗口标题栏 + 控制台输出 + Dear ImGui HUD + 3D 高亮光环
//   5. 黑色宇宙星空背景 + 底部绿色参考网格 + 完整键鼠视角漫游交互
// ============================================================================

#define GLFW_INCLUDE_NONE
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#undef STB_IMAGE_IMPLEMENTATION

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

#include "Camera.h"
#include "Picking.h"
#include "SceneHelpers.h"
#include "Shader.h"
#include "SolarSystem.h"
#include "Sphere.h"

#include <cmath>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

// ============================================================================
// 全局交互与场景状态
// ============================================================================
struct AppState
{
    Camera      camera;
    SolarSystem solarSystem;

    int   selectedIndex = -1;     // 当前鼠标选中的天体索引（-1 表示未选中）
    bool  paused        = false;  // 是否暂停运动动画
    float timeScale     = 1.0f;   // 动画时间倍率
    bool  showGrid      = true;   // 是否显示底部绿色参考网格
    bool  showOrbits    = true;   // 是否显示公转轨道线
    bool  showStars     = true;   // 是否显示深空背景星点
    bool  showHUD       = true;   // 是否显示 ImGui 交互面板
    bool  followTarget  = false;  // 相机是否跟随选中天体
    bool  hasChineseFont = false; // 是否成功加载系统中文字体（供 ImGui 显示中文）

    // 鼠标拖拽与单击区分状态（左键轻微点击 < 5px 触发射线拾取，拖拽 >= 5px 或右键拖拽旋转视角）
    bool   leftMouseDown  = false;
    bool   rightMouseDown = false;
    bool   isDragging     = false;
    double pressX         = 0.0;
    double pressY         = 0.0;
    double lastMouseX     = 0.0;
    double lastMouseY     = 0.0;

    // 缓存最新视图与投影矩阵供鼠标点击拾取使用
    glm::mat4 lastView       = glm::mat4(1.0f);
    glm::mat4 lastProjection = glm::mat4(1.0f);
    glm::vec3 prevFollowPos  = glm::vec3(0.0f);
};

static AppState gApp;

// ============================================================================
// 选中天体反馈：同步更新 GLFW 窗口标题栏 + 控制台打印详细信息
// ============================================================================
static void applySelection(GLFWwindow* window, int newIndex, float hitDist = -1.0f)
{
    gApp.selectedIndex = newIndex;

    if (newIndex >= 0 && newIndex < static_cast<int>(gApp.solarSystem.bodies.size())) {
        const auto& body = gApp.solarSystem.bodies[newIndex];
        gApp.prevFollowPos = body.worldPosition;

        // 1. 同步更新 GLFW 窗口标题栏（GLFW 3.3+ 原生支持 UTF-8 中英文标题）
        std::string title = "Solar System 3D - 太阳系 3D 模型 | 当前选中: "
                          + body.nameCN + " (" + body.nameEN + ")";
        glfwSetWindowTitle(window, title.c_str());

        // 2. 控制台打印详细信息
        std::cout << "\n================ [鼠标拾取命中天体] ================" << std::endl;
        std::cout << "  名称 : " << body.nameCN << " (" << body.nameEN << ")  [" << body.categoryCN << "]" << std::endl;
        std::cout << "  简介 : " << body.descriptionCN << std::endl;
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "  坐标 : (" << body.worldPosition.x << ", "
                  << body.worldPosition.y << ", " << body.worldPosition.z << ")"
                  << " | 球体半径: " << body.radius;
        if (hitDist > 0.0f) {
            std::cout << " | 射线命中距离: " << hitDist;
        }
        std::cout << "\n====================================================" << std::endl;
    } else {
        gApp.followTarget = false;
        glfwSetWindowTitle(window, "Solar System 3D - 太阳系 3D 模型 | 左键点击星球查看名称");
        std::cout << "[鼠标拾取] 点击空白宇宙区域，已取消天体选中。" << std::endl;
    }
}

// 执行一次基于当前屏幕坐标的 Ray-Sphere 拾取
static void performPickingAt(GLFWwindow* window, double mouseX, double mouseY)
{
    int winW = 0, winH = 0;
    // 注意：glfwGetCursorPos 返回窗口坐标系，因此必须用 glfwGetWindowSize（避免高 DPI 缩放偏移）
    glfwGetWindowSize(window, &winW, &winH);
    if (winW <= 0 || winH <= 0) return;

    Ray ray = screenPointToWorldRay(mouseX, mouseY, winW, winH,
                                    gApp.lastView, gApp.lastProjection,
                                    gApp.camera.position);

    float hitDist = -1.0f;
    int hitIdx = pickClosestBody(ray, gApp.solarSystem.bodies, &hitDist);
    applySelection(window, hitIdx, hitDist);
}

// ============================================================================
// GLFW 回调函数
// ============================================================================
static void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
    if (width > 0 && height > 0) {
        glViewport(0, 0, width, height);
    }
}

static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);

    // 若鼠标正位于 ImGui HUD 面板上，不穿透触发 3D 拾取或视角拖拽
    if (ImGui::GetIO().WantCaptureMouse) {
        if (action == GLFW_RELEASE) {
            gApp.leftMouseDown  = false;
            gApp.rightMouseDown = false;
            gApp.isDragging     = false;
        }
        return;
    }

    double mx = 0.0, my = 0.0;
    glfwGetCursorPos(window, &mx, &my);

    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            gApp.leftMouseDown = true;
            gApp.isDragging    = false;
            gApp.pressX        = mx;
            gApp.pressY        = my;
            gApp.lastMouseX    = mx;
            gApp.lastMouseY    = my;
        } else if (action == GLFW_RELEASE) {
            if (gApp.leftMouseDown && !gApp.isDragging) {
                // 短距离单击 -> 触发射线-球体求交拾取
                performPickingAt(window, mx, my);
            }
            gApp.leftMouseDown = false;
            gApp.isDragging    = false;
        }
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        if (action == GLFW_PRESS) {
            gApp.rightMouseDown = true;
            gApp.lastMouseX     = mx;
            gApp.lastMouseY     = my;
        } else if (action == GLFW_RELEASE) {
            gApp.rightMouseDown = false;
        }
    }
}

static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    ImGui_ImplGlfw_CursorPosCallback(window, xpos, ypos);
    if (ImGui::GetIO().WantCaptureMouse && !gApp.leftMouseDown && !gApp.rightMouseDown) {
        return;
    }

    if (gApp.leftMouseDown) {
        double totalDx = xpos - gApp.pressX;
        double totalDy = ypos - gApp.pressY;
        if (!gApp.isDragging && (totalDx * totalDx + totalDy * totalDy) >= 25.0) {
            gApp.isDragging = true; // 拖拽超过 5 像素后切换为视角旋转模式
        }
        if (gApp.isDragging) {
            float xOffset = static_cast<float>(xpos - gApp.lastMouseX);
            float yOffset = static_cast<float>(gApp.lastMouseY - ypos);
            gApp.camera.processMouseDrag(xOffset, yOffset);
        }
    } else if (gApp.rightMouseDown) {
        float xOffset = static_cast<float>(xpos - gApp.lastMouseX);
        float yOffset = static_cast<float>(gApp.lastMouseY - ypos);
        gApp.camera.processMouseDrag(xOffset, yOffset);
    }

    gApp.lastMouseX = xpos;
    gApp.lastMouseY = ypos;
}

static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);
    if (ImGui::GetIO().WantCaptureMouse) return;

    gApp.camera.processMouseScroll(static_cast<float>(yoffset));
}

static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    ImGui_ImplGlfw_KeyCallback(window, key, scancode, action, mods);
    if (action != GLFW_PRESS) return;
    if (ImGui::GetIO().WantCaptureKeyboard) return;

    if (key == GLFW_KEY_ESCAPE) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    } else if (key == GLFW_KEY_SPACE) {
        gApp.paused = !gApp.paused;
        std::cout << (gApp.paused ? "[动画] 已暂停" : "[动画] 继续运行") << std::endl;
    } else if (key == GLFW_KEY_G) {
        gApp.showGrid = !gApp.showGrid;
    } else if (key == GLFW_KEY_O) {
        gApp.showOrbits = !gApp.showOrbits;
    } else if (key == GLFW_KEY_B) {
        gApp.showStars = !gApp.showStars;
    } else if (key == GLFW_KEY_H) {
        gApp.showHUD = !gApp.showHUD;
    } else if (key == GLFW_KEY_R) {
        gApp.followTarget = false;
        gApp.camera.reset();
    } else if (key == GLFW_KEY_F) {
        if (gApp.selectedIndex >= 0 && gApp.selectedIndex < static_cast<int>(gApp.solarSystem.bodies.size())) {
            const auto& b = gApp.solarSystem.bodies[gApp.selectedIndex];
            gApp.camera.focusOn(b.worldPosition, b.radius);
            gApp.prevFollowPos = b.worldPosition;
        }
    } else if (key == GLFW_KEY_LEFT_BRACKET) {
        gApp.timeScale = std::max(0.1f, gApp.timeScale * 0.7f);
    } else if (key == GLFW_KEY_RIGHT_BRACKET) {
        gApp.timeScale = std::min(8.0f, gApp.timeScale * 1.4f);
    } else if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9) {
        int idx = key - GLFW_KEY_0; // 0: 太阳，1~9: 按轨道由内到外（水星~海王星）
        if (idx < static_cast<int>(gApp.solarSystem.bodies.size())) {
            applySelection(window, idx);
        }
    } else if (key >= GLFW_KEY_KP_0 && key <= GLFW_KEY_KP_9) {
        int idx = key - GLFW_KEY_KP_0; // 小键盘 0~9 同步支持
        if (idx < static_cast<int>(gApp.solarSystem.bodies.size())) {
            applySelection(window, idx);
        }
    }
}

// 持续按键轮询（平滑相机移动：WASD / 方向键 + Q/E 升降 + Shift 加速）
static void processContinuousInput(GLFWwindow* window, float deltaTime)
{
    if (ImGui::GetIO().WantCaptureKeyboard) return;

    bool boost = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                  glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        gApp.camera.processKeyboard(CameraMovement::Forward, deltaTime, boost);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        gApp.camera.processKeyboard(CameraMovement::Backward, deltaTime, boost);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        gApp.camera.processKeyboard(CameraMovement::Left, deltaTime, boost);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        gApp.camera.processKeyboard(CameraMovement::Right, deltaTime, boost);
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_PAGE_UP) == GLFW_PRESS)
        gApp.camera.processKeyboard(CameraMovement::Up, deltaTime, boost);
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_PAGE_DOWN) == GLFW_PRESS)
        gApp.camera.processKeyboard(CameraMovement::Down, deltaTime, boost);
}

// ============================================================================
// Dear ImGui 初始化（自动加载系统中文字体，无中文字体时降级英文显示）
// ============================================================================
static void initImGui(GLFWwindow* window)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // 不生成多余的 imgui.ini

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding    = 8.0f;
    style.FrameRounding     = 5.0f;
    style.WindowBorderSize  = 1.0f;
    style.Colors[ImGuiCol_WindowBg]     = ImVec4(0.05f, 0.07f, 0.12f, 0.80f);
    style.Colors[ImGuiCol_Border]       = ImVec4(0.18f, 0.55f, 0.72f, 0.55f);
    style.Colors[ImGuiCol_TitleBg]      = ImVec4(0.07f, 0.14f, 0.24f, 0.92f);
    style.Colors[ImGuiCol_TitleBgActive]= ImVec4(0.09f, 0.22f, 0.36f, 0.95f);

    // 尝试加载系统常见中文字体（Windows 微软雅黑/黑体、macOS 苹方/冬青黑体/宋体、Linux Noto CJK）
    const char* fontCandidates[] = {
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/msyh.ttf",
        "C:/Windows/Fonts/simhei.ttf",
        "/System/Library/Fonts/Hiragino Sans GB.ttc",
        "/System/Library/Fonts/PingFang.ttc",
        "/System/Library/Fonts/STHeiti Medium.ttc",
        "/System/Library/Fonts/Supplemental/Songti.ttc",
        "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc"
    };

    for (const char* path : fontCandidates) {
        std::ifstream f(path, std::ios::binary);
        if (f.good()) {
            ImFont* font = io.Fonts->AddFontFromFileTTF(
                path, 16.5f, nullptr, io.Fonts->GetGlyphRangesChineseFull());
            if (font != nullptr) {
                gApp.hasChineseFont = true;
                std::cout << "[HUD] 已加载中文字体: " << path << std::endl;
                break;
            }
        }
    }

    ImGui_ImplGlfw_InitForOpenGL(window, false); // 由我们统一转发回调，避免冲突
    ImGui_ImplOpenGL3_Init("#version 330 core");
}

static void renderHUD(GLFWwindow* window, float fps)
{
    if (!gApp.showHUD) return;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    const bool cn = gApp.hasChineseFont;

    // 左上角控制与天体信息面板（自动适应高度，无滚动条截断）
    ImGui::SetNextWindowPos(ImVec2(14.0f, 14.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(315.0f, 0.0f), ImVec2(400.0f, 680.0f));
    ImGui::Begin(cn ? "太阳系 3D 控制台 (H 隐藏)" : "Solar System 3D HUD (H to hide)",
                 nullptr, ImGuiWindowFlags_AlwaysAutoResize);

    ImGui::Text(cn ? "帧率: %.1f FPS" : "FPS: %.1f", fps);
    ImGui::Separator();

    // 选中天体信息卡片
    if (gApp.selectedIndex >= 0 && gApp.selectedIndex < static_cast<int>(gApp.solarSystem.bodies.size())) {
        const auto& b = gApp.solarSystem.bodies[gApp.selectedIndex];
        if (cn) {
            ImGui::TextColored(ImVec4(0.25f, 0.92f, 1.0f, 1.0f),
                               "当前选中: %s (%s)", b.nameCN.c_str(), b.nameEN.c_str());
            ImGui::TextDisabled("类型: %s", b.categoryCN.c_str());
            ImGui::TextWrapped("%s", b.descriptionCN.c_str());
        } else {
            ImGui::TextColored(ImVec4(0.25f, 0.92f, 1.0f, 1.0f),
                               "Selected: %s", b.nameEN.c_str());
        }
        ImGui::Text(cn ? "轨道半径: %.2f | 球体半径: %.2f" : "Orbit R: %.2f | Radius: %.2f",
                    b.orbitRadius, b.radius);
        ImGui::Text(cn ? "实时坐标: (%.1f, %.1f, %.1f)" : "Pos: (%.1f, %.1f, %.1f)",
                    b.worldPosition.x, b.worldPosition.y, b.worldPosition.z);

        if (ImGui::Button(cn ? "聚焦视角 (F)" : "Focus (F)")) {
            gApp.camera.focusOn(b.worldPosition, b.radius);
            gApp.prevFollowPos = b.worldPosition;
        }
        ImGui::SameLine();
        ImGui::Checkbox(cn ? "追踪该天体" : "Follow", &gApp.followTarget);
    } else {
        ImGui::TextColored(ImVec4(0.95f, 0.85f, 0.40f, 1.0f),
                           cn ? "左键点击任意星球查看名称与信息" : "Left-click any sphere to inspect");
    }

    ImGui::Separator();
    // 快速选择天体按钮组（每行 5 个，整齐排列 10 个天体：0 太阳，1~9 按轨道由内到外）
    ImGui::TextDisabled(cn ? "快捷定位天体 (或按键盘 0-9):" : "Quick Select (Keys 0-9):");
    for (int i = 0; i < static_cast<int>(gApp.solarSystem.bodies.size()); ++i) {
        if (i % 5 != 0) ImGui::SameLine();
        const auto& b = gApp.solarSystem.bodies[i];
        bool isSel = (i == gApp.selectedIndex);
        if (isSel) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.14f, 0.56f, 0.72f, 0.95f));
        }
        std::string label = std::to_string(i) + " " + (cn ? b.nameCN : b.nameEN);
        if (ImGui::Button(label.c_str(), ImVec2(68.0f, 0.0f))) {
            applySelection(window, i);
        }
        if (isSel) {
            ImGui::PopStyleColor();
        }
    }

    ImGui::Separator();
    // 动画与辅助显示控制
    if (ImGui::Button(gApp.paused ? (cn ? "继续动画 (Space)" : "Resume (Space)")
                                  : (cn ? "暂停动画 (Space)" : "Pause (Space)"))) {
        gApp.paused = !gApp.paused;
    }
    ImGui::SameLine();
    if (ImGui::Button(cn ? "重置视角 (R)" : "Reset Cam (R)")) {
        gApp.followTarget = false;
        gApp.camera.reset();
    }
    ImGui::SliderFloat(cn ? "公转倍速" : "Speed", &gApp.timeScale, 0.1f, 5.0f, "%.1fx");
    ImGui::Checkbox(cn ? "底部绿色参考网格 (G)" : "Green Grid (G)", &gApp.showGrid);
    ImGui::Checkbox(cn ? "公转轨道线 (O)" : "Orbit Lines (O)", &gApp.showOrbits);
    ImGui::Checkbox(cn ? "深空星空背景 (B)" : "Starfield (B)", &gApp.showStars);

    ImGui::Separator();
    ImGui::TextDisabled(cn ? "操作: WASD/方向键移动 | Q/E升降\n拖拽旋转 | 滚轮缩放 | 左键点击选星球"
                           : "Controls: WASD/Arrows Move | Q/E Up/Down\nDrag Orbit | Wheel Zoom | Left-Click Pick");

    ImGui::End();

    // 底部居中大号天体名称提示条（选中时弹出，答辩演示清晰直观）
    if (gApp.selectedIndex >= 0 && gApp.selectedIndex < static_cast<int>(gApp.solarSystem.bodies.size())) {
        const auto& b = gApp.solarSystem.bodies[gApp.selectedIndex];
        ImGuiIO& io = ImGui::GetIO();
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y - 46.0f),
                                ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGuiWindowFlags bannerFlags = ImGuiWindowFlags_NoDecoration
                                     | ImGuiWindowFlags_AlwaysAutoResize
                                     | ImGuiWindowFlags_NoSavedSettings
                                     | ImGuiWindowFlags_NoFocusOnAppearing
                                     | ImGuiWindowFlags_NoNav
                                     | ImGuiWindowFlags_NoMove;
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.04f, 0.12f, 0.20f, 0.86f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.22f, 0.90f, 1.00f, 0.90f));
        if (ImGui::Begin("##SelectedBanner", nullptr, bannerFlags)) {
            if (cn) {
                ImGui::TextColored(ImVec4(0.30f, 0.95f, 1.0f, 1.0f),
                                   "已选中天体:  %s  (%s)  —  %s",
                                   b.nameCN.c_str(), b.nameEN.c_str(), b.categoryCN.c_str());
            } else {
                ImGui::TextColored(ImVec4(0.30f, 0.95f, 1.0f, 1.0f),
                                   "Selected Celestial Body:  %s", b.nameEN.c_str());
            }
        }
        ImGui::End();
        ImGui::PopStyleColor(2);
    }

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

// 可选：将当前帧缓冲导出为 PPM 图像（用于自动视觉验收）
static bool saveFramebufferPPM(const std::string& path, int width, int height)
{
    std::vector<unsigned char> pixels(static_cast<size_t>(width * height * 3));
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    std::ofstream out(path, std::ios::binary);
    if (!out.is_open()) return false;
    out << "P6\n" << width << " " << height << "\n255\n";
    // OpenGL glReadPixels 自底向上，写出时垂直翻转
    for (int y = height - 1; y >= 0; --y) {
        out.write(reinterpret_cast<const char*>(&pixels[static_cast<size_t>(y * width * 3)]),
                  static_cast<std::streamsize>(width * 3));
    }
    return true;
}

// ============================================================================
// 主函数入口
// ============================================================================
int main(int argc, char** argv)
{
#ifdef _WIN32
    // 设置 Windows 控制台为 UTF-8，确保中文天体名称与日志正常显示
    SetConsoleOutputCP(CP_UTF8);
#endif

    // 可选命令行测试参数（不影响正常双击/命令行运行）
    std::string screenshotPath;
    int autoSelectIndex = -1;
    bool testClickEarth = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            screenshotPath = argv[++i];
        } else if (std::strcmp(argv[i], "--select") == 0 && i + 1 < argc) {
            autoSelectIndex = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--test-pick-earth") == 0) {
            testClickEarth = true;
        }
    }

    // 1. 初始化 GLFW 与 OpenGL 3.3 Core Profile 上下文
    if (!glfwInit()) {
        std::cerr << "[GLFW Error] GLFW 初始化失败！" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); // 4x MSAA 抗锯齿
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    constexpr int INIT_WIDTH  = 1280;
    constexpr int INIT_HEIGHT = 760;
    GLFWwindow* window = glfwCreateWindow(
        INIT_WIDTH, INIT_HEIGHT,
        "Solar System 3D - 太阳系 3D 模型 | 左键点击星球查看名称",
        nullptr, nullptr);
    if (!window) {
        std::cerr << "[GLFW Error] 创建 OpenGL 3.3 Core 窗口失败！" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // 开启垂直同步 (VSync)

    // 2. 初始化 GLAD，加载现代 OpenGL 函数指针
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "[GLAD Error] 初始化 OpenGL 函数指针失败！" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    std::cout << "========================================================" << std::endl;
    std::cout << "  太阳系 3D 模型 (OpenGL 3.3 Core + GLFW + GLAD + GLM)  " << std::endl;
    std::cout << "  GPU 渲染器: " << glGetString(GL_RENDERER) << std::endl;
    std::cout << "  OpenGL版本: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "========================================================" << std::endl;

    // 3. 初始化 ImGui HUD 与注册 GLFW 回调
    initImGui(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetCharCallback(window, ImGui_ImplGlfw_CharCallback);
    glfwSetWindowFocusCallback(window, ImGui_ImplGlfw_WindowFocusCallback);
    glfwSetCursorEnterCallback(window, ImGui_ImplGlfw_CursorEnterCallback);

    // 4. 开启深度测试、背面剔除、多重采样抗锯齿与混合
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    int fbW = 0, fbH = 0;
    glfwGetFramebufferSize(window, &fbW, &fbH);
    glViewport(0, 0, fbW, fbH);

    // 5. 编译全部自定义 GLSL 着色器
    Shader planetShader("shaders/planet.vert", "shaders/planet.frag");
    Shader sunShader("shaders/sun.vert", "shaders/sun.frag");
    Shader ringShader("shaders/ring.vert", "shaders/ring.frag");
    Shader lineShader("shaders/line.vert", "shaders/line.frag");
    Shader starShader("shaders/star.vert", "shaders/star.frag");

    if (planetShader.id == 0 || sunShader.id == 0 || ringShader.id == 0 ||
        lineShader.id == 0 || starShader.id == 0) {
        std::cerr << "[Fatal Error] 着色器加载或编译失败，请检查 shaders/ 目录！" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    // 6. 构建参数方程球体网格、土星光环网格与场景辅助元素
    SphereMesh         sphereMesh(48, 64);          // 参数方程生成：48 纬段 × 64 经段
    RingMesh           saturnRingMesh(1.36f, 2.38f, 128);
    ReferenceGrid      greenGrid;
    CircleLineRenderer circleRenderer;
    Starfield          starfield;

    greenGrid.init(44.0f, 2.0f, -4.6f);
    circleRenderer.init(128);
    starfield.init(1800);

    // 7. 初始化太阳系天体与加载所有本地 JPG/PNG 贴图
    gApp.solarSystem.init();

    if (autoSelectIndex >= 0) {
        applySelection(window, autoSelectIndex);
    }

    double lastTime = glfwGetTime();
    float  smoothedFPS = 60.0f;
    int    frameCount = 0;

    // 8. 主渲染循环
    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float deltaTime = static_cast<float>(now - lastTime);
        lastTime = now;
        deltaTime = std::min(deltaTime, 0.1f); // 防止窗口拖动卡顿导致步长跳变
        if (deltaTime > 0.0001f) {
            smoothedFPS = smoothedFPS * 0.92f + (1.0f / deltaTime) * 0.08f;
        }

        glfwPollEvents();
        processContinuousInput(window, deltaTime);

        // 更新天体自转与公转运动
        float simDt = gApp.paused ? 0.0f : (deltaTime * gApp.timeScale);
        gApp.solarSystem.update(simDt);

        // 若启用了天体追踪模式，随天体位移同步平移相机
        if (gApp.followTarget && gApp.selectedIndex >= 0 &&
            gApp.selectedIndex < static_cast<int>(gApp.solarSystem.bodies.size())) {
            const glm::vec3 curPos = gApp.solarSystem.bodies[gApp.selectedIndex].worldPosition;
            gApp.camera.position += (curPos - gApp.prevFollowPos);
            gApp.prevFollowPos = curPos;
        }

        glfwGetFramebufferSize(window, &fbW, &fbH);
        if (fbW <= 0 || fbH <= 0) {
            continue;
        }
        float aspect = static_cast<float>(fbW) / static_cast<float>(fbH);

        glm::mat4 view       = gApp.camera.getViewMatrix();
        glm::mat4 projection = gApp.camera.getProjectionMatrix(aspect);
        gApp.lastView        = view;
        gApp.lastProjection  = projection;

        // 自动化测试：将地球 3D 坐标投影到屏幕像素并调用真实 Ray-Sphere 拾取函数验证命中
        if (testClickEarth && frameCount == 2) {
            const glm::vec3 earthPos = gApp.solarSystem.bodies[3].worldPosition;
            glm::vec4 clip = projection * view * glm::vec4(earthPos, 1.0f);
            glm::vec3 ndc  = glm::vec3(clip) / clip.w;
            int winW = 0, winH = 0;
            glfwGetWindowSize(window, &winW, &winH);
            double px = (ndc.x * 0.5 + 0.5) * winW;
            double py = (0.5 - ndc.y * 0.5) * winH;
            std::cout << "[AutoTest] 模拟鼠标左键点击地球屏幕坐标: (" << px << ", " << py << ")" << std::endl;
            performPickingAt(window, px, py);
            testClickEarth = false;
        }

        // 清空画布：深邃黑色宇宙背景
        glClearColor(0.012f, 0.015f, 0.028f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 8.1 绘制深空背景星点
        if (gApp.showStars) {
            starfield.draw(starShader, view, projection);
        }

        // 8.2 绘制底部绿色参考网格平面
        if (gApp.showGrid) {
            greenGrid.draw(lineShader, view, projection);
        }

        // 8.3 绘制行星与月球公转轨道线
        if (gApp.showOrbits) {
            for (int i = 0; i < static_cast<int>(gApp.solarSystem.bodies.size()); ++i) {
                const auto& body = gApp.solarSystem.bodies[i];
                if (body.orbitRadius <= 0.0f) continue;

                glm::vec3 parentPos = (body.parentIndex >= 0)
                                    ? gApp.solarSystem.bodies[body.parentIndex].worldPosition
                                    : glm::vec3(0.0f);
                bool isSel = (i == gApp.selectedIndex);
                glm::vec3 orbitCol = isSel ? glm::vec3(0.25f, 0.90f, 1.00f)
                                           : (body.parentIndex == 3 ? glm::vec3(0.55f, 0.68f, 0.85f)
                                                                    : glm::vec3(0.28f, 0.40f, 0.54f));
                float orbitAlpha = isSel ? 0.88f : 0.42f;
                circleRenderer.drawOrbit(lineShader, parentPos, body.orbitRadius,
                                         body.orbitInclinationDeg, orbitCol, orbitAlpha,
                                         view, projection);
            }
        }

        // 8.4 绘制太阳（自发光光源体）与各大行星/月球（Blinn-Phong 点光源光照）
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);

        const glm::vec3 sunPos = gApp.solarSystem.bodies[0].worldPosition;
        const float timeSec = static_cast<float>(now);

        for (int i = 0; i < static_cast<int>(gApp.solarSystem.bodies.size()); ++i) {
            const auto& body = gApp.solarSystem.bodies[i];
            glm::mat3 normalMat = glm::transpose(glm::inverse(glm::mat3(body.modelMatrix)));

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, body.textureID);

            if (body.isLightSource) {
                // 太阳：专用自发光着色器，不受自身光源衰减与背光阴影影响
                sunShader.use();
                sunShader.setMat4("uModel", body.modelMatrix);
                sunShader.setMat4("uView", view);
                sunShader.setMat4("uProjection", projection);
                sunShader.setMat3("uNormalMatrix", normalMat);
                sunShader.setInt("uSunMap", 0);
                sunShader.setVec3("uViewPos", gApp.camera.position);
                sunShader.setFloat("uTime", timeSec);
                sunShader.setInt("uIsSelected", (i == gApp.selectedIndex) ? 1 : 0);
                sphereMesh.draw();
            } else {
                // 行星与月球：自定义 Blinn-Phong 点光源模型（太阳中心发散光照 + 柔和距离衰减）
                planetShader.use();
                planetShader.setMat4("uModel", body.modelMatrix);
                planetShader.setMat4("uView", view);
                planetShader.setMat4("uProjection", projection);
                planetShader.setMat3("uNormalMatrix", normalMat);
                planetShader.setInt("uDiffuseMap", 0);

                planetShader.setVec3("uLightPos", sunPos);
                planetShader.setVec3("uLightColor", glm::vec3(1.0f, 0.97f, 0.92f));
                planetShader.setVec3("uViewPos", gApp.camera.position);

                planetShader.setFloat("uAmbientStrength", 0.08f); // 低环境光突出昼夜半球明暗对比
                planetShader.setFloat("uSpecularStrength", body.specularStrength);
                planetShader.setFloat("uShininess", body.shininess);

                // 针对完整太阳系调优的距离衰减系数
                planetShader.setFloat("uAttenConstant", 0.85f);
                planetShader.setFloat("uAttenLinear", 0.010f);
                planetShader.setFloat("uAttenQuadratic", 0.00022f);

                planetShader.setInt("uIsSelected", (i == gApp.selectedIndex) ? 1 : 0);
                planetShader.setFloat("uTime", timeSec);
                sphereMesh.draw();
            }
        }

        // 8.5 绘制土星半透明光环（双面渲染 + 行星投影阴影）
        glDisable(GL_CULL_FACE);
        for (const auto& body : gApp.solarSystem.bodies) {
            if (!body.hasRing) continue;
            glm::mat3 ringNormalMat = glm::transpose(glm::inverse(glm::mat3(body.ringModel)));
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, gApp.solarSystem.saturnRingTex);

            ringShader.use();
            ringShader.setMat4("uModel", body.ringModel);
            ringShader.setMat4("uView", view);
            ringShader.setMat4("uProjection", projection);
            ringShader.setMat3("uNormalMatrix", ringNormalMat);
            ringShader.setInt("uRingMap", 0);
            ringShader.setVec3("uLightPos", sunPos);
            ringShader.setVec3("uLightColor", glm::vec3(1.0f, 0.97f, 0.92f));
            ringShader.setVec3("uPlanetPos", body.worldPosition);
            ringShader.setFloat("uPlanetRadius", body.radius);

            glDepthMask(GL_FALSE);
            saturnRingMesh.draw();
            glDepthMask(GL_TRUE);
        }

        // 8.6 若有选中天体，绘制面向相机的 3D 青蓝色高亮指示圈
        if (gApp.selectedIndex >= 0 && gApp.selectedIndex < static_cast<int>(gApp.solarSystem.bodies.size())) {
            const auto& b = gApp.solarSystem.bodies[gApp.selectedIndex];
            circleRenderer.drawSelectionReticle(lineShader, b.worldPosition, b.radius,
                                                gApp.camera.position, gApp.camera.up,
                                                timeSec, view, projection);
        }

        // 8.7 绘制 Dear ImGui 交互 HUD
        renderHUD(window, smoothedFPS);

        glfwSwapBuffers(window);
        ++frameCount;

        // 自动截图验证（命令行指定 --screenshot 时渲染 8 帧后保存并退出）
        if (!screenshotPath.empty() && frameCount >= 8) {
            if (saveFramebufferPPM(screenshotPath, fbW, fbH)) {
                std::cout << "[Screenshot] 已导出渲染画面: " << screenshotPath << std::endl;
            }
            break;
        }
    }

    // 9. 清理释放资源
    gApp.solarSystem.destroyTextures();
    sphereMesh.destroy();
    saturnRingMesh.destroy();
    greenGrid.destroy();
    circleRenderer.destroy();
    starfield.destroy();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
