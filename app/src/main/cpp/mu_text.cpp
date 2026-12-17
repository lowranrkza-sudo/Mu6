// mu_text.cpp - ตัวหนังสือแบบ GDI: ให้ Android (MainActivity.rasterText) วาดตัวอักษร
// แล้วคัดลอกลงบิตแมป 24 บิตที่เกมขอผ่าน CreateDIBSection
#include <jni.h>
#include <pthread.h>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "gl_legacy.h"
#include "win32_shim.h"

namespace {

struct Font { int size; bool bold; };
struct Dib  { int w, h, stride; bool topDown; std::vector<BYTE> bits; };
struct Dc   { Dib* bmp = nullptr; Font* font = nullptr; DWORD color = 0xFFFFFF; };
struct Glyphs { int w = 0, h = 0; std::vector<BYTE> mask; };

std::set<void*> g_fonts, g_dibs;
std::map<HDC, Dc> g_dcs;
std::map<std::string, Glyphs> g_cache;   // ข้อความเดิมถูกวาดทุกเฟรม จึงเก็บผลไว้
Font g_defaultFont = { 13, false };

JavaVM* g_vm = nullptr;
jclass g_cls = nullptr;
jmethodID g_raster = nullptr;
pthread_key_t g_detachKey;

void detach(void*) { g_vm->DetachCurrentThread(); }

JNIEnv* env() {
    if (!g_vm) return nullptr;
    JNIEnv* e = nullptr;
    if (g_vm->GetEnv((void**)&e, JNI_VERSION_1_6) == JNI_OK) return e;
    if (g_vm->AttachCurrentThread(&e, nullptr) != JNI_OK) return nullptr;
    pthread_setspecific(g_detachKey, e);   // ถอดเธรดอัตโนมัติเมื่อเธรดจบ
    return e;
}

const Glyphs& glyphs(HDC dc, const char* text, int len) {
    Font* f = g_dcs[dc].font ? g_dcs[dc].font : &g_defaultFont;
    std::string key = std::to_string(f->size) + (f->bold ? "b:" : "n:") + std::string(text, len);
    auto it = g_cache.find(key);
    if (it != g_cache.end()) return it->second;
    if (g_cache.size() > 1024) g_cache.clear();

    Glyphs g;
    g.h = f->size;
    JNIEnv* e = env();
    if (e && g_raster && len > 0) {
        jbyteArray in = e->NewByteArray(len);
        e->SetByteArrayRegion(in, 0, len, (const jbyte*)text);
        jbyteArray out = (jbyteArray)e->CallStaticObjectMethod(g_cls, g_raster, in, f->size, (jboolean)f->bold);
        if (e->ExceptionCheck()) { e->ExceptionDescribe(); e->ExceptionClear(); out = nullptr; }
        if (out) {
            // รูปแบบ: กว้าง 2 ไบต์, สูง 2 ไบต์ แล้วตามด้วยจุดภาพ กว้าง x สูง
            BYTE head[4];
            e->GetByteArrayRegion(out, 0, 4, (jbyte*)head);
            g.w = head[0] | (head[1] << 8);
            g.h = head[2] | (head[3] << 8);
            g.mask.resize((size_t)g.w * g.h);
            if (!g.mask.empty()) e->GetByteArrayRegion(out, 4, (jsize)g.mask.size(), (jbyte*)g.mask.data());
            e->DeleteLocalRef(out);
        }
        e->DeleteLocalRef(in);
    }
    return g_cache.emplace(key, std::move(g)).first->second;
}

}  // namespace

extern "C" JNIEXPORT void JNICALL
Java_com_example_mygame_MainActivity_nativeTextInit(JNIEnv* e, jclass cls) {
    e->GetJavaVM(&g_vm);
    g_cls = (jclass)e->NewGlobalRef(cls);
    g_raster = e->GetStaticMethodID(cls, "rasterText", "([BIZ)[B");
    pthread_key_create(&g_detachKey, detach);
}

HDC CreateCompatibleDC(HDC) {
    HDC dc = (HDC) new char;
    g_dcs[dc] = Dc();
    return dc;
}

HBITMAP CreateDIBSection(HDC, const BITMAPINFO* bi, UINT, void** bits, HANDLE, DWORD) {
    Dib* d = new Dib;
    d->w = bi->bmiHeader.biWidth;
    int h = bi->bmiHeader.biHeight;
    d->topDown = h < 0;
    d->h = h < 0 ? -h : h;
    d->stride = (d->w * 3 + 3) & ~3;
    d->bits.assign((size_t)d->stride * (d->h + 4), 0);   // เผื่อท้ายบัฟเฟอร์
    if (bits) *bits = d->bits.data();
    g_dibs.insert(d);
    return (HBITMAP)d;
}

HFONT CreateFont(int height, int, int, int, int weight, DWORD, DWORD, DWORD, DWORD,
                 DWORD, DWORD, DWORD, DWORD, LPCSTR) {
    int size = height < 0 ? -height : height;
    Font* f = new Font{ size ? size : 13, weight >= 600 };
    g_fonts.insert(f);
    return (HFONT)f;
}

void* SelectObject(HDC dc, void* obj) {
    Dc& s = g_dcs[dc];
    void* old = nullptr;
    if (g_fonts.count(obj)) { old = s.font; s.font = (Font*)obj; }
    else if (g_dibs.count(obj)) { old = s.bmp; s.bmp = (Dib*)obj; }
    return old;
}

DWORD SetTextColor(HDC dc, DWORD color) { DWORD old = g_dcs[dc].color; g_dcs[dc].color = color; return old; }
DWORD SetBkColor(HDC, DWORD) { return 0; }
int SetBkMode(HDC, int) { return 0; }   // พื้นหลังโปร่งใสเสมอ

BOOL GetTextExtentPointA(HDC dc, LPCSTR text, int len, SIZE* size) {
    const Glyphs& g = glyphs(dc, text, len);
    size->cx = g.w;
    size->cy = g.h;
    return TRUE;
}

BOOL TextOut(HDC dc, int x, int y, LPCSTR text, int len) {
    const Glyphs& g = glyphs(dc, text, len);
    Dc& s = g_dcs[dc];
    Dib* d = s.bmp;
    if (!d || g.mask.empty()) return FALSE;
    for (int row = 0; row < g.h; ++row) {
        int dy = y + row;
        if (dy < 0 || dy >= d->h) continue;
        BYTE* line = d->bits.data() + (size_t)d->stride * (d->topDown ? dy : d->h - 1 - dy);
        for (int col = 0; col < g.w; ++col) {
            int dx = x + col;
            if (dx < 0 || dx >= d->w || g.mask[(size_t)row * g.w + col] < 128) continue;
            line[dx * 3 + 0] = (BYTE)(s.color >> 16);   // B
            line[dx * 3 + 1] = (BYTE)(s.color >> 8);    // G
            line[dx * 3 + 2] = (BYTE)s.color;           // R
        }
    }
    return TRUE;
}
