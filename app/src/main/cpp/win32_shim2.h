// win32_shim2.h - ส่วนต่อของ win32_shim.h (ถูก include จากท้ายไฟล์นั้น)
#pragma once

// ===== รอบที่ 7: ตามผลสำรวจรอบ 6 =====
#define WM_DESTROY 0x2
#define WM_CLOSE 0x10
#define WM_USER 0x400
#define WM_APP 0x8000
#define WS_VISIBLE 0x10000000
#define WS_POPUP 0x80000000
#define WS_EX_APPWINDOW 0x40000
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_RETURN 0xD
#define VK_ESCAPE 0x1B
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define ERROR_SUCCESS 0x0
#define MB_ICONEXCLAMATION 0x30
#define MB_ICONINFORMATION 0x40
#define FILE_SHARE_READ 0x1
#define FILE_ATTRIBUTE_NORMAL 0x80
#define GENERIC_READ 0x80000000
#define GENERIC_WRITE 0x40000000
#define CREATE_NEW 0x1
#define CREATE_ALWAYS 0x2
#define OPEN_EXISTING 0x3
#define OPEN_ALWAYS 0x4
#define FILE_BEGIN 0x0
#define FILE_CURRENT 0x1
#define FILE_END 0x2
#define SW_SHOW 0x5
#define OUT_DEFAULT_PRECIS 0x0
#define CLIP_DEFAULT_PRECIS 0x0
#define NONANTIALIASED_QUALITY 0x3
#define DEFAULT_PITCH 0x0
#define FF_DONTCARE 0x0
#define FW_BOLD 0x2BC
#define DS_OK 0x0
#define DSBPLAY_LOOPING 0x1
#define DSBSTATUS_PLAYING 0x1

#define MAKEINTRESOURCEA(i) ((LPSTR)(uintptr_t)(WORD)(i))
#define mmioFOURCC(a,b,c,d) ((DWORD)(BYTE)(a) | ((DWORD)(BYTE)(b) << 8) | ((DWORD)(BYTE)(c) << 16) | ((DWORD)(BYTE)(d) << 24))
typedef void* HGDIOBJ;
typedef intptr_t (*FARPROC)();

// ฟังก์ชันเปล่า: รับพารามิเตอร์แบบใดก็ได้ (ยังไม่ทำงานจริง)
#define MU_STUB(ret, name, val) template<class... A> inline ret name(A...) { return val; }
MU_STUB(BOOL, FreeLibrary, TRUE)
MU_STUB(HMODULE, LoadLibrary, nullptr)
MU_STUB(FARPROC, GetProcAddress, nullptr)
MU_STUB(HWND, FindWindow, nullptr)
MU_STUB(BOOL, SetForegroundWindow, TRUE)
MU_STUB(BOOL, IsIconic, FALSE)
MU_STUB(int, ShowCursor, 0)
MU_STUB(int, GetPrivateProfileString, 0)
MU_STUB(BOOL, WritePrivateProfileStringA, TRUE)
MU_STUB(LONG, RegOpenKeyEx, 1)
MU_STUB(LONG, RegCreateKeyEx, 1)
MU_STUB(LONG, RegQueryValueEx, 1)
MU_STUB(LONG, RegSetValueEx, 1)
MU_STUB(LONG, RegCloseKey, 0)
MU_STUB(HIMC, ImmGetContext, nullptr)
MU_STUB(BOOL, ImmReleaseContext, TRUE)
MU_STUB(BOOL, ImmGetConversionStatus, FALSE)
MU_STUB(MCIERROR, mciSendStringA, 0)
MU_STUB(int, ChoosePixelFormat, 1)
MU_STUB(LONG, ChangeDisplaySettingsA, 0)
MU_STUB(HMMIO, mmioOpen, nullptr)
MU_STUB(MMRESULT, mmioClose, 0)
MU_STUB(LONG, mmioRead, -1)
MU_STUB(MMRESULT, mmioDescend, 1)
MU_STUB(MMRESULT, mmioAscend, 1)
MU_STUB(HRESULT, DirectSoundCreate, E_FAIL)

inline BOOL DeleteObject(HGDIOBJ) { return TRUE; }
// ขนาดข้อความโดยประมาณ จนกว่าจะมีระบบฟอนต์จริง
#define GetTextExtentPoint GetTextExtentPointA
#define GetTextExtentPoint32A GetTextExtentPointA
inline size_t _mbclen(const unsigned char* p) { return (p[0] >= 0x81 && p[1]) ? 2 : 1; }  // สมมติ CP949
inline UINT GetPrivateProfileIntA(LPCSTR, LPCSTR, int def, LPCSTR) { return def; }
inline LPSTR GetCommandLine() { static char s[] = "main.exe"; return s; }
inline DWORD GetLastError() { return (DWORD)errno; }

