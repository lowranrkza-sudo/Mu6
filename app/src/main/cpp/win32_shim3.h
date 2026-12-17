// win32_shim3.h - รอบที่ 11 (ถูก include จากท้าย win32_shim2.h)
#pragma once

#ifndef WM_IME_COMPOSITION
#define WM_IME_COMPOSITION (0x10F)
#endif
#ifndef WA_INACTIVE
#define WA_INACTIVE (0)
#endif
#ifndef VK_BACK
#define VK_BACK (8)
#endif
#ifndef VK_SNAPSHOT
#define VK_SNAPSHOT (0x2C)
#endif
#ifndef VK_F1
#define VK_F1 (0x70)
#endif
#ifndef VK_F2
#define VK_F2 (0x71)
#endif
#ifndef VK_F3
#define VK_F3 (0x72)
#endif
#ifndef VK_F4
#define VK_F4 (0x73)
#endif
#ifndef VK_F5
#define VK_F5 (0x74)
#endif
#ifndef VK_F6
#define VK_F6 (0x75)
#endif
#ifndef VK_F7
#define VK_F7 (0x76)
#endif
#ifndef VK_F8
#define VK_F8 (0x77)
#endif
#ifndef VK_F9
#define VK_F9 (0x78)
#endif
#ifndef VK_F10
#define VK_F10 (0x79)
#endif
#ifndef VK_F11
#define VK_F11 (0x7A)
#endif
#ifndef VK_F12
#define VK_F12 (0x7B)
#endif
#ifndef VK_SPACE
#define VK_SPACE (0x20)
#endif
#ifndef VK_HOME
#define VK_HOME (0x24)
#endif
#ifndef VK_END
#define VK_END (0x23)
#endif
#ifndef VK_INSERT
#define VK_INSERT (0x2D)
#endif
#ifndef VK_DELETE
#define VK_DELETE (0x2E)
#endif
#ifndef VK_LBUTTON
#define VK_LBUTTON (1)
#endif
#ifndef VK_RBUTTON
#define VK_RBUTTON (2)
#endif
#ifndef VK_MBUTTON
#define VK_MBUTTON (4)
#endif
#ifndef TRANSPARENT
#define TRANSPARENT (1)
#endif
#ifndef OPAQUE
#define OPAQUE (2)
#endif
#ifndef SW_RESTORE
#define SW_RESTORE (9)
#endif
#ifndef SW_MINIMIZE
#define SW_MINIMIZE (6)
#endif
#ifndef SW_MAXIMIZE
#define SW_MAXIMIZE (3)
#endif
#ifndef SW_SHOWNORMAL
#define SW_SHOWNORMAL (1)
#endif
#ifndef SWP_NOMOVE
#define SWP_NOMOVE (2)
#endif
#ifndef SWP_NOZORDER
#define SWP_NOZORDER (4)
#endif
#ifndef SWP_FRAMECHANGED
#define SWP_FRAMECHANGED (0x20)
#endif
#ifndef SWP_SHOWWINDOW
#define SWP_SHOWWINDOW (0x40)
#endif
#ifndef SPI_GETSCREENSAVETIMEOUT
#define SPI_GETSCREENSAVETIMEOUT (14)
#endif
#ifndef SPI_SETSCREENSAVERRUNNING
#define SPI_SETSCREENSAVERRUNNING (0x61)
#endif
#ifndef SPI_SCREENSAVERRUNNING
#define SPI_SCREENSAVERRUNNING (0x61)
#endif
#ifndef SM_CXSMICON
#define SM_CXSMICON (49)
#endif
#ifndef SM_CYSMICON
#define SM_CYSMICON (50)
#endif
#ifndef SIZE_MAXIMIZED
#define SIZE_MAXIMIZED (2)
#endif
#ifndef REG_OPTION_NON_VOLATILE
#define REG_OPTION_NON_VOLATILE (0)
#endif
#ifndef REG_DWORD
#define REG_DWORD (4)
#endif
#ifndef REG_SZ
#define REG_SZ (1)
#endif
#ifndef KEY_ALL_ACCESS
#define KEY_ALL_ACCESS (0xF003F)
#endif
#ifndef KEY_READ
#define KEY_READ (0x20019)
#endif
#ifndef QS_ALLINPUT
#define QS_ALLINPUT (0x4FF)
#endif
#ifndef PM_NOREMOVE
#define PM_NOREMOVE (0)
#endif
#ifndef PM_REMOVE
#define PM_REMOVE (1)
#endif
#ifndef PFD_MAIN_PLANE
#define PFD_MAIN_PLANE (0)
#endif
#ifndef NIM_ADD
#define NIM_ADD (0)
#endif
#ifndef NIM_MODIFY
#define NIM_MODIFY (1)
#endif
#ifndef NIM_DELETE
#define NIM_DELETE (2)
#endif
#ifndef NIF_MESSAGE
#define NIF_MESSAGE (1)
#endif
#ifndef NIF_ICON
#define NIF_ICON (2)
#endif
#ifndef NIF_TIP
#define NIF_TIP (4)
#endif
#ifndef NIF_INFO
#define NIF_INFO (0x10)
#endif
#ifndef NIIF_INFO
#define NIIF_INFO (1)
#endif
#ifndef MOD_ALT
#define MOD_ALT (1)
#endif
#ifndef MOD_CONTROL
#define MOD_CONTROL (2)
#endif
#ifndef MMIO_READ
#define MMIO_READ (0)
#endif
#ifndef MMIO_ALLOCBUF
#define MMIO_ALLOCBUF (0x10000)
#endif
#ifndef MMIO_FINDRIFF
#define MMIO_FINDRIFF (0x20)
#endif
#ifndef MB_ICONSTOP
#define MB_ICONSTOP (0x10)
#endif
#ifndef MB_YESNO
#define MB_YESNO (4)
#endif
#ifndef IDYES
#define IDYES (6)
#endif
#ifndef LR_DEFAULTCOLOR
#define LR_DEFAULTCOLOR (0)
#endif
#ifndef IMAGE_ICON
#define IMAGE_ICON (1)
#endif
#ifndef ICON_SMALL
#define ICON_SMALL (0)
#endif
#ifndef ICON_BIG
#define ICON_BIG (1)
#endif
#ifndef IMN_SETCONVERSIONMODE
#define IMN_SETCONVERSIONMODE (6)
#endif
#ifndef IMN_SETSENTENCEMODE
#define IMN_SETSENTENCEMODE (7)
#endif
#ifndef IME_SMODE_NONE
#define IME_SMODE_NONE (0)
#endif
#ifndef IME_CMODE_ALPHANUMERIC
#define IME_CMODE_ALPHANUMERIC (0)
#endif
#ifndef IME_CMODE_NATIVE
#define IME_CMODE_NATIVE (1)
#endif
#ifndef GWL_STYLE
#define GWL_STYLE (-16)
#endif
#ifndef GWL_EXSTYLE
#define GWL_EXSTYLE (-20)
#endif
#ifndef GWL_WNDPROC
#define GWL_WNDPROC (-4)
#endif
#ifndef CW_USEDEFAULT
#define CW_USEDEFAULT (0x80000000)
#endif
#ifndef CDS_FULLSCREEN
#define CDS_FULLSCREEN (4)
#endif
#ifndef DM_BITSPERPEL
#define DM_BITSPERPEL (0x40000)
#endif
#ifndef DM_PELSWIDTH
#define DM_PELSWIDTH (0x80000)
#endif
#ifndef DM_PELSHEIGHT
#define DM_PELSHEIGHT (0x100000)
#endif
#ifndef DM_DISPLAYFREQUENCY
#define DM_DISPLAYFREQUENCY (0x400000)
#endif
#ifndef DISP_CHANGE_SUCCESSFUL
#define DISP_CHANGE_SUCCESSFUL (0)
#endif
#ifndef ENUM_CURRENT_SETTINGS
#define ENUM_CURRENT_SETTINGS (-1)
#endif
#ifndef ANSI_CHARSET
#define ANSI_CHARSET (0)
#endif
#ifndef DEFAULT_CHARSET
#define DEFAULT_CHARSET (1)
#endif
#ifndef HANGEUL_CHARSET
#define HANGEUL_CHARSET (129)
#endif
#ifndef DSBCAPS_PRIMARYBUFFER
#define DSBCAPS_PRIMARYBUFFER (1)
#endif
#ifndef DSBCAPS_CTRLFREQUENCY
#define DSBCAPS_CTRLFREQUENCY (0x20)
#endif
#ifndef DSBCAPS_CTRLPAN
#define DSBCAPS_CTRLPAN (0x40)
#endif
#ifndef DSBCAPS_CTRLVOLUME
#define DSBCAPS_CTRLVOLUME (0x80)
#endif
#ifndef DSSCL_NORMAL
#define DSSCL_NORMAL (1)
#endif
#ifndef DSSCL_PRIORITY
#define DSSCL_PRIORITY (2)
#endif
#ifndef DSERR_BUFFERLOST
#define DSERR_BUFFERLOST (0x88780096)
#endif
#ifndef DSBLOCK_ENTIREBUFFER
#define DSBLOCK_ENTIREBUFFER (2)
#endif
#ifndef DS3DMODE_NORMAL
#define DS3DMODE_NORMAL (0)
#endif
#ifndef DS3DMODE_DISABLE
#define DS3DMODE_DISABLE (2)
#endif

