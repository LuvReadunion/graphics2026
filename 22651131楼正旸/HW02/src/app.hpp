#pragma once
#include "graphics.hpp"

struct App {
    ViewState view;
    Settings render;
    double days = 10.6;
    float speed = 1;
    bool paused = false, showUI = true, help = false;
    int selection = None;
    bool pressing = false, dragging = false;
    double startX = 0, startY = 0;
    float startYaw = 0, startPitch = 0;

    void eclipse() {
        *this = App{};
        days = 0;
        paused = true;
        selection = Earth;
        view = {-0.83f, 0.22f, 1.05f, Earth};
        render.orbits = false;
    }
    void focus(int id) {
        view.focus = id;
        view.zoom = 1;
        selection = id;
    }
};

struct Hud {
    Program program{"screen.vert", "hud.frag"};
    GLuint texture = 0;
    std::string last;
    Hud() { glGenTextures(1, &texture); }
    ~Hud() { glDeleteTextures(1, &texture); }
    void draw(const App&, const Scene&, const Camera&, int w, int h);
    static int modeAt(double x, double y, int height);
};
