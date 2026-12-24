// Windows x64, MinGW-w64
// gcc -std=c11 -O2 Lab2.c -o Lab2.exe -mwindows -lopengl32 -lglu32 -lgdi32 -luser32 -lole32 -luuid -lwindowscodecs -lshlwapi -lcrypt32
#define TITLE "Solar System"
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

#include <GL/glext.h>
#include <objbase.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wincrypt.h>
static void fail(const char *why) {
  MessageBoxA(NULL, why, "Orbit", MB_ICONERROR);
  exit(5);
}
#define CHECK(x)                                                               \
  do {                                                                         \
    if (FAILED(x))                                                             \
      fail(#x);                                                                \
  } while (0)
static const char *const pictures[4];
static GLuint maps[4], program;
static double p[3][3], view[16], proj[16];
static GLint viewport[4];
static const double radius[] = {1.5, .76, .27};
static int mode, picked = -1;
// Windows Imaging Component 解码源码末尾的 JPEG 图片。
static GLuint texture(IWICImagingFactory *factory, const char *data) {
  DWORD size = 0;
  if (!CryptStringToBinaryA(data, 0, CRYPT_STRING_BASE64, NULL, &size, NULL,
                            NULL))
    fail("JPEG size");
  BYTE *bytes = malloc(size);
  if (!bytes || !CryptStringToBinaryA(data, 0, CRYPT_STRING_BASE64, bytes,
                                      &size, NULL, NULL))
    fail("JPEG data");
  IStream *stream = SHCreateMemStream(bytes, size);
  if (!stream)
    fail("Image stream");
  IWICBitmapDecoder *decoder;
  IWICBitmapFrameDecode *frame;
  IWICFormatConverter *rgb;
  CHECK(IWICImagingFactory_CreateDecoderFromStream(
      factory, stream, NULL, WICDecodeMetadataCacheOnLoad, &decoder));
  CHECK(IWICBitmapDecoder_GetFrame(decoder, 0, &frame));
  CHECK(IWICImagingFactory_CreateFormatConverter(factory, &rgb));
  CHECK(IWICFormatConverter_Initialize(
      rgb, (IWICBitmapSource *)frame, &GUID_WICPixelFormat24bppRGB,
      WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom));
  UINT w, h;
  CHECK(IWICFormatConverter_GetSize(rgb, &w, &h));
  BYTE *pixels = malloc(w * h * 3);
  if (!pixels)
    fail("Image buffer");
  CHECK(IWICFormatConverter_CopyPixels(rgb, NULL, w * 3, w * h * 3, pixels));
  GLuint id;
  glGenTextures(1, &id);
  glBindTexture(GL_TEXTURE_2D, id);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE,
               pixels);
  IWICFormatConverter_Release(rgb);
  IWICBitmapFrameDecode_Release(frame);
  IWICBitmapDecoder_Release(decoder);
  IStream_Release(stream);
  free(pixels);
  free(bytes);
  return id;
}
static PFNGLCREATESHADERPROC glCreateShader;
static PFNGLSHADERSOURCEPROC glShaderSource;
static PFNGLCOMPILESHADERPROC glCompileShader;
static PFNGLGETSHADERIVPROC glGetShaderiv;
static PFNGLGETSHADERINFOLOGPROC glGetShaderInfoLog;
static PFNGLATTACHSHADERPROC glAttachShader;
static PFNGLDELETESHADERPROC glDeleteShader;
static PFNGLCREATEPROGRAMPROC glCreateProgram;
static PFNGLLINKPROGRAMPROC glLinkProgram;
static PFNGLGETPROGRAMIVPROC glGetProgramiv;
static PFNGLGETUNIFORMLOCATIONPROC glGetUniformLocation;
static PFNGLUSEPROGRAMPROC glUseProgram;
static PFNGLACTIVETEXTUREPROC glActiveTexture;
static PFNGLUNIFORM1IPROC glUniform1i;
static PFNGLUNIFORM1FPROC glUniform1f;
static PFNGLUNIFORM3FPROC glUniform3f;
static const char vs[] = "#version 120\n"
                         " varying vec3 n,p;\n"
                         " void main(){\n"
                         " p=vec3(gl_ModelViewMatrix*gl_Vertex);\n"
                         " n=normalize(gl_NormalMatrix*gl_Normal);\n"
                         " gl_Position=gl_ProjectionMatrix*vec4(p,1.);\n"
                         " gl_TexCoord[0]=gl_MultiTexCoord0;\n"
                         " }\n";
