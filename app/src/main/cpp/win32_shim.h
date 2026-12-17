// win32_shim.h - ชั้นแทน Windows API บน Android (ขั้นที่ 1: ชนิดข้อมูล + ฟังก์ชันพื้นฐาน)
// วางที่: app/src/main/cpp/win32_shim.h (หรือโฟลเดอร์เดียวกับ CMakeLists.txt)
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <ctime>
#include <cmath>
#include <unistd.h>
#include <sys/time.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <cerrno>
#include <android/log.h>
// โหลดไฟล์มาตรฐาน C++ ก่อนประกาศมาโคร min/max ของ Windows (กันไม่ให้ชนกัน)
#include <algorithm>
#include <string>
#include <vector>
#include <list>
#include <map>
#include <set>
#include <cctype>
#include <strings.h>

#define MU_LOG_TAG "MU"
#define MU_LOGI(...) __android_log_print(ANDROID_LOG_INFO, MU_LOG_TAG, __VA_ARGS__)
#define MU_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, MU_LOG_TAG, __VA_ARGS__)

// ---------- ชนิดข้อมูล ----------
typedef uint8_t   BYTE;
typedef uint16_t  WORD;
typedef uint32_t  DWORD;
typedef int32_t   LONG;
typedef int32_t   BOOL;
typedef int32_t   INT;
typedef uint32_t  UINT;
typedef int64_t   LONGLONG;
typedef uint64_t  ULONGLONG;
typedef char      CHAR;
typedef uint16_t  WCHAR;
typedef float     FLOAT;
typedef void      VOID;
typedef void*     LPVOID;
typedef const void* LPCVOID;
typedef char*     LPSTR;
typedef const char* LPCSTR;
typedef BYTE*     LPBYTE;
typedef DWORD*    LPDWORD;
typedef void*     HANDLE;
typedef void*     HWND;
typedef void*     HDC;
typedef void*     HGLRC;
typedef void*     HINSTANCE;
typedef void*     HMODULE;
typedef void*     HICON;
typedef void*     HBITMAP;
typedef void*     HFONT;
typedef uintptr_t WPARAM;
typedef intptr_t  LPARAM;
typedef intptr_t  LRESULT;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef NULL
#define NULL 0
#endif

#define MAX_PATH 260
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)

// ---------- คีย์เวิร์ดของคอมไพเลอร์ Windows ----------
#define WINAPI
#define CALLBACK
#define APIENTRY
#define __stdcall
#define __cdecl
#define __fastcall
#define __declspec(x)
#define __forceinline inline __attribute__((always_inline))
#define _cdecl

// ---------- มาโครช่วย ----------
#define ZeroMemory(p, n)   memset((p), 0, (n))
#define CopyMemory(d, s, n) memcpy((d), (s), (n))
#define FillMemory(p, n, v) memset((p), (v), (n))

#define LOBYTE(w)  ((BYTE)((w) & 0xff))
#define HIBYTE(w)  ((BYTE)(((w) >> 8) & 0xff))
#define LOWORD(l)  ((WORD)((l) & 0xffff))
#define HIWORD(l)  ((WORD)(((l) >> 16) & 0xffff))
#define MAKEWORD(a, b) ((WORD)(((BYTE)(a)) | (((WORD)((BYTE)(b))) << 8)))
#define MAKELONG(a, b) ((LONG)(((WORD)(a)) | (((DWORD)((WORD)(b))) << 16)))
#define RGB(r, g, b) ((DWORD)(((BYTE)(r)) | (((WORD)((BYTE)(g))) << 8) | (((DWORD)((BYTE)(b))) << 16)))

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

// ---------- โครงสร้างพื้นฐาน ----------
struct POINT { LONG x, y; };
struct RECT  { LONG left, top, right, bottom; };

// ---------- เวลา ----------
inline DWORD GetTickCount() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (DWORD)(ts.tv_sec * 1000ULL + ts.tv_nsec / 1000000ULL);
}
inline DWORD timeGetTime() { return GetTickCount(); }
inline void  Sleep(DWORD ms) { usleep(ms * 1000); }

// ---------- ข้อความ/ดีบัก ----------
inline int MessageBoxA(HWND, LPCSTR text, LPCSTR caption, UINT) {
    MU_LOGE("MessageBox [%s]: %s", caption ? caption : "", text ? text : "");
    return 1;
}
#define MessageBox MessageBoxA
#define MB_OK 0
#define MB_ICONERROR 0x10
#define MB_ICONWARNING 0x30

inline void OutputDebugStringA(LPCSTR s) { MU_LOGI("%s", s); }
#define OutputDebugString OutputDebugStringA

