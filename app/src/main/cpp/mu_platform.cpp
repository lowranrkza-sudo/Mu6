// mu_platform.cpp - ชั้นแพลตฟอร์ม Android ของจริง (ดูคำอธิบายใน mu_platform.h)
// คอมไพล์รวมกับซอร์สเกม (ผ่าน -include gl_legacy.h -include win32_shim.h เหมือนไฟล์เกมอื่น)
#include <jni.h>
#include <pthread.h>
#include <poll.h>
#include <sys/socket.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <EGL/egl.h>
#include <atomic>
#include <unwind.h>
#include <dlfcn.h>
#include <signal.h>
#include <cxxabi.h>
#include <stdlib.h>
#include <deque>
#include <mutex>

#include "gl_legacy.h"
#include "win32_shim.h"

// ตัวแปร/ฟังก์ชันของเกมที่เราต้องใช้
extern int WindowWidth;
extern int WindowHeight;
extern int SceneFlag;   // 1=โลโก้ 2=login 4=เลือกตัวละคร 5=เข้าเกม
int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR szCmdLine, int nCmdShow);
void mu_server_start(int port);   // mu_server.cpp: เซิร์ฟเวอร์จำลองในแอป (ฟังเฉพาะ 127.0.0.1)

namespace {

// หมายเลขข้อความ Windows ที่ใช้ในไฟล์นี้ (ใส่เองเพื่อไม่พึ่งว่า shim ประกาศไว้ครบ)
const UINT kWM_ACTIVATE    = 0x0006;
const UINT kWM_QUIT        = 0x0012;
const UINT kWM_KEYDOWN     = 0x0100;
const UINT kWM_KEYUP       = 0x0101;
const UINT kWM_CHAR        = 0x0102;
const UINT kWM_TIMER       = 0x0113;
const UINT kWM_MOUSEMOVE   = 0x0200;
const UINT kWM_LBUTTONDOWN = 0x0201;
const UINT kWM_LBUTTONUP   = 0x0202;
const long kFD_READ  = 0x01;
const long kFD_WRITE = 0x02;
const long kFD_CLOSE = 0x20;

// ---------- "หน้าต่าง" ปลอม (มีใบเดียว) ----------
struct FakeWindow { WNDPROC proc; };
FakeWindow g_window = { nullptr };
int g_dcDummy = 0;
std::map<std::string, WNDPROC> g_classes;

// ---------- คิวข้อความ / ตัวจับเวลา / socket ----------
struct TimerRec { HWND hwnd; UINT_PTR id; UINT interval; uint64_t next; };
struct SockRec  { int fd; HWND hwnd; UINT msg; long events; bool readPending; bool closeSent; uint64_t lastWrite; };

std::mutex g_mtx;
std::deque<MSG> g_queue;
std::vector<TimerRec> g_timers;
std::vector<SockRec> g_socks;

// ---------- ค่าตั้งต้นที่ Java ส่งมา ----------
std::string g_dataDir = ".";
std::string g_serverHost = "127.0.0.1";
int g_serverPort = 44405;

// ---------- พื้นผิววาดภาพ (จาก SurfaceView) ----------
ANativeWindow* g_nativeWin = nullptr;      // ป้องกันด้วย g_mtx
std::atomic<int> g_surfaceGen{0};          // เพิ่มทุกครั้งที่ Java เปลี่ยนพื้นผิว
std::atomic<bool> g_surfaceInUse{false};   // เธรดเกมถือ EGL surface อยู่หรือไม่
int g_surfaceGenApplied = -1;              // เธรดเกมเท่านั้น

EGLDisplay g_dpy = EGL_NO_DISPLAY;
EGLSurface g_surf = EGL_NO_SURFACE;
EGLContext g_ctx = EGL_NO_CONTEXT;
EGLConfig  g_cfg = nullptr;

// ---------- เมาส์ปลอมจากการสัมผัส ----------
std::atomic<int>  g_mouseX{0};
std::atomic<int>  g_mouseY{0};
std::atomic<bool> g_touchDown{false};

bool g_threadStarted = false;
pthread_t g_thread;
std::atomic<int> g_frames{0};   // จำนวนครั้งที่ SwapBuffers สำเร็จ

uint64_t nowMs() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
}