#define HWND_NOTOPMOST ((HWND)(intptr_t)-2)
#define HWND_TOPMOST ((HWND)(intptr_t)-1)
#define HKEY_CURRENT_USER ((HKEY)(uintptr_t)0x80000001u)
#define HKEY_LOCAL_MACHINE ((HKEY)(uintptr_t)0x80000002u)
#define IDI_APPLICATION MAKEINTRESOURCEA(32512)

struct WAVEFORMAT { WORD wFormatTag, nChannels; DWORD nSamplesPerSec, nAvgBytesPerSec; WORD nBlockAlign; };
struct PCMWAVEFORMAT { WAVEFORMAT wf; WORD wBitsPerSample; };
struct PALETTEENTRY { BYTE peRed, peGreen, peBlue, peFlags; };
inline const GUID IID_IDirectSound3DBuffer = {};
inline const GUID IID_IDirectSound3DListener = {};
inline const GUID IID_IKsPropertySet = {};

// หน้าต่างหลักของเกม (Android มีหน้าต่างเดียว)
inline HWND mu_mainWindow = nullptr;
inline HWND GetForegroundWindow() { return mu_mainWindow; }

MU_STUB(BOOL, VerQueryValue, FALSE)
MU_STUB(BOOL, GetFileVersionInfoA, FALSE)
MU_STUB(BOOL, GetFileVersionInfo, FALSE)
MU_STUB(DWORD, GetFileVersionInfoSizeA, 0)
MU_STUB(DWORD, GetFileVersionInfoSize, 0)
MU_STUB(BOOL, UnregisterHotKey, TRUE)
MU_STUB(BOOL, RegisterHotKey, TRUE)
MU_STUB(UINT, RegisterWindowMessageA, 0xC000)
MU_STUB(UINT, RegisterWindowMessage, 0xC000)
MU_STUB(HICON, LoadIcon, nullptr)
MU_STUB(HCURSOR, LoadCursorA, nullptr)
MU_STUB(HANDLE, LoadImage, nullptr)
MU_STUB(BOOL, IsWindowVisible, TRUE)
MU_STUB(BOOL, Shell_NotifyIcon, FALSE)
MU_STUB(BOOL, Shell_NotifyIconA, FALSE)
MU_STUB(BOOL, DestroyIcon, TRUE)
MU_STUB(BOOL, DeleteDC, TRUE)
MU_STUB(BOOL, BitBlt, TRUE)
MU_STUB(int, FillRect, 1)
MU_STUB(int, DrawText, 0)
MU_STUB(BOOL, GetClientRect, FALSE)
MU_STUB(BOOL, GetWindowRect, FALSE)
MU_STUB(BOOL, SetWindowPos, TRUE)
MU_STUB(LONG, GetWindowLong, 0)
MU_STUB(LONG, SetWindowLong, 0)
MU_STUB(BOOL, ClipCursor, TRUE)
MU_STUB(SHORT, GetKeyState, 0)
MU_STUB(DWORD, MsgWaitForMultipleObjects, 0)
MU_STUB(LONG, ImmGetCompositionString, 0)
MU_STUB(BOOL, ImmSetCompositionWindow, TRUE)
MU_STUB(BOOL, ImmGetOpenStatus, FALSE)
MU_STUB(BOOL, ImmSetOpenStatus, TRUE)
MU_STUB(HIMC, ImmAssociateContext, nullptr)
MU_STUB(BOOL, ImmSetCompositionFontA, TRUE)
MU_STUB(HMODULE, GetModuleHandle, nullptr)
MU_STUB(HANDLE, CreateMutex, nullptr)
MU_STUB(void, ExitProcess, )
MU_STUB(LRESULT, CallWindowProc, 0)