static const char fs[] =
    "#version 120\n"
    " uniform sampler2D tex,lights;\n"
    " uniform vec3 sun,other;\n"
    " uniform float blocker;\n"
    " uniform int id;\n"
    " varying vec3 n,p;\n"
    " void main(){\n"
    " vec3 N=normalize(n),L=normalize(sun-p),V=normalize(-p);\n"
    " vec3 albedo=texture2D(tex,gl_TexCoord[0].st).rgb;\n"
    " float d=dot(other-p,L);\n"
    " float shadow=(d>0. && "
    "d<length(sun-p))?smoothstep(blocker*.72,blocker*1.12,length(other-p-L*d)):"
    "1.;\n"
    " float diffuse=max(dot(N,L),0.)*shadow;\n"
    " vec3 c=albedo*(.21+1.17*diffuse);\n"
    " if(id==1){\n"
    " c+=texture2D(lights,gl_TexCoord[0].st).rgb*(1.-smoothstep(0.,.23,diffuse)"
    ");\n"
    " c+=vec3(.1,.38,.83)*pow(1.-max(dot(N,V),0.),3.)*(.16+diffuse);\n"
    " c+=vec3(.5)*pow(max(dot(normalize(L+V),N),0.),46.)*diffuse;\n"
    " }\n"
    " if(id==0)c=albedo*(1.28-.32*dot(N,V));\n"
    " gl_FragColor=vec4(c,1.);\n"
    " }\n";