// ต้องถือ g_mtx อยู่
void pushLocked(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    MSG m;
    memset(&m, 0, sizeof(m));
    m.hwnd = hwnd;
    m.message = msg;
    m.wParam = wp;
    m.lParam = lp;
    m.time = (DWORD)nowMs();
    g_queue.push_back(m);
}

void post(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    std::lock_guard<std::mutex> l(g_mtx);
    pushLocked(hwnd, msg, wp, lp);
}

// เช็กตัวจับเวลาและ socket แล้วใส่ข้อความเข้าคิว (เรียกทุกครั้งที่เกมถามหาข้อความ)
void pump() {
    const uint64_t t = nowMs();
    std::vector<SockRec> snap;
    {
        std::lock_guard<std::mutex> l(g_mtx);
        for (TimerRec& tm : g_timers) {
            if (t >= tm.next) {
                pushLocked(tm.hwnd, kWM_TIMER, (WPARAM)tm.id, 0);
                tm.next = t + (tm.interval ? tm.interval : 1);
            }
        }
        snap = g_socks;
    }
    if (snap.empty()) return;

    std::vector<pollfd> pfds(snap.size());
    for (size_t i = 0; i < snap.size(); i++) {
        pfds[i].fd = snap[i].fd;
        pfds[i].events = POLLIN | POLLOUT;
        pfds[i].revents = 0;
    }
    if (poll(pfds.data(), (nfds_t)pfds.size(), 0) <= 0) return;

    for (size_t i = 0; i < snap.size(); i++) {
        const short re = pfds[i].revents;
        if (!re) continue;
        const int fd = snap[i].fd;
        bool wantRead = false, wantClose = false, wantWrite = false;

        if (re & POLLIN) {
            char c;
            ssize_t r = recv(fd, &c, 1, MSG_PEEK | MSG_DONTWAIT);
            if (r == 0) wantClose = true;        // อีกฝั่งปิดการเชื่อมต่อ
            else if (r > 0) wantRead = true;     // มีข้อมูลรออ่าน
        }
        if ((re & (POLLHUP | POLLERR)) && !(re & POLLIN)) wantClose = true;
        if (re & POLLOUT) wantWrite = true;

        std::lock_guard<std::mutex> l(g_mtx);
        for (SockRec& s : g_socks) {
            if (s.fd != fd) continue;
            if (wantRead && (s.events & kFD_READ) && !s.readPending) {
                s.readPending = true;
                pushLocked(s.hwnd, s.msg, (WPARAM)fd, (LPARAM)MAKELONG(kFD_READ, 0));
            }
            // FD_WRITE: ส่งซ้ำได้ ไม่เป็นไร (ถ้าไม่มีของค้างส่ง เกมจะไม่ทำอะไร) จำกัดทุก 200 มิลลิวินาที
            if (wantWrite && (s.events & kFD_WRITE) && t - s.lastWrite >= 200) {
                s.lastWrite = t;
                pushLocked(s.hwnd, s.msg, (WPARAM)fd, (LPARAM)MAKELONG(kFD_WRITE, 0));
            }
            if (wantClose && (s.events & kFD_CLOSE) && !s.closeSent) {
                s.closeSent = true;
                pushLocked(s.hwnd, s.msg, (WPARAM)fd, (LPARAM)MAKELONG(kFD_CLOSE, 0));
            }
            break;
        }
    }
}

// ---------- EGL ----------
bool eglSetup() {
    if (g_dpy == EGL_NO_DISPLAY) {
        g_dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        if (g_dpy == EGL_NO_DISPLAY || !eglInitialize(g_dpy, nullptr, nullptr)) {
            MU_LOGE("eglInitialize ล้มเหลว");
            g_dpy = EGL_NO_DISPLAY;
            return false;
        }
    }
    const EGLint attrs[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
        EGL_DEPTH_SIZE, 16,
        EGL_NONE
    };
    EGLint n = 0;
    if (!eglChooseConfig(g_dpy, attrs, &g_cfg, 1, &n) || n < 1) {
        MU_LOGE("eglChooseConfig ไม่เจอ config");
        return false;
    }
    return true;
}