// ===== รอบที่ 12 =====
#include <fnmatch.h>
#define BI_RGB 0
#define DIB_RGB_COLORS 0
#define DSBCAPS_LOCHARDWARE 0x4
#define FILE_SHARE_WRITE 0x2
#define FOURCC_RIFF mmioFOURCC('R','I','F','F')
MU_STUB(HRESULT, CoInitialize, S_OK)
MU_STUB(int, DescribePixelFormat, 1)
MU_STUB(HMODULE, GetModuleHandleA, nullptr)
MU_STUB(HANDLE, LoadImageA, nullptr)
MU_STUB(LONG, SetWindowLongA, 0)
inline int GetWindowTextA(HWND, LPSTR buf, int n) { if (buf && n > 0) buf[0] = 0; return 0; }

inline BOOL CopyFile(LPCSTR from, LPCSTR to, BOOL failIfExists) {
    std::string dst = mu_resolve_path(to);
    if (failIfExists && ::access(dst.c_str(), F_OK) == 0) return FALSE;
    FILE* in = mu_fopen(from, "rb");
    if (!in) return FALSE;
    FILE* out = mu_fopen(to, "wb");
    if (!out) { fclose(in); return FALSE; }
    char buf[4096]; size_t n; BOOL ok = TRUE;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0)
        if (fwrite(buf, 1, n, out) != n) { ok = FALSE; break; }
    fclose(in);
    if (fclose(out) != 0) ok = FALSE;
    return ok;
}
inline DWORD GetFileSize(HANDLE h, DWORD* high) {
    struct stat st;
    if (fstat((int)(intptr_t)h, &st) != 0) return 0xFFFFFFFFu;
    if (high) *high = (DWORD)((uint64_t)st.st_size >> 32);
    return (DWORD)st.st_size;
}
inline DWORD GetCurrentDirectory(DWORD n, LPSTR buf) { return getcwd(buf, n) ? (DWORD)strlen(buf) : 0; }
inline DWORD GetFullPathNameA(LPCSTR path, DWORD n, LPSTR buf, LPSTR* filePart) {
    std::string p = mu_resolve_path(path);
    char cwd[1024];
    if (!p.empty() && p[0] != '/' && getcwd(cwd, sizeof(cwd))) p = std::string(cwd) + "/" + p;
    if (p.size() + 1 > n) return (DWORD)p.size() + 1;
    memcpy(buf, p.c_str(), p.size() + 1);
    if (filePart) { char* slash = strrchr(buf, '/'); *filePart = slash ? slash + 1 : buf; }
    return (DWORD)p.size();
}