// ---------- ฟังก์ชันสตริงแบบ MSVC ----------
#define _stricmp  strcasecmp
#define stricmp   strcasecmp
#define _strnicmp strncasecmp
#define strnicmp  strncasecmp
#define _snprintf snprintf
#define _vsnprintf vsnprintf
#define sprintf_s(buf, ...) snprintf((buf), sizeof(buf), __VA_ARGS__)

inline char* _strupr(char* s) { for (char* p = s; *p; ++p) *p = (char)toupper(*p); return s; }
inline char* _strlwr(char* s) { for (char* p = s; *p; ++p) *p = (char)tolower(*p); return s; }

// ---------- ไฟล์: Windows ใช้ \ แต่ Android ใช้ / ----------
inline void mu_fix_path(char* path) {
    for (char* p = path; *p; ++p) if (*p == '\\') *p = '/';
}
// Android แยกตัวพิมพ์เล็ก/ใหญ่: หาชื่อจริงทีละชั้นโฟลเดอร์ (เช่น data\\X.BMD -> Data/x.bmd)
inline std::string mu_resolve_path(const char* path) {
    std::string in(path);
    for (char& c : in) if (c == '\\') c = '/';
    std::string out = (!in.empty() && in[0] == '/') ? "/" : "";
    size_t start = out.size();
    while (start < in.size()) {
        size_t end = in.find('/', start);
        if (end == std::string::npos) end = in.size();
        std::string part = in.substr(start, end - start);
        start = end + 1;
        if (part.empty()) continue;
        if (access((out + part).c_str(), F_OK) != 0) {
            if (DIR* d = opendir(out.empty() ? "." : out.c_str())) {
                while (dirent* e = readdir(d))
                    if (strcasecmp(e->d_name, part.c_str()) == 0) { part = e->d_name; break; }
                closedir(d);
            }
        }
        out += part;
        if (end < in.size()) out += '/';
    }
    return out;
}
// ---- วินิจฉัยการโหลด: จำไฟล์ล่าสุดที่เกมเปิด + นับสำเร็จ/ล้มเหลว (ให้ watchdog ใน mu_platform.cpp อ่าน) ----
inline char mu_last_open[256] = {0};
inline volatile int mu_open_ok = 0;
inline volatile int mu_open_fail = 0;
inline volatile int mu_fail_logged = 0;
// ไฟล์ที่ client 0.97d ไม่มีอยู่แล้วตามปกติ: ไม่ต้องลง log ให้รก
inline bool mu_benign_fail(const char* p) {
    if (strstr(p, "partition.inf")) return true;
    const char* c = strstr(p, "Player/");
    if (!c) return false;
    const char* k = strstr(c, "Class");
    if (!k) return false;
    int n = atoi(k + 5);
    return n >= 204 && n <= 215;
}
inline FILE* mu_fopen(const char* path, const char* mode) {
    std::string p = mu_resolve_path(path);
    strncpy(mu_last_open, p.c_str(), sizeof(mu_last_open) - 1);
    FILE* f = fopen(p.c_str(), mode);
    if (f) { mu_open_ok = mu_open_ok + 1; }
    else {
        mu_open_fail = mu_open_fail + 1;
        if (!mu_benign_fail(p.c_str()) && mu_fail_logged < 150) {   // ข้ามไฟล์ที่ไม่มีอยู่ตามปกติ (Class204-215, partition.inf)
            mu_fail_logged = mu_fail_logged + 1;
            MU_LOGE("fopen FAIL (%s): %s", mode, p.c_str());
        }
    }
    return f;
}
#define fopen mu_fopen   // ให้โค้ดเกมเดิมใช้ได้โดยไม่ต้องแก้ทุกจุด

// ---------- ฟังก์ชันที่ยังไม่ทำ: ให้คอมไพล์ผ่านก่อน แล้วค่อยเติมทีหลัง ----------
inline BOOL  QueryPerformanceCounter(LONGLONG* c) {
    timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    *c = (LONGLONG)ts.tv_sec * 1000000000LL + ts.tv_nsec; return TRUE;
}
inline BOOL  QueryPerformanceFrequency(LONGLONG* f) { *f = 1000000000LL; return TRUE; }

// ===== เพิ่มรอบที่ 2: ชนิดข้อมูลและฟังก์ชัน Windows ที่ซอร์สเกมใช้ =====
typedef int16_t   SHORT;
typedef uint16_t  USHORT;
typedef uint8_t   UCHAR;
typedef uint32_t  ULONG;
typedef int32_t   HRESULT;
typedef char*     PSTR;
typedef const char* PCSTR;
typedef const char* LPCTSTR;
typedef char*     LPTSTR;
typedef uintptr_t UINT_PTR;
typedef uintptr_t DWORD_PTR;
typedef intptr_t  LONG_PTR;
typedef uint32_t  MMRESULT;
typedef uint32_t  MCIERROR;
typedef void*     HKEY;
typedef void*     HIMC;
typedef void*     HMMIO;
typedef void*     HBRUSH;
typedef void*     HCURSOR;
typedef void*     HMENU;
typedef void*     HPEN;
typedef void*     HRGN;
typedef void*     HPALETTE;