// สร้าง EGL surface จากหน้าต่างล่าสุดที่ Java ส่งมา; ถ้ายังไม่มีจะรอ (เกมหยุดชั่วคราวตอนแอปอยู่เบื้องหลัง)
void createSurface() {
    ANativeWindow* w = nullptr;
    for (;;) {
        {
            std::lock_guard<std::mutex> l(g_mtx);
            w = g_nativeWin;
            if (w) ANativeWindow_acquire(w);
        }
        if (w) break;
        usleep(20 * 1000);
    }
    EGLint fmt = 0;
    eglGetConfigAttrib(g_dpy, g_cfg, EGL_NATIVE_VISUAL_ID, &fmt);
    // ตั้งขนาดบัฟเฟอร์เท่าความละเอียดของเกม ระบบจะขยายภาพเต็ม view เอง
    ANativeWindow_setBuffersGeometry(w, WindowWidth > 0 ? WindowWidth : 640,
                                        WindowHeight > 0 ? WindowHeight : 480, fmt);
    g_surfaceGenApplied = g_surfaceGen.load();
    g_surf = eglCreateWindowSurface(g_dpy, g_cfg, w, nullptr);
    ANativeWindow_release(w);
    if (g_surf == EGL_NO_SURFACE) MU_LOGE("eglCreateWindowSurface ล้มเหลว (0x%x)", eglGetError());
    g_surfaceInUse = (g_surf != EGL_NO_SURFACE);
}

void destroySurface() {
    if (g_surf != EGL_NO_SURFACE) {
        eglMakeCurrent(g_dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        eglDestroySurface(g_dpy, g_surf);
        g_surf = EGL_NO_SURFACE;
    }
    g_surfaceInUse = false;
}

}  // namespace

// ======================= หน้าต่าง / ข้อความ =======================

WORD RegisterClass(const WNDCLASSA* wc) {
    if (!wc || !wc->lpszClassName) return 0;
    g_classes[wc->lpszClassName] = wc->lpfnWndProc;
    return 1;
}

HWND CreateWindowEx(DWORD, LPCSTR cls, LPCSTR, DWORD, int, int, int, int,
                    HWND, void*, HINSTANCE, void*) {
    auto it = cls ? g_classes.find(cls) : g_classes.end();
    if (it == g_classes.end()) {
        MU_LOGE("CreateWindowEx: ไม่รู้จัก class");
        return nullptr;
    }
    g_window.proc = it->second;
    mu_mainWindow = (HWND)&g_window;
    // บอกเกมว่าหน้าต่างทำงานอยู่ (g_bWndActive = true ผ่าน WM_ACTIVATE / WA_ACTIVE)
    post((HWND)&g_window, kWM_ACTIVATE, 1, 0);
    return (HWND)&g_window;
}

HDC GetDC(HWND) { return (HDC)&g_dcDummy; }

BOOL PeekMessage(MSG* msg, HWND, UINT, UINT, UINT flags) {
    pump();
    std::lock_guard<std::mutex> l(g_mtx);
    if (g_queue.empty()) return FALSE;
    if (msg) *msg = g_queue.front();
    if (flags & 1) g_queue.pop_front();   // PM_REMOVE
    return TRUE;
}

BOOL GetMessage(MSG* msg, HWND, UINT, UINT) {
    for (;;) {
        pump();
        {
            std::lock_guard<std::mutex> l(g_mtx);
            if (!g_queue.empty()) {
                if (msg) *msg = g_queue.front();
                g_queue.pop_front();
                return (msg && msg->message == kWM_QUIT) ? FALSE : TRUE;
            }
        }
        usleep(1000);
    }
}

BOOL TranslateMessage(const MSG*) { return TRUE; }