static void attach(GLenum kind, const char *src) {
  GLuint id = glCreateShader(kind);
  glShaderSource(id, 1, &src, NULL);
  glCompileShader(id);
  GLint ok;
  glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char why[1024];
    glGetShaderInfoLog(id, sizeof why, NULL, why);
    fail(why);
  }
  glAttachShader(program, id);
  glDeleteShader(id);
}
static void setup(void) {
  yaw = -.72;
  glCreateShader = (PFNGLCREATESHADERPROC)wglGetProcAddress("glCreateShader");
  if (!glCreateShader)
    fail("Missing glCreateShader");
  glShaderSource = (PFNGLSHADERSOURCEPROC)wglGetProcAddress("glShaderSource");
  if (!glShaderSource)
    fail("Missing glShaderSource");
  glCompileShader =
      (PFNGLCOMPILESHADERPROC)wglGetProcAddress("glCompileShader");
  if (!glCompileShader)
    fail("Missing glCompileShader");
  glGetShaderiv = (PFNGLGETSHADERIVPROC)wglGetProcAddress("glGetShaderiv");
  if (!glGetShaderiv)
    fail("Missing glGetShaderiv");
  glGetShaderInfoLog =
      (PFNGLGETSHADERINFOLOGPROC)wglGetProcAddress("glGetShaderInfoLog");
  if (!glGetShaderInfoLog)
    fail("Missing glGetShaderInfoLog");
  glAttachShader = (PFNGLATTACHSHADERPROC)wglGetProcAddress("glAttachShader");
  if (!glAttachShader)
    fail("Missing glAttachShader");
  glDeleteShader = (PFNGLDELETESHADERPROC)wglGetProcAddress("glDeleteShader");
  if (!glDeleteShader)
    fail("Missing glDeleteShader");
  glCreateProgram =
      (PFNGLCREATEPROGRAMPROC)wglGetProcAddress("glCreateProgram");
  if (!glCreateProgram)
    fail("Missing glCreateProgram");
  glLinkProgram = (PFNGLLINKPROGRAMPROC)wglGetProcAddress("glLinkProgram");
  if (!glLinkProgram)
    fail("Missing glLinkProgram");
  glGetProgramiv = (PFNGLGETPROGRAMIVPROC)wglGetProcAddress("glGetProgramiv");
  if (!glGetProgramiv)
    fail("Missing glGetProgramiv");
  glGetUniformLocation =
      (PFNGLGETUNIFORMLOCATIONPROC)wglGetProcAddress("glGetUniformLocation");
  if (!glGetUniformLocation)
    fail("Missing glGetUniformLocation");
  glUseProgram = (PFNGLUSEPROGRAMPROC)wglGetProcAddress("glUseProgram");
  if (!glUseProgram)
    fail("Missing glUseProgram");
  glActiveTexture =
      (PFNGLACTIVETEXTUREPROC)wglGetProcAddress("glActiveTexture");
  if (!glActiveTexture)
    fail("Missing glActiveTexture");
  glUniform1i = (PFNGLUNIFORM1IPROC)wglGetProcAddress("glUniform1i");
  if (!glUniform1i)
    fail("Missing glUniform1i");
  glUniform1f = (PFNGLUNIFORM1FPROC)wglGetProcAddress("glUniform1f");
  if (!glUniform1f)
    fail("Missing glUniform1f");
  glUniform3f = (PFNGLUNIFORM3FPROC)wglGetProcAddress("glUniform3f");
  if (!glUniform3f)
    fail("Missing glUniform3f");
  CHECK(CoInitialize(NULL));
  IWICImagingFactory *factory;
  CHECK(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
                         &IID_IWICImagingFactory, (void **)&factory));
  for (int i = 0; i < 4; i++)
    maps[i] = texture(factory, pictures[i]);
  IWICImagingFactory_Release(factory);
  CoUninitialize();
  program = glCreateProgram();
  attach(GL_VERTEX_SHADER, vs);
  attach(GL_FRAGMENT_SHADER, fs);
  glLinkProgram(program);
  GLint ok;
  glGetProgramiv(program, GL_LINK_STATUS, &ok);
  if (!ok)
    fail("GLSL link failed");
}
static void key(int k) {
  if (k == 'R' || k == 'E') {
    mode = k == 'R' ? 0 : (mode + 1) % 3;
    yaw = mode == 1 ? -1.04 : -.72;
    zoom = 1;
    picked = -1;
  }
}
// 反投影近、远平面上的点，取射线与三个球的最近正向交点。
static void click(int x, int y) {
  double o[3], ray[3], best = 1e9, len = 0;
  if (!gluUnProject(x, height - y, 0, view, proj, viewport, o, o + 1, o + 2) ||
      !gluUnProject(x, height - y, 1, view, proj, viewport, ray, ray + 1,
                    ray + 2))
    return;
  for (int j = 0; j < 3; j++) {
    ray[j] -= o[j];
    len += ray[j] * ray[j];
  }
  picked = -1;
  for (int i = 0; i < 3; i++) {
    double d = 0, r2 = 0;
    for (int j = 0; j < 3; j++) {
      double a = p[i][j] - o[j];
      d += a * ray[j] / sqrt(len);
      r2 += a * a;
    }
    double det = d * d - r2 + radius[i] * radius[i];
    if (det < 0)
      continue;
    double dist = d - sqrt(det);
    if (dist < 0)
      dist = d + sqrt(det);
    if (dist > 0 && dist < best) {
      best = dist;
      picked = i;
    }
  }
}
static void sphere(double r) {
  for (int j = 0; j < 48; j++) {
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 96; i++)
      for (int k = 0; k < 2; k++) {
        double u = i / 96., v = (j + k) / 48., a = 2 * pi * u,
               b = pi * (.5 - v);
        double x = cos(a) * cos(b), y = sin(b), z = sin(a) * cos(b);
        glNormal3d(x, y, z);
        glTexCoord2d(u, v);
        glVertex3d(x * r, y * r, z * r);
      }
    glEnd();
  }
}
static GLint loc(const char *name) {
  return glGetUniformLocation(program, name);
}
static void draw(void) {
  overlay();
  glColor3f(.01, .02, .06);
  glRecti(0, 0, width, height);
  unsigned seed = 702;
  glBegin(GL_POINTS);
  for (int i = 0; i < 1400; i++) {
    seed = 1664525u * seed + 1013904223u;
    int x = (seed >> 8) % width;
    seed = 1664525u * seed + 1013904223u;
    float c = .15f + (seed & 255) / 320.f;
    glColor3f(c, c, c);
    glVertex2i(x, (seed >> 8) % height);
  }
  glEnd();
  double a = mode ? 0 : t * .18,
         b = mode ? (mode == 1 ? pi : 0) : t * .92 + 1.3;
  p[1][0] = 5 * cos(a);
  p[1][2] = 5 * sin(a);
  p[2][0] = p[1][0] + 1.6 * cos(b);
  p[2][2] = p[1][2] + 1.6 * sin(b);
  camera(mode ? p[1][0] : 0, 0, mode ? 5 : 13);
  glGetDoublev(GL_MODELVIEW_MATRIX, view);
  glGetDoublev(GL_PROJECTION_MATRIX, proj);
  glGetIntegerv(GL_VIEWPORT, viewport);
  glColor3f(.13, .29, .40);
  for (int i = 0; i < 2; i++) {
    double r = i ? 1.6 : 5;
    glBegin(GL_LINE_LOOP);
    for (int j = 0; j < 180; j++) {
      double q = j * pi / 90;
      glVertex3d(p[i][0] + r * cos(q), 0, p[i][2] + r * sin(q));
    }
    glEnd();
  }
  glUseProgram(program);
  glActiveTexture(GL_TEXTURE1);
  glBindTexture(GL_TEXTURE_2D, maps[3]);
  glUniform1i(loc("lights"), 1);
  glActiveTexture(GL_TEXTURE0);
  glUniform1i(loc("tex"), 0);
  glUniform3f(loc("sun"), view[12], view[13], view[14]);
  for (int i = 0; i < 3; i++) {
    int other = i == 1 ? 2 : 1;
    GLfloat q[3];
    for (int j = 0; j < 3; j++)
      q[j] = view[j] * p[other][0] + view[j + 8] * p[other][2] + view[j + 12];
    glUniform3f(loc("other"), q[0], q[1], q[2]);
    glUniform1f(loc("blocker"), radius[other]);
    glUniform1i(loc("id"), i);
    glBindTexture(GL_TEXTURE_2D, maps[i]);
    glPushMatrix();
    glTranslated(p[i][0], 0, p[i][2]);
    glRotated(t * (i == 1 ? 32 : 9), 0, 1, 0);
    sphere(radius[i]);
    glPopMatrix();
  }
  glUseProgram(0);
  overlay();
  text(20, 32,
       mode == 0   ? "SOLAR SYSTEM"
       : mode == 1 ? "SOLAR ECLIPSE"
                   : "LUNAR ECLIPSE");
  text(20, height - 20,
       "Click: identify   E: eclipse   SPACE: pause   Drag / Wheel: orbit / "
       "zoom   R: reset");
  if (picked >= 0) {
    const char *names[] = {"SUN", "EARTH", "MOON"};
    double x, y, z;
    if (gluProject(p[picked][0], 0, p[picked][2], view, proj, viewport, &x, &y,
                   &z) &&
        z > 0 && z < 1) {
      y = height - y;
      glColor3f(.02, .06, .12);
      glRectd(x - 35, y - 14, x + 35, y + 14);
      text(x - 28, y + 7, names[picked]);
    }
  }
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

// Sun: procedural. Earth, Moon and night lights: Three.js example textures.
// https://github.com/mrdoob/three.js/tree/dev/examples/textures/planets
// clang-format off
static const char *const pictures[4]={
// sun
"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"
"iLP/2Q==",
// earth
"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"
"KA//2Q==",
// moon
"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"
"/9k=",
// night
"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",
};
