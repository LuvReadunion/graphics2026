#pragma once
#include <simd/simd.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

using Vec3 = simd_float3;
using Vec4 = simd_float4;
using Mat4 = simd_float4x4;
constexpr float pi = 3.14159265359f;
constexpr float turn = 2 * pi;
constexpr float rad = pi / 180;

enum Object { Sun, Earth, Moon, None };
struct Body {
    Vec3 center;
    float radius;
    Mat4 rotation;
};
using Scene = std::array<Body, 3>;

inline Mat4 rotation(float angle, Vec3 axis) {
    return simd_matrix4x4(simd_quaternion(angle, axis));
}
inline Mat4 modelMatrix(const Body& body) {
    // 右侧的局部顶点先缩放、再旋转，最后才平移到球心。
    Mat4 model = body.rotation;
    for (int j = 0; j < 3; ++j) model.columns[j] *= body.radius;
    model.columns[3] = simd_make_float4(body.center, 1);
    return model;
}

struct Orbit {
    float a, e, period, tilt, phase;  // 半长轴、偏心率、周期、轨道倾角、初始平近点角

    // 偏近点角 E 决定椭圆上的位置。焦点在原点，轨道平面绕 X 轴倾斜。
    Vec3 point(float E) const {
        float x = a * (std::cos(E) - e);
        float z = -a * std::sqrt(1 - e*e) * std::sin(E);
        return {x, -z * std::sin(tilt), z * std::cos(tilt)};
    }

    Vec3 position(double days) const {
        // 时间先给出平近点角 M，再用牛顿法解 E - e sin(E) = M。
        float M = phase + turn * std::remainder(days / period, 1.0);
        float E = M;
        for (int i = 0; i < 5; ++i)
            E -= (E - e * std::sin(E) - M) / (1 - e * std::cos(E));
        return point(E);
    }
};

// 大小、距离和自转速度为课堂观察做了调整，单位为场景单位和模拟日。
constexpr Orbit year  {8.4f, 0.0167f, 365.25f, 0, 0};
constexpr Orbit month {2.75f, 0.055f, 27.32f, 5.15f * rad, pi};
inline Scene sceneAt(double days) {
    const Vec3 Y = {0, 1, 0};
    Vec3 earth = year.position(days);
    Vec3 relative = month.position(days);
    // 让月球同一侧始终面向地球，地球的自转不会带着月球转。
    float angle = std::atan2(-relative.z / std::cos(month.tilt), relative.x);
    return {{
        {{0, 0, 0}, 2.12f, rotation(turn * days / 25, Y)},
        {earth, 1.25f, simd_mul(rotation(-23.44f * rad, Vec3{0,0,1}), rotation(turn * days / 5 - 1.45f, Y))},
        {earth + relative, 0.57f, simd_mul(rotation(month.tilt, Vec3{1,0,0}), rotation(angle - pi/2, Y))}
    }};
}

struct ViewState {
    float yaw = -0.39f, pitch = 0.45f, zoom = 1;
    int focus = None;
};

// 正交投影。right 和 top 分别是可见区域的一半宽度和高度。
struct Camera {
    Vec3 target, rightDir, upDir, towardEye;
    float right, top;

    Camera(const Scene& s, ViewState v, float aspect) {
        target = v.focus == None ? s[Earth].center * 0.52f : s[v.focus].center;
        float extent = v.focus == None ? 5.15f : 1.75f * s[v.focus].radius;
        top = extent / v.zoom * std::max(1.f, (v.focus == None ? 1.56f : 1.f) / aspect);
        right = top * aspect;
        float c = std::cos(v.pitch);
        towardEye = {std::sin(v.yaw)*c, std::sin(v.pitch), std::cos(v.yaw)*c};
        rightDir = simd_normalize(simd_cross(Vec3{0,1,0}, towardEye));
        upDir = simd_cross(towardEye, rightDir);
    }

    Mat4 viewProjection() const {
        // 点减去相机目标后投影到三个正交基向量。深度较小的片段更靠近眼睛。
        auto row = [&](Vec3 axis) { return simd_make_float4(axis, -simd_dot(axis, target)); };
        return simd_transpose(simd_matrix(row(rightDir / right), row(upDir / top),
                                          row(-towardEye / 40.f), Vec4{0,0,0,1}));
    }
};

// 正交相机的射线互相平行。鼠标用窗口坐标，不能直接除以 Retina 的像素尺寸。
inline int pick(const Scene& s, const Camera& cam, float x, float y, int width, int height) {
    float nx = 2*x/width - 1, ny = 1 - 2*y/height;
    Vec3 origin = cam.target + cam.rightDir * (nx * cam.right)
                + cam.upDir * (ny * cam.top) + cam.towardEye * 40.f;
    Vec3 dir = -cam.towardEye;
    int result = None;
    float nearest = std::numeric_limits<float>::infinity();
    for (int i = 0; i < 3; ++i) {
        Vec3 oc = origin - s[i].center;
        // |oc + t*dir|² = r²，单位方向下化为 t² + 2bt + c = 0。
        float b = simd_dot(oc, dir);
        float c = simd_dot(oc, oc) - s[i].radius * s[i].radius;
        float delta = b*b - c;
        if (delta < 0) continue;
        float t = -b - std::sqrt(delta);
        if (t >= 0 && t < nearest) { result = i; nearest = t; }
    }
    return result;
}
