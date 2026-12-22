#ifndef LAB_WINDOW_H
#define LAB_WINDOW_H

#include <windows.h>
#include <GL/gl.h>

typedef struct {
    void (*myInit)(void);
    void (*myDisplay)(int width, int height);
    void (*drag)(int dx, int dy);
    void (*scroll)(int delta);
    void (*key)(WPARAM key);
} Scene;

int runWindow(const wchar_t *title, int width, int height, const Scene *scene);

#endif