LRESULT DispatchMessage(const MSG* m) {
    if (!m) return 0;
    if (LOWORD(m->lParam) == kFD_READ) {
        // ข้อความ FD_READ ถูกหยิบออกจากคิวแล้ว: เปิดให้แจ้งครั้งต่อไปได้
        std::lock_guard<std::mutex> l(g_mtx);
        for (SockRec& s : g_socks)
            if (s.msg == m->message && (WPARAM)s.fd == m->wParam) s.readPending = false;
    }
    if (m->hwnd == (HWND)&g_window && g_window.proc)
        return g_window.proc(m->hwnd, m->message, m->wParam, m->lParam);
    return 0;
}

BOOL PostMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    post(hwnd, msg, wp, lp);
    return TRUE;
}

LRESULT SendMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (hwnd == (HWND)&g_window && g_window.proc) return g_window.proc(hwnd, msg, wp, lp);
    return 0;
}

void PostQuitMessage(int) { post(nullptr, kWM_QUIT, 0, 0); }

UINT_PTR SetTimer(HWND hwnd, UINT_PTR id, UINT ms, void*) {
    std::lock_guard<std::mutex> l(g_mtx);
    for (TimerRec& t : g_timers) {
        if (t.hwnd == hwnd && t.id == id) { t.interval = ms; t.next = nowMs() + ms; return id; }
    }
    TimerRec t;
    t.hwnd = hwnd; t.id = id; t.interval = ms; t.next = nowMs() + ms;
    g_timers.push_back(t);
    return id;
}

BOOL KillTimer(HWND hwnd, UINT_PTR id) {
    std::lock_guard<std::mutex> l(g_mtx);
    for (size_t i = 0; i < g_timers.size(); i++) {
        if (g_timers[i].hwnd == hwnd && g_timers[i].id == id) {
            g_timers.erase(g_timers.begin() + i);
            return TRUE;
        }
    }
    return FALSE;
}

// ======================= socket =======================

int WSAAsyncSelect(int s, HWND hwnd, UINT msg, long events) {
    std::lock_guard<std::mutex> l(g_mtx);
    if (events == 0) {
        for (size_t i = 0; i < g_socks.size(); i++)
            if (g_socks[i].fd == s) { g_socks.erase(g_socks.begin() + i); break; }
        int fl = fcntl(s, F_GETFL, 0);
        if (fl >= 0) fcntl(s, F_SETFL, fl & ~O_NONBLOCK);
        return 0;
    }
    // เหมือน Winsock: ตั้ง socket เป็น non-blocking อัตโนมัติ
    int fl = fcntl(s, F_GETFL, 0);
    if (fl >= 0) fcntl(s, F_SETFL, fl | O_NONBLOCK);

    for (SockRec& r : g_socks) {
        if (r.fd == s) { r.hwnd = hwnd; r.msg = msg; r.events = events; return 0; }
    }
    SockRec r;
    r.fd = s; r.hwnd = hwnd; r.msg = msg; r.events = events;
    r.readPending = false; r.closeSent = false; r.lastWrite = 0;
    g_socks.push_back(r);
    return 0;
}

// ======================= เมาส์ / คีย์ / ไฟล์ =======================

BOOL GetCursorPos(POINT* p) {
    if (p) { p->x = g_mouseX.load(); p->y = g_mouseY.load(); }
    return TRUE;
}

SHORT GetAsyncKeyState(int vk) {
    if (vk == 0x01 /* VK_LBUTTON */ && g_touchDown.load()) return (SHORT)0x8000;
    return 0;
}

DWORD GetModuleFileName(HMODULE, LPSTR buf, DWORD n) {
    // เกมเปิดไฟล์ "exe ของตัวเอง" ตอนเริ่ม: เราสร้างไฟล์เปล่า main.exe ในโฟลเดอร์ข้อมูลไว้ให้
    const char* name = "main.exe";
    if (!buf || n == 0) return 0;
    strncpy(buf, name, n - 1);
    buf[n - 1] = 0;
    return (DWORD)strlen(buf);
}

// ======================= OpenGL: WGL -> EGL =======================