// ค้นหาไฟล์แบบ Win32 เช่น "Data\\*.bmd"
struct mu_find { DIR* dir; std::string pattern; };
inline BOOL FindNextFile(HANDLE h, WIN32_FIND_DATAA* out) {
    mu_find* f = (mu_find*)h;
    while (dirent* e = readdir(f->dir)) {
        if (fnmatch(f->pattern.c_str(), e->d_name, FNM_CASEFOLD) != 0) continue;
        memset(out, 0, sizeof(*out));
        strncpy(out->cFileName, e->d_name, MAX_PATH - 1);
        out->dwFileAttributes = e->d_type == DT_DIR ? 0x10 : FILE_ATTRIBUTE_NORMAL;
        return TRUE;
    }
    return FALSE;
}
inline BOOL FindClose(HANDLE h) {
    if (h == INVALID_HANDLE_VALUE || !h) return FALSE;
    mu_find* f = (mu_find*)h;
    closedir(f->dir);
    delete f;
    return TRUE;
}
inline HANDLE FindFirstFile(LPCSTR path, WIN32_FIND_DATAA* out) {
    std::string p = mu_resolve_path(path);
    size_t slash = p.rfind('/');
    std::string dir = slash == std::string::npos ? "." : p.substr(0, slash + 1);
    std::string pat = slash == std::string::npos ? p : p.substr(slash + 1);
    if (pat == "*.*") pat = "*";
    DIR* d = opendir(dir.c_str());
    if (!d) return INVALID_HANDLE_VALUE;
    mu_find* f = new mu_find{d, pat};
    if (!FindNextFile((HANDLE)f, out)) { FindClose((HANDLE)f); return INVALID_HANDLE_VALUE; }
    return (HANDLE)f;
}
#include "mu_platform.h"   // ชั้นแพลตฟอร์มจริง (แทน stub ที่ลบออกด้านบน)
// MU_SHIM3_R12
