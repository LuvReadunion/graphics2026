#pragma once

class OrbitCamera;

// 鼠标交互状态机：
//   * 按住左键拖动  -> 环绕相机旋转
//   * 滚轮          -> 推拉相机
//   * 左键单击      -> 产生一次“点击”，由 main.cpp 取走并做拾取
// 拖拽与点击通过 4 像素阈值区分，避免旋转视角时误触选择。
class MouseController {
public:
    explicit MouseController(OrbitCamera& camera) : mCamera(camera) {}

    // 参数与 GLFW 的回调保持一致（button/action 原样传入）。
    void onMouseButton(int button, int action);
    void onCursorPos(double x, double y);
    void onScroll(double yOffset);

    // 若有待处理的点击，返回 true 并写出点击位置（窗口坐标，左上角原点）。
    bool consumeClick(double& outX, double& outY);

private:
    OrbitCamera& mCamera;

    bool mLeftPressed = false;
    bool mDragging = false;
    double mPressX = 0.0;
    double mPressY = 0.0;
    double mLastX = 0.0;
    double mLastY = 0.0;

    bool mHasClick = false;
    double mClickX = 0.0;
    double mClickY = 0.0;
};
