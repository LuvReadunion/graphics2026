#ifndef SOLAR_H
#define SOLAR_H

#include <windows.h>
#include <GL/gl.h>

enum Body { SUN, EARTH, MOON, BODY_COUNT };
enum Map { SUN_MAP, EARTH_MAP, MOON_MAP, NIGHT_MAP, CLOUD_MAP, MAP_COUNT };

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    float yaw, pitch, zoom;
    double time;
    int selected;
    BOOL playing, lighting, textured, orbits;
} View;

BOOL loadResources(void);
void freeResources(void);
void beginBodies(Vec3 sun, const View *view);
void bindBody(enum Body body);
void endBodies(void);

BOOL initHud(void);
void freeHud(void);
void drawHud(int width, int height, const View *view, float x, float y, float radius);

BOOL myInit(void);
void myDisplay(int width, int height);
void myClose(void);
void advance(double seconds);
BOOL isPlaying(void);
void drag(int dx, int dy);
void scroll(int delta);
void key(WPARAM pressed);
void pick(int x, int y, int width, int height);

#endif
