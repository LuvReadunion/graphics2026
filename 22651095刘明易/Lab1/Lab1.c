// Windows x64, MinGW-w64
// gcc -std=c11 -O2 Lab1.c -o Lab1.exe -mwindows -lopengl32 -lglu32 -lgdi32 -luser32
#define TITLE "Square / Quadrotor"
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <GL/gl.h>
#include <GL/glu.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <windowsx.h>

static int width = 1280, height = 720, paused, drag, moved, mx, my;
static double yaw, pitch = .22, zoom = 1, t;
static const double pi = 3.141592653589793;
static GLuint font;
static void setup(void), draw(void), key(int k), click(int x, int y);

static void overlay(void) {
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_LIGHTING);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluOrtho2D(0, width, height, 0);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
}
static void text(int x, int y, const char *str) {
  glColor3f(.77f, .97f, 1);
  glRasterPos2i(x, y);
  glListBase(font);
  glCallLists((GLsizei)strlen(str), GL_UNSIGNED_BYTE, str);
}
static void camera(double x, double z, double d) {
  glEnable(GL_DEPTH_TEST);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluPerspective(41, (double)width / height, .04, 200);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  d *= zoom;
  gluLookAt(x + d * sin(yaw) * cos(pitch), d * sin(pitch),
            z + d * cos(yaw) * cos(pitch), x, 0, z, 0, 1, 0);
}
static LRESULT CALLBACK events(HWND w, UINT msg, WPARAM k, LPARAM l) {
  int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
  switch (msg) {
  case WM_CLOSE:
    PostQuitMessage(0);
    return 0;
  case WM_SIZE:
    width = LOWORD(l);
    height = HIWORD(l);
    return 0;
  case WM_KEYDOWN:
    if (l & (1L << 30))
      return 0;
    if (k == VK_ESCAPE)
      PostQuitMessage(0);
    if (k == VK_SPACE)
      paused = !paused;
    if (k == 'R') {
      t = 0;
      zoom = 1;
      pitch = .22;
      paused = 0;
    }
    key((int)k);
    return 0;
  case WM_LBUTTONDOWN:
    mx = x;
    my = y;
    drag = 1;
    moved = 0;
    SetCapture(w);
    return 0;
  case WM_MOUSEMOVE:
    if (drag && (x != mx || y != my)) {
      moved = 1;
      yaw -= (x - mx) * .006;
      pitch = fmax(-1.49, fmin(1.49, pitch + (y - my) * .006));
      mx = x;
      my = y;
    }
    return 0;
  case WM_LBUTTONUP:
    if (drag && !moved)
      click(x, y);
    drag = 0;
    ReleaseCapture();
    return 0;
  case WM_CAPTURECHANGED:
    drag = 0;
    return 0;
  case WM_MOUSEWHEEL:
    zoom =
        fmax(.24, fmin(4, zoom * pow(.89, GET_WHEEL_DELTA_WPARAM(k) / 120.)));
    return 0;
  }
  return DefWindowProcA(w, msg, k, l);
}