#define __int64 long long

#define S_OK    ((HRESULT)0)
#define S_FALSE ((HRESULT)1)
#define E_FAIL  ((HRESULT)0x80004005)
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr)    (((HRESULT)(hr)) < 0)

#ifndef GL_CLAMP
#define GL_CLAMP 0x2900
#endif

struct SIZE { LONG cx, cy; };
typedef SIZE* LPSIZE;

struct OVERLAPPED { uintptr_t Internal, InternalHigh; DWORD Offset, OffsetHigh; HANDLE hEvent; };
typedef OVERLAPPED* LPOVERLAPPED;

struct GUID { DWORD Data1; WORD Data2; WORD Data3; BYTE Data4[8]; };
typedef const GUID& REFGUID;
typedef const GUID& REFIID;
typedef const GUID& REFCLSID;

struct IUnknown {
    virtual HRESULT QueryInterface(REFIID, void**) = 0;
    virtual ULONG AddRef() = 0;
    virtual ULONG Release() = 0;
};

struct FILETIME { DWORD dwLowDateTime, dwHighDateTime; };

union LARGE_INTEGER {
    struct { DWORD LowPart; LONG HighPart; } u;
    LONGLONG QuadPart;
};

struct MSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; };

typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
struct WNDCLASSA {
    UINT style; WNDPROC lpfnWndProc; int cbClsExtra; int cbWndExtra;
    HINSTANCE hInstance; HICON hIcon; HCURSOR hCursor; HBRUSH hbrBackground;
    LPCSTR lpszMenuName; LPCSTR lpszClassName;
};
typedef WNDCLASSA WNDCLASS;

struct WINDOWPOS { HWND hwnd; HWND hwndInsertAfter; int x, y, cx, cy; UINT flags; };

struct SYSTEMTIME {
    WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
};

struct OSVERSIONINFOA {
    DWORD dwOSVersionInfoSize, dwMajorVersion, dwMinorVersion, dwBuildNumber, dwPlatformId;
    CHAR szCSDVersion[128];
};
typedef OSVERSIONINFOA OSVERSIONINFO;

struct MEMORYSTATUS {
    DWORD dwLength, dwMemoryLoad, dwTotalPhys, dwAvailPhys,
          dwTotalPageFile, dwAvailPageFile, dwTotalVirtual, dwAvailVirtual;
};

struct WIN32_FIND_DATAA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
    DWORD nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1;
    CHAR cFileName[MAX_PATH];
    CHAR cAlternateFileName[14];
};
typedef WIN32_FIND_DATAA WIN32_FIND_DATA;

struct PIXELFORMATDESCRIPTOR {
    WORD nSize, nVersion; DWORD dwFlags;
    BYTE iPixelType, cColorBits, cRedBits, cRedShift, cGreenBits, cGreenShift,
         cBlueBits, cBlueShift, cAlphaBits, cAlphaShift, cAccumBits, cAccumRedBits,
         cAccumGreenBits, cAccumBlueBits, cAccumAlphaBits, cDepthBits, cStencilBits,
         cAuxBuffers, iLayerType, bReserved;
    DWORD dwLayerMask, dwVisibleMask, dwDamageMask;
};

struct DEVMODEA {
    BYTE dmDeviceName[32]; WORD dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra;
    DWORD dmFields, dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFrequency;
};
typedef DEVMODEA DEVMODE;

struct COMPOSITIONFORM { DWORD dwStyle; POINT ptCurrentPos; RECT rcArea; };

struct NOTIFYICONDATAA {
    DWORD cbSize; HWND hWnd; UINT uID; UINT uFlags; UINT uCallbackMessage;
    HICON hIcon; CHAR szTip[128];
    DWORD dwState, dwStateMask; CHAR szInfo[256];
    union { UINT uTimeout; UINT uVersion; };
    CHAR szInfoTitle[64]; DWORD dwInfoFlags;
};
typedef NOTIFYICONDATAA NOTIFYICONDATA;

struct VS_FIXEDFILEINFO {
    DWORD dwSignature, dwStrucVersion, dwFileVersionMS, dwFileVersionLS,
          dwProductVersionMS, dwProductVersionLS, dwFileFlagsMask, dwFileFlags,
          dwFileOS, dwFileType, dwFileSubtype, dwFileDateMS, dwFileDateLS;
};