// ---------- ไฟล์แบบ Win32 (ใช้งานได้จริง) ----------
#include <pthread.h>
// จำว่า fd ไหนเปิดผ่าน CreateFileA: add=true คือจดเพิ่ม / add=false คือลบออกแล้วคืนค่า true ถ้าเคยจดไว้
inline bool mu_track_fd(int fd, bool add) {
    static std::set<int> s;
    static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&m);
    bool r;
    if (add) { s.insert(fd); r = true; }
    else { r = s.erase(fd) > 0; }
    pthread_mutex_unlock(&m);
    return r;
}
inline HANDLE CreateFileA(LPCSTR path, DWORD access, DWORD, void*, DWORD how, DWORD, HANDLE) {
    int flags = (access & GENERIC_WRITE) ? ((access & GENERIC_READ) ? O_RDWR : O_WRONLY) : O_RDONLY;
    if (how == CREATE_NEW) flags |= O_CREAT | O_EXCL;
    if (how == CREATE_ALWAYS) flags |= O_CREAT | O_TRUNC;
    if (how == OPEN_ALWAYS) flags |= O_CREAT;
    int fd = ::open(mu_resolve_path(path).c_str(), flags, 0644);
    if (fd < 0) return INVALID_HANDLE_VALUE;
    mu_track_fd(fd, true);
    return (HANDLE)(intptr_t)fd;
}
#define CreateFile CreateFileA
inline BOOL ReadFile(HANDLE h, void* buf, DWORD n, DWORD* done, void*) {
    ssize_t r = ::read((int)(intptr_t)h, buf, n);
    if (done) *done = r > 0 ? (DWORD)r : 0;
    return r >= 0;
}
inline BOOL CloseHandle(HANDLE h) {
    // ปิดเฉพาะไฟล์ที่ CreateFileA ของเราเปิดเอง และปิดได้ครั้งเดียว
    // (เดิมปิด fd ใดๆ ก็ได้: ถ้าเกมเรียกซ้ำ fd นั้นอาจถูกระบบ Android นำไปใช้แล้ว
    //  ทำให้ fdsan สั่งฆ่าแอป)
    intptr_t fd = (intptr_t)h;
    if (fd <= 2 || !mu_track_fd((int)fd, false)) return TRUE;
    return ::close((int)fd) == 0;
}

// ---------- DirectSound เปล่าๆ (ยังไม่มีเสียง) ----------
struct IDIRECTSOUND {
    MU_STUB(HRESULT, CreateSoundBuffer, E_FAIL)
    MU_STUB(HRESULT, DuplicateSoundBuffer, E_FAIL)
    MU_STUB(HRESULT, SetCooperativeLevel, E_FAIL)
    MU_STUB(HRESULT, QueryInterface, E_FAIL)
    MU_STUB(HRESULT, GetCaps, E_FAIL)
    ULONG Release() { return 0; }
};
typedef IDIRECTSOUND* LPDIRECTSOUND;
struct IDIRECTSOUNDBUFFER {
    MU_STUB(HRESULT, Lock, E_FAIL)
    MU_STUB(HRESULT, Unlock, E_FAIL)
    MU_STUB(HRESULT, Play, E_FAIL)
    MU_STUB(HRESULT, Stop, E_FAIL)
    MU_STUB(HRESULT, SetCurrentPosition, E_FAIL)
    MU_STUB(HRESULT, GetCurrentPosition, E_FAIL)
    MU_STUB(HRESULT, SetVolume, E_FAIL)
    MU_STUB(HRESULT, SetPan, E_FAIL)
    MU_STUB(HRESULT, SetFrequency, E_FAIL)
    MU_STUB(HRESULT, GetStatus, E_FAIL)
    MU_STUB(HRESULT, SetFormat, E_FAIL)
    MU_STUB(HRESULT, Restore, E_FAIL)
    MU_STUB(HRESULT, QueryInterface, E_FAIL)
    ULONG Release() { return 0; }
};
typedef IDIRECTSOUNDBUFFER* LPDIRECTSOUNDBUFFER;
struct IDIRECTSOUND3DBUFFER {
    MU_STUB(HRESULT, QueryInterface, E_FAIL)
    MU_STUB(HRESULT, SetPosition, E_FAIL)
    MU_STUB(HRESULT, SetVelocity, E_FAIL)
    MU_STUB(HRESULT, SetMinDistance, E_FAIL)
    MU_STUB(HRESULT, SetMaxDistance, E_FAIL)
    MU_STUB(HRESULT, SetMode, E_FAIL)
    ULONG Release() { return 0; }
};
typedef IDIRECTSOUND3DBUFFER* LPDIRECTSOUND3DBUFFER;
struct IDIRECTSOUND3DLISTENER {
    MU_STUB(HRESULT, QueryInterface, E_FAIL)
    MU_STUB(HRESULT, SetPosition, E_FAIL)
    MU_STUB(HRESULT, SetOrientation, E_FAIL)
    MU_STUB(HRESULT, SetVelocity, E_FAIL)
    MU_STUB(HRESULT, SetRolloffFactor, E_FAIL)
    MU_STUB(HRESULT, SetDistanceFactor, E_FAIL)
    MU_STUB(HRESULT, SetDopplerFactor, E_FAIL)
    MU_STUB(HRESULT, CommitDeferredSettings, E_FAIL)
    MU_STUB(HRESULT, SetAllParameters, E_FAIL)
    ULONG Release() { return 0; }
};
typedef IDIRECTSOUND3DLISTENER* LPDIRECTSOUND3DLISTENER;
struct IKSPROPERTYSET {
    MU_STUB(HRESULT, QueryInterface, E_FAIL)
    MU_STUB(HRESULT, Set, E_FAIL)
    MU_STUB(HRESULT, Get, E_FAIL)
    MU_STUB(HRESULT, QuerySupport, E_FAIL)
    ULONG Release() { return 0; }
};
typedef IKSPROPERTYSET* LPKSPROPERTYSET;