static int rotor, locked;
static GLUquadric *quad;
static void setup(void) {
  yaw = .52;
  quad = gluNewQuadric();
  glEnable(GL_COLOR_MATERIAL);
  glEnable(GL_NORMALIZE);
  glEnable(GL_LIGHT0);
  glEnable(GL_LIGHT1);
}
static void key(int k) {
  if (k == VK_TAB) {
    rotor = !rotor;
    paused = 0;
  }
  if (k == 'F')
    locked = !locked;
  if (k == 'R') {
    yaw = .52;
    locked = 0;
  }
}
static void click(int x, int y) {
  (void)x;
  (void)y;
  if (rotor)
    paused = !paused;
}
static void color(unsigned c) { glColor3ub(c >> 16, c >> 8, c); }
static void box(double x, double y, double z, double w, double h, double d,
                unsigned c) {
  glPushMatrix();
  glTranslated(x, y, z);
  glScaled(w, h, d);
  color(c);
  glBegin(GL_QUADS);
  for (int k = 0; k < 3; k++)
    for (int s = -1; s <= 1; s += 2) {
      double v[3] = {0};
      v[k] = s;
      glNormal3dv(v);
      v[k] *= .5;
      for (int j = 0; j < 4; j++) {
        v[(k + 1) % 3] = (j == 1 || j == 2) ? .5 : -.5;
        v[(k + 2) % 3] = j >= 2 ? .5 : -.5;
        glVertex3dv(v);
      }
    }
  glEnd();
  glPopMatrix();
}
// 将 GLU 圆柱的局部 Z 轴旋转到两个端点的连线方向。
static void tube(double x, double y, double z, double u, double v, double w,
                 double r, unsigned c) {
  u -= x;
  v -= y;
  w -= z;
  double len = sqrt(u * u + v * v + w * w);
  glPushMatrix();
  glTranslated(x, y, z);
  if (u || v)
    glRotated(acos(w / len) * 180 / pi, -v, u, 0);
  else if (w < 0)
    glRotated(180, 1, 0, 0);
  color(c);
  gluCylinder(quad, r, r, len, 24, 1);
  gluQuadricOrientation(quad, GLU_INSIDE);
  gluDisk(quad, 0, r, 24, 1);
  gluQuadricOrientation(quad, GLU_OUTSIDE);
  glTranslated(0, 0, len);
  gluDisk(quad, 0, r, 24, 1);
  glPopMatrix();
}
static void draw(void) {
  overlay();
  if (!rotor) {
    glColor3f(1, 1, 1);
    int r = (width < height ? width : height) * 2 / 9;
    if (paused)
      text(width / 2 - 60, height / 2 + 7, "Hello World");
    else
      glRecti(width / 2 - r, height / 2 - r, width / 2 + r, height / 2 + r);
    text(20, 32, "TAB: quadrotor   SPACE: Hello World");
    return;
  }
  glColor3f(.035, .1, .16);
  glRecti(0, 0, width, height);
  camera(0, 0, 8);
  color(0x38768b);
  glBegin(GL_LINES);
  for (int i = -12; i <= 12; i++) {
    glVertex3d(i * .5, -1, -6);
    glVertex3d(i * .5, -1, 6);
    glVertex3d(-6, -1, i * .5);
    glVertex3d(6, -1, i * .5);
  }
  glEnd();
  glEnable(GL_LIGHTING);
  glLightfv(GL_LIGHT0, GL_POSITION, (GLfloat[]){-5, 8, 4, 0});
  glLightfv(GL_LIGHT1, GL_POSITION, (GLfloat[]){3, 3, -4, 0});
  glLightfv(GL_LIGHT1, GL_DIFFUSE, (GLfloat[]){.4, .56, .72, 1});
  glTranslated(0, .12 * sin(2 * t), 0);
  glRotated(4 * sin(t), 0, 0, 1);
  unsigned body = 0xe8eff5, black = 0x233142, orange = 0xff5821;
  box(0, 0, 0, 1.15, .45, 1.53, body);
  box(0, .24, 0, .93, .14, 1.34, black);
  box(0, .33, .27, .17, .06, .67, orange);
  glPushMatrix();
  glTranslated(0, -.12, .75);
  color(black);
  gluSphere(quad, .34, 24, 16);
  glPopMatrix();
  tube(0, -.12, 1, 0, -.12, 1.12, .16, 0x2786aa);
  for (int s = -1; s <= 1; s += 2) {
    tube(.46 * s, -.15, 0, .71 * s, -.65, 0, .065, black);
    tube(.71 * s, -.65, -.56, .71 * s, -.65, .56, .065, body);
    for (int j = -1; j <= 1; j += 2) {
      double x = 1.56 * s, z = 1.33 * j;
      tube(0, 0, 0, x, 0, z, .13, black);
      tube(x, -.18, z, x, .23, z, .2, j > 0 ? orange : body);
      // 以电机为中心，令相邻桨叶反向旋转。
      glPushMatrix();
      glTranslated(x, .27, z);
      glRotated(30 + j * s * (locked ? 0 : t * 730), 0, 1, 0);
      box(0, 0, 0, 2.27, .045, .154, black);
      for (int a = -1; a <= 1; a += 2)
        box(a * 1.06, 0, 0, .16, .05, .16, orange);
      color(body);
      gluSphere(quad, .113, 16, 12);
      glPopMatrix();
    }
  }
  overlay();
  text(20, 32,
       "TAB: square    SPACE: pause    F: lock rotors    Drag / Wheel: orbit / "
       "zoom    R: reset");
}

int main(void) {
  WNDCLASSA wc = {0};
  wc.style = CS_OWNDC;
  wc.lpfnWndProc = events;
  wc.hInstance = GetModuleHandleA(NULL);
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);
  wc.lpszClassName = "OpenGLLab";
  if (!RegisterClassA(&wc))
    return 1;
  HWND w =
      CreateWindowA(wc.lpszClassName, TITLE, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
                    CW_USEDEFAULT, 1280, 760, NULL, NULL, wc.hInstance, NULL);
  if (!w)
    return 1;
  HDC dc = GetDC(w);
  PIXELFORMATDESCRIPTOR pf = {0};
  pf.nSize = sizeof(pf);
  pf.nVersion = 1;
  pf.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
  pf.iPixelType = PFD_TYPE_RGBA;
  pf.cColorBits = 32;
  pf.cDepthBits = 24;
  int index = ChoosePixelFormat(dc, &pf);
  if (!index || !SetPixelFormat(dc, index, &pf))
    return 2;
  HGLRC context = wglCreateContext(dc);
  if (!context || !wglMakeCurrent(dc, context))
    return 3;
  HFONT face = CreateFontA(-21, 0, 0, 0, FW_NORMAL, 0, 0, 0, ANSI_CHARSET, 0, 0,
                           0, 0, "Consolas");
  HGDIOBJ prev = SelectObject(dc, face);
  font = glGenLists(128);
  if (!wglUseFontBitmapsA(dc, 0, 128, font))
    return 4;
  SelectObject(dc, prev);
  DeleteObject(face);
  setup();
  ShowWindow(w, SW_SHOW);
  LARGE_INTEGER freq, now, old;
  QueryPerformanceFrequency(&freq);
  QueryPerformanceCounter(&old);
  MSG m = {0};
  while (m.message != WM_QUIT) {
    while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) {
      if (m.message == WM_QUIT)
        break;
      TranslateMessage(&m);
      DispatchMessageA(&m);
    }
    if (m.message == WM_QUIT)
      break;
    if (!width || !height) {
      WaitMessage();
      continue;
    }
    QueryPerformanceCounter(&now);
    if (!paused)
      t += fmin(.1, (double)(now.QuadPart - old.QuadPart) / freq.QuadPart);
    old = now;
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    draw();
    SwapBuffers(dc);
    Sleep(8);
  }
  wglMakeCurrent(NULL, NULL);
  wglDeleteContext(context);
  ReleaseDC(w, dc);
  DestroyWindow(w);
  return 0;
}