HGLRC wglCreateContext(HDC) {
    if (!eglSetup()) return nullptr;
    if (g_ctx == EGL_NO_CONTEXT) {
        const EGLint ctxAttrs[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
        g_ctx = eglCreateContext(g_dpy, g_cfg, EGL_NO_CONTEXT, ctxAttrs);
        if (g_ctx == EGL_NO_CONTEXT) {
            MU_LOGE("eglCreateContext ล้มเหลว (0x%x)", eglGetError());
            return nullptr;
        }
        mu_gl::contextLost();   // shader เดิมใช้ไม่ได้กับ context ใหม่
    }
    return (HGLRC)g_ctx;
}

BOOL wglMakeCurrent(HDC, HGLRC rc) {
    if (!rc) {
        if (g_dpy != EGL_NO_DISPLAY)
            eglMakeCurrent(g_dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        return TRUE;
    }
    if (g_surf == EGL_NO_SURFACE) createSurface();
    if (g_surf == EGL_NO_SURFACE) return FALSE;
    return eglMakeCurrent(g_dpy, g_surf, g_surf, g_ctx) ? TRUE : FALSE;
}

BOOL wglDeleteContext(HGLRC) {
    if (g_dpy == EGL_NO_DISPLAY) return TRUE;
    destroySurface();
    if (g_ctx != EGL_NO_CONTEXT) {
        eglDestroyContext(g_dpy, g_ctx);
        g_ctx = EGL_NO_CONTEXT;
    }
    mu_gl::contextLost();
    return TRUE;
}

BOOL SwapBuffers(HDC) {
    if (g_dpy == EGL_NO_DISPLAY || g_ctx == EGL_NO_CONTEXT) return FALSE;
    if (g_surf == EGL_NO_SURFACE || g_surfaceGenApplied != g_surfaceGen.load()) {
        // Java เปลี่ยน/ทำลายพื้นผิว (เช่น พับแอปไปเบื้องหลัง): คืนของเก่าแล้วรอของใหม่
        destroySurface();
        createSurface();
        if (g_surf == EGL_NO_SURFACE) return FALSE;
        eglMakeCurrent(g_dpy, g_surf, g_surf, g_ctx);
    }
    g_frames++;
    if (!eglSwapBuffers(g_dpy, g_surf)) {
        MU_LOGE("eglSwapBuffers ล้มเหลว (0x%x)", eglGetError());
        g_surfaceGenApplied = -1;   // บังคับสร้าง surface ใหม่รอบหน้า
    }
    return TRUE;
}

// ======================= เธรดเกม + JNI =======================

#include "mu_watchdog.h"

static void* gameThread(void*) {
    if (chdir(g_dataDir.c_str()) != 0) MU_LOGE("chdir ไปที่ %s ไม่ได้", g_dataDir.c_str());
    int fd = open("main.exe", O_CREAT | O_WRONLY, 0644);   // ไฟล์เปล่าให้ OpenMainExe เปิดผ่าน
    if (fd >= 0) close(fd);

    char cmd[256];
    snprintf(cmd, sizeof(cmd), "main.exe /u%s /p%d", g_serverHost.c_str(), g_serverPort);
    MU_LOGI("เริ่มเกม: ข้อมูล=%s คำสั่ง=%s", g_dataDir.c_str(), cmd);
    if (g_serverHost == "127.0.0.1") mu_server_start(g_serverPort);   // พอร์ตพร้อมก่อนเกมเริ่มต่อเชื่อม
    pthread_t wd; pthread_create(&wd, nullptr, watchdogThread, nullptr);
    int rc = WinMain(nullptr, nullptr, cmd, 1);
    MU_LOGE("WinMain จบการทำงาน (ค่าที่คืน %d)", rc);
    // เกมสั่งปิดตัวเองแล้ว: ปิดทั้งโปรเซส ไม่งั้นแอปค้างจอมืดและเปิดใหม่ก็ไม่เริ่มเกม
    _exit(0);
    return nullptr;
}

static std::string jstr(JNIEnv* env, jstring s) {
    if (!s) return std::string();
    const char* c = env->GetStringUTFChars(s, nullptr);
    std::string r(c ? c : "");
    if (c) env->ReleaseStringUTFChars(s, c);
    return r;
}

extern "C" {

// ตั้งโฟลเดอร์ข้อมูลเกม + ที่อยู่เซิร์ฟเวอร์ (เรียกก่อน nativeSurface)
JNIEXPORT void JNICALL
Java_com_example_mygame_MainActivity_nativeInit(JNIEnv* env, jclass, jstring dataDir, jstring host, jint port) {
    g_dataDir = jstr(env, dataDir);
    std::string h = jstr(env, host);
    if (!h.empty()) g_serverHost = h;
    if (port > 0) g_serverPort = port;
}

// surface = null เมื่อพื้นผิวถูกทำลาย; เกมเริ่มทำงานเมื่อได้พื้นผิวครั้งแรก
JNIEXPORT void JNICALL
Java_com_example_mygame_MainActivity_nativeSurface(JNIEnv* env, jclass, jobject surface) {
    bool start = false;
    {
        std::lock_guard<std::mutex> l(g_mtx);
        if (g_nativeWin) { ANativeWindow_release(g_nativeWin); g_nativeWin = nullptr; }
        if (surface) g_nativeWin = ANativeWindow_fromSurface(env, surface);
        g_surfaceGen++;
        if (g_nativeWin && !g_threadStarted) { g_threadStarted = true; start = true; }
    }
    if (start) {
        pthread_attr_t attr;
        pthread_attr_init(&attr);
        pthread_attr_setstacksize(&attr, 16 * 1024 * 1024);   // เกมเก่าใช้อาร์เรย์บนสแตกเยอะ
        pthread_create(&g_thread, &attr, gameThread, nullptr);
        pthread_attr_destroy(&attr);
    }
    if (!surface) {
        // Android ต้องการให้เลิกใช้พื้นผิวก่อน surfaceDestroyed จะคืน: รอให้เธรดเกมปล่อย (ไม่เกิน 1 วินาที)
        for (int i = 0; i < 200 && g_surfaceInUse.load(); i++) usleep(5000);
    }
}

// action ตาม MotionEvent: 0=down 1=up 2=move 3=cancel ; x,y เป็นพิกัดใน view ขนาด vw x vh
JNIEXPORT void JNICALL
Java_com_example_mygame_MainActivity_nativeTouch(JNIEnv*, jclass, jint action, jfloat x, jfloat y, jint vw, jint vh) {
    if (vw <= 0 || vh <= 0 || WindowWidth <= 0 || WindowHeight <= 0) return;
    int gx = (int)(x * (float)WindowWidth / (float)vw);
    int gy = (int)(y * (float)WindowHeight / (float)vh);
    if (gx < 0) gx = 0;
    if (gy < 0) gy = 0;
    if (gx >= WindowWidth) gx = WindowWidth - 1;
    if (gy >= WindowHeight) gy = WindowHeight - 1;
    g_mouseX = gx;
    g_mouseY = gy;

    HWND h = (HWND)&g_window;
    LPARAM lp = (LPARAM)MAKELONG(gx, gy);
    if (action == 0) {
        g_touchDown = true;
        post(h, kWM_MOUSEMOVE, 0, lp);
        post(h, kWM_LBUTTONDOWN, 1 /* MK_LBUTTON */, lp);
    } else if (action == 2) {
        post(h, kWM_MOUSEMOVE, g_touchDown.load() ? 1 : 0, lp);
    } else if (action == 1 || action == 3) {
        post(h, kWM_MOUSEMOVE, 1, lp);
        g_touchDown = false;
        post(h, kWM_LBUTTONUP, 0, lp);
    }
}

// พิมพ์ตัวอักษร (Backspace=8, Enter=13, Tab=9 ก็ส่งเป็นตัวอักษรเหมือน Windows)
JNIEXPORT void JNICALL
Java_com_example_mygame_MainActivity_nativeChar(JNIEnv*, jclass, jint ch) {
    post((HWND)&g_window, kWM_CHAR, (WPARAM)ch, 1);
}

// ปุ่มพิเศษ (ลูกศร ฯลฯ) ใช้รหัส VK ของ Windows
JNIEXPORT void JNICALL
Java_com_example_mygame_MainActivity_nativeKey(JNIEnv*, jclass, jint vk, jboolean down) {
    post((HWND)&g_window, down ? kWM_KEYDOWN : kWM_KEYUP, (WPARAM)vk, 0);
}

}  // extern "C"