// ===== รอบที่ 8: ตามผลสำรวจรอบ 7 =====
#define WS_SYSMENU 0x80000
#define WS_OVERLAPPED 0x0
#define WS_MINIMIZEBOX 0x20000
#define WS_EX_WINDOWEDGE 0x100
#define WS_CAPTION 0xC00000
#define WM_SIZE 0x5
#define WM_SETICON 0x80
#define WM_TIMER 0x113
#define WM_LBUTTONDOWN 0x201
#define WM_IME_CONTROL 0x283
#define WAVE_FORMAT_PCM 0x1
#define VK_TAB 0x9
#define SW_HIDE 0x0
#define SWP_NOSIZE 0x1
#define SPI_SETSCREENSAVETIMEOUT 0xF
#define SM_CXSCREEN 0x0
#define SM_CYSCREEN 0x1
#define SM_CXICON 0xB
#define SM_CYICON 0xC
#define SIZE_MINIMIZED 0x1
#define PFD_TYPE_RGBA 0x0
#define PFD_DOUBLEBUFFER 0x1
#define PFD_DRAW_TO_WINDOW 0x4
#define PFD_SUPPORT_OPENGL 0x20
#define MMIO_FINDCHUNK 0x10
#define IMC_SETCOMPOSITIONWINDOW 0xC
#define FW_NORMAL 0x190
#define FD_READ 0x1
#define FD_WRITE 0x2
#define FD_CLOSE 0x20
#define DSBCAPS_STATIC 0x2
#define DSBCAPS_CTRL3D 0x10
#define IDC_ARROW MAKEINTRESOURCEA(32512)
MU_STUB(LRESULT, DefWindowProc, 0)
MU_STUB(BOOL, ShowWindow, TRUE)
MU_STUB(LONG, ChangeDisplaySettings, 0)
MU_STUB(BOOL, EnumDisplaySettings, FALSE)
MU_STUB(BOOL, EnumDisplaySettingsA, FALSE)
MU_STUB(BOOL, SetPixelFormat, TRUE)
MU_STUB(HWND, SetFocus, nullptr)
MU_STUB(BOOL, IsZoomed, FALSE)
MU_STUB(BOOL, IsWindow, FALSE)
MU_STUB(HICON, LoadIconA, nullptr)
MU_STUB(HANDLE, GetCurrentThread, nullptr)
MU_STUB(BOOL, ImmSetConversionStatus, TRUE)
MU_STUB(HWND, ImmGetDefaultIMEWnd, nullptr)

