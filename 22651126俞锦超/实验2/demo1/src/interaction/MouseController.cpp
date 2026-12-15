#include "interaction/MouseController.h"

#include "interaction/Camera.h"

#include <GLFW/glfw3.h>

#include <cmath>

namespace {
constexpr double kDragThresholdPixels = 4.0;
}

void MouseController::onMouseButton(int button, int action) {
    if (button != GLFW_MOUSE_BUTTON_LEFT) {
        return;
    }

    if (action == GLFW_PRESS) {
        mLeftPressed = true;
        mDragging = false;
        mPressX = mLastX;
        mPressY = mLastY;
        mHasClick = false;
    } else if (action == GLFW_RELEASE && mLeftPressed) {
        mLeftPressed = false;
        if (!mDragging) {
            // 没超过阈值，视为单击，位置取松开时的光标位置。
            mHasClick = true;
            mClickX = mLastX;
            mClickY = mLastY;
        }
        mDragging = false;
    }
}

void MouseController::onCursorPos(double x, double y) {
    if (mLeftPressed) {
        const double moveX = x - mLastX;
        const double moveY = y - mLastY;

        if (!mDragging) {
            const double totalX = x - mPressX;
            const double totalY = y - mPressY;
            if (std::abs(totalX) > kDragThresholdPixels ||
                std::abs(totalY) > kDragThresholdPixels) {
                mDragging = true;
            }
        }

        if (mDragging) {
            mCamera.orbit(moveX, moveY);
        }
    }

    mLastX = x;
    mLastY = y;
}

void MouseController::onScroll(double yOffset) {
    mCamera.zoom(yOffset);
}

bool MouseController::consumeClick(double& outX, double& outY) {
    if (!mHasClick) {
        return false;
    }
    outX = mClickX;
    outY = mClickY;
    mHasClick = false;
    return true;
}
