// mu_platform.h - ชั้นแพลตฟอร์ม Android ของจริง (แทน stub ของ Windows ใน win32_shim*.h)
// ถูก include ท้าย win32_shim3.h  ->  ต้องมาหลังชนิดข้อมูลทุกตัวใน win32_shim.h
//
// ทำอะไรบ้าง:
//   1) คิวข้อความแบบ Windows (PostMessage / PeekMessage / GetMessage / DispatchMessage)
//      เพื่อให้ WinMain + WndProcWz ของเกมทำงานตามเดิมโดยไม่ต้องเขียนลูปเกมใหม่
//   2) ตัวจับเวลา (SetTimer / KillTimer) ส่ง WM_TIMER เข้าคิว
//   3) WSAAsyncSelect จำลองด้วย poll(): ส่ง WM_ASYNCSELECTMSG (FD_READ / FD_WRITE / FD_CLOSE)
//   4) "หน้าต่าง" ปลอม 1 ใบ + EGL (OpenGL ES 2.0) บนพื้นผิวที่ Java ส่งมา
//   5) การสัมผัส -> เมาส์ (WM_MOUSEMOVE / WM_LBUTTONDOWN / WM_LBUTTONUP), ตัวอักษร -> WM_CHAR
#pragma once

// ---------- หน้าต่าง / ข้อความ ----------
WORD     RegisterClass(const WNDCLASSA* wc);
#define  RegisterClassA RegisterClass
HWND     CreateWindowEx(DWORD exStyle, LPCSTR cls, LPCSTR name, DWORD style,
                        int x, int y, int w, int h, HWND parent, void* menu,
                        HINSTANCE inst, void* param);
#define  CreateWindowExA CreateWindowEx
HDC      GetDC(HWND hwnd);

BOOL     PeekMessage(MSG* msg, HWND hwnd, UINT min, UINT max, UINT flags);
BOOL     GetMessage(MSG* msg, HWND hwnd, UINT min, UINT max);
BOOL     TranslateMessage(const MSG* msg);
LRESULT  DispatchMessage(const MSG* msg);
BOOL     PostMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
#define  PostMessageA PostMessage
LRESULT  SendMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
#define  SendMessageA SendMessage
void     PostQuitMessage(int code);

UINT_PTR SetTimer(HWND hwnd, UINT_PTR id, UINT ms, void* proc);
BOOL     KillTimer(HWND hwnd, UINT_PTR id);

// ---------- socket แบบ Winsock ----------
// (s เป็น int เพราะ SOCKET คือ int บน Android)
int      WSAAsyncSelect(int s, HWND hwnd, UINT msg, long events);

// ---------- เมาส์ / คีย์ ----------
BOOL     GetCursorPos(POINT* p);
SHORT    GetAsyncKeyState(int vk);

// ---------- ชื่อไฟล์ exe ปลอม (เกมเปิดไฟล์ main.exe ตอนเริ่ม) ----------
DWORD    GetModuleFileName(HMODULE m, LPSTR buf, DWORD n);
#define  GetModuleFileNameA GetModuleFileName

// ---------- OpenGL (WGL -> EGL) ----------
HGLRC    wglCreateContext(HDC dc);
BOOL     wglMakeCurrent(HDC dc, HGLRC rc);
BOOL     wglDeleteContext(HGLRC rc);
BOOL     SwapBuffers(HDC dc);

// ---------- ตัวหนังสือ (ดู mu_text.cpp) ----------
HDC      CreateCompatibleDC(HDC dc);
HBITMAP  CreateDIBSection(HDC dc, const BITMAPINFO* bi, UINT usage, void** bits, HANDLE section, DWORD offset);
HFONT    CreateFont(int height, int width, int escapement, int orientation, int weight,
                    DWORD italic, DWORD underline, DWORD strikeout, DWORD charset,
                    DWORD outPrecision, DWORD clipPrecision, DWORD quality, DWORD pitch, LPCSTR face);
void*    SelectObject(HDC dc, void* obj);
DWORD    SetTextColor(HDC dc, DWORD color);
DWORD    SetBkColor(HDC dc, DWORD color);
int      SetBkMode(HDC dc, int mode);
BOOL     TextOut(HDC dc, int x, int y, LPCSTR text, int len);
#define  TextOutA TextOut
BOOL     GetTextExtentPointA(HDC dc, LPCSTR text, int len, SIZE* size);