inline BOOL SetRect(RECT* r, int l, int t, int rt, int b) { r->left = l; r->top = t; r->right = rt; r->bottom = b; return TRUE; }
inline char* _itoa(int v, char* out, int radix) {
    unsigned u = (radix == 10 && v < 0) ? 0u - (unsigned)v : (unsigned)v;
    char tmp[34]; int n = 0;
    do { tmp[n++] = "0123456789abcdefghijklmnopqrstuvwxyz"[u % radix]; u /= radix; } while (u);
    char* p = out;
    if (radix == 10 && v < 0) *p++ = '-';
    while (n) *p++ = tmp[--n];
    *p = 0;
    return out;
}
inline void GetLocalTime(SYSTEMTIME* st) {
    timeval tv; gettimeofday(&tv, nullptr);
    tm t; localtime_r(&tv.tv_sec, &t);
    *st = { (WORD)(t.tm_year + 1900), (WORD)(t.tm_mon + 1), (WORD)t.tm_wday, (WORD)t.tm_mday,
            (WORD)t.tm_hour, (WORD)t.tm_min, (WORD)t.tm_sec, (WORD)(tv.tv_usec / 1000) };
}
inline BOOL WriteFile(HANDLE h, const void* buf, DWORD n, DWORD* done, void*) {
    ssize_t r = ::write((int)(intptr_t)h, buf, n);
    if (done) *done = r > 0 ? (DWORD)r : 0;
    return r >= 0;
}
inline BOOL DeleteFileA(LPCSTR path) { return ::unlink(mu_resolve_path(path).c_str()) == 0; }
#define DeleteFile DeleteFileA

// ===== รอบที่ 9: ตามผลสำรวจรอบ 8 =====
#define CS_VREDRAW 0x1
#define CS_HREDRAW 0x2
#define CS_DBLCLKS 0x8
#define CS_OWNDC 0x20
#define CFS_POINT 0x2
#define BLACK_BRUSH 0x4
#define DS3D_IMMEDIATE 0x0
#define WS_EX_TOPMOST 0x8
#define WM_KEYDOWN 0x100
#define WM_KEYUP 0x101
#define WM_CHAR 0x102
#define WM_SYSKEYDOWN 0x104
#define WM_SYSKEYUP 0x105
#define WM_SETCURSOR 0x20
#define WM_WINDOWPOSCHANGING 0x46
#define WM_MOUSEMOVE 0x200
#define WM_LBUTTONUP 0x202
#define WM_LBUTTONDBLCLK 0x203
#define WM_RBUTTONDOWN 0x204
#define WM_RBUTTONUP 0x205
#define WM_MBUTTONDOWN 0x207
#define WM_MBUTTONUP 0x208
#define WM_IME_STARTCOMPOSITION 0x10D
#define WM_IME_ENDCOMPOSITION 0x10E
#define WM_IME_NOTIFY 0x282
#define WM_ACTIVATE 0x6
#define WM_ACTIVATEAPP 0x1C
#define WM_PAINT 0xF
#define WM_CREATE 0x1
#define WM_SYSCOMMAND 0x112
#define WM_COMMAND 0x111
#define WM_NCHITTEST 0x84
#define WM_MOUSEWHEEL 0x20A
#define WM_QUIT 0x12
#define WSAGETSELECTEVENT(l) LOWORD(l)
#define WSAGETSELECTERROR(l) HIWORD(l)
MU_STUB(UINT, WinExec, 31)
MU_STUB(BOOL, SystemParametersInfo, TRUE)
MU_STUB(BOOL, AdjustWindowRectEx, TRUE)
MU_STUB(HBRUSH, GetStockObject, nullptr)
MU_STUB(BOOL, UpdateWindow, TRUE)
MU_STUB(HCURSOR, LoadCursor, nullptr)
MU_STUB(BOOL, DestroyWindow, TRUE)
MU_STUB(int, ReleaseDC, 1)
MU_STUB(HWND, GetActiveWindow, nullptr)
MU_STUB(BOOL, SetWindowText, TRUE)
MU_STUB(BOOL, SetCursorPos, TRUE)
MU_STUB(BOOL, ScreenToClient, TRUE)
MU_STUB(BOOL, ClientToScreen, TRUE)
// ขนาดจอชั่วคราว จนกว่าจะส่งขนาดจริงจาก Android
inline int GetSystemMetrics(int i) { return i == SM_CXSCREEN ? 1280 : i == SM_CYSCREEN ? 720 : 32; }

#include "win32_shim3.h"
// MU_SHIM_END (บรรทัดสุดท้ายของไฟล์ ใช้ตรวจว่าอัปโหลดครบ)