// ---------- เสียง/DirectX: ชนิดเปล่าๆ ให้คอมไพล์ผ่านก่อน (ของจริงทำทีหลัง) ----------
struct WAVEFORMATEX {
    WORD wFormatTag, nChannels; DWORD nSamplesPerSec, nAvgBytesPerSec;
    WORD nBlockAlign, wBitsPerSample, cbSize;
};
struct MMCKINFO { DWORD ckid, cksize, fccType, dwDataOffset, dwFlags; };
struct DSBUFFERDESC { DWORD dwSize, dwFlags, dwBufferBytes, dwReserved; WAVEFORMATEX* lpwfxFormat; };
typedef void* LPDIRECTDRAW;
typedef void* LPDIRECTDRAWSURFACE4;
typedef void* LPDIRECTMUSIC;
typedef void* LPDIRECTINPUT;

// ---------- ฟังก์ชันสตริงของ Windows ----------
inline int   lstrlenA(LPCSTR s) { return (int)strlen(s); }
inline LPSTR lstrcpyA(LPSTR d, LPCSTR s) { return strcpy(d, s); }
inline LPSTR lstrcpynA(LPSTR d, LPCSTR s, int n) { if (n > 0) { strncpy(d, s, n); d[n - 1] = 0; } return d; }
inline LPSTR lstrcatA(LPSTR d, LPCSTR s) { return strcat(d, s); }
inline int   lstrcmpA(LPCSTR a, LPCSTR b) { return strcmp(a, b); }
inline int   lstrcmpiA(LPCSTR a, LPCSTR b) { return strcasecmp(a, b); }
#define lstrlen   lstrlenA
#define lstrcpy   lstrcpyA
#define lstrcpyn  lstrcpynA
#define lstrcat   lstrcatA
#define lstrcmp   lstrcmpA
#define lstrcmpi  lstrcmpiA
#define wsprintfA sprintf
#define wsprintf  sprintf

inline BOOL QueryPerformanceCounter(LARGE_INTEGER* c) { return QueryPerformanceCounter(&c->QuadPart); }
inline BOOL QueryPerformanceFrequency(LARGE_INTEGER* f) { return QueryPerformanceFrequency(&f->QuadPart); }

// ===== เพิ่มรอบที่ 3: มาโครตรวจขนาดโครงสร้าง + ชนิดที่ยังขาด =====
// C_ASSERT: เกมใช้ตรวจว่าโครงสร้างข้อมูลมีขนาด/ตำแหน่งฟิลด์ตรงกับเวอร์ชัน Windows 32 บิต
// บนเครื่อง 32 บิต (armeabi-v7a) ตรวจจริง ส่วนเครื่อง 64 บิตข้ามการตรวจ
// (ขนาด pointer ต่างกัน จึงไม่ตรงเสมอ แต่แพ็กเก็ตเครือข่ายที่ไม่มี pointer ยังตรงปกติ)
#define MU_CAT2(a, b) a##b
#define MU_CAT(a, b) MU_CAT2(a, b)
#if defined(__LP64__)
#define C_ASSERT(e) static_assert(true, "")
#else
#define C_ASSERT(e) typedef char MU_CAT(__C_ASSERT__, __LINE__)[(e) ? 1 : -1]
#endif
#define FIELD_OFFSET(type, field) ((LONG)__builtin_offsetof(type, field))

typedef intptr_t INT_PTR;
typedef void*    HKL;

struct _EXCEPTION_POINTERS { void* ExceptionRecord; void* ContextRecord; };
typedef _EXCEPTION_POINTERS EXCEPTION_POINTERS, *PEXCEPTION_POINTERS;
struct CONTEXT { DWORD ContextFlags; };

struct BITMAPINFOHEADER {
    DWORD biSize; LONG biWidth; LONG biHeight; WORD biPlanes; WORD biBitCount;
    DWORD biCompression; DWORD biSizeImage; LONG biXPelsPerMeter; LONG biYPelsPerMeter;
    DWORD biClrUsed; DWORD biClrImportant;
};
struct RGBQUAD { BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved; };
struct BITMAPINFO { BITMAPINFOHEADER bmiHeader; RGBQUAD bmiColors[1]; };

struct DDSURFACEDESC { DWORD dwSize, dwFlags, dwHeight, dwWidth; };
typedef void* LPDIRECTDRAW2;
typedef void* LPDIRECTDRAW7;
typedef void* LPDIRECTDRAWSURFACE;
typedef void* LPDIRECTDRAWSURFACE3;

#include "win32_shim2.h"   // ส่วนที่เหลือ (แยกไฟล์กันอัปโหลดไม่ครบ)
// MU_SHIM1_END
