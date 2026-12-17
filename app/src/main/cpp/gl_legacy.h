// gl_legacy.h - จำลอง OpenGL แบบเก่า (glBegin/glEnd, glMatrixMode ฯลฯ) บน OpenGL ES 2.0
// วางที่: app/src/main/cpp/gl_legacy.h
// หมายเหตุ: ต้อง #include ไฟล์นี้ "ก่อน" win32_shim.h เสมอ
#pragma once

#include <GLES2/gl2.h>
#include <android/log.h>
#include <vector>
#include <unordered_map>
#include <cmath>
#include <cstring>
#include <time.h>

// ---------- ค่าคงที่ที่ OpenGL เก่ามี แต่ ES2 ไม่มี ----------
#define GL_MODELVIEW   0x1700
#define GL_PROJECTION  0x1701
#define GL_TEXTURE     0x1702
#define GL_QUADS       0x0007
#define GL_QUAD_STRIP  0x0008
#define GL_POLYGON     0x0009
#define GL_ALPHA_TEST  0x0BC0
#define GL_SMOOTH      0x1D01
#define GL_FLAT        0x1D00
#define GL_TEXTURE_ENV 0x2300
#define GL_TEXTURE_ENV_MODE 0x2200
#define GL_MODULATE    0x2100
#define GL_FILL        0x1B02
#define GL_FOG         0x0B60
#define GL_FOG_DENSITY 0x0B62
#define GL_FOG_START   0x0B63
#define GL_FOG_END     0x0B64
#define GL_FOG_MODE    0x0B65
#define GL_FOG_COLOR   0x0B66
#define GL_LINE        0x1B01
#define GL_FRONT_AND_BACK 0x0408

namespace mu_gl {

struct State {
    float mv[32][16]; int mvTop;
    float pr[32][16]; int prTop;
    float tm[16];
    float tmS[8][16]; int tmTop = 0;     // กองเมทริกซ์พื้นผิว (glPush/PopMatrix ตอน mode = GL_TEXTURE)
    GLenum mode;
    float color[4];
    float uv[2];
    GLenum prim;
    bool inBegin;
    std::vector<float> verts;   // 9 ค่าต่อจุด: x y z r g b a u v
    bool tex2d, alphaTest;
    float alphaRef;
    GLuint prog;
    GLint locMVP, locUseTex, locAlphaOn, locAlphaRef, locTex, locEnv, locAlphaFn, locTM;
    int envMode;            // 0=MODULATE 1=REPLACE 2=DECAL 3=ADD
    int alphaFn;            // 0=GREATER 1=GEQUAL 2=LESS 3=LEQUAL 9=ผ่านทั้งหมด
    GLuint curTex;

    State() {
        mvTop = prTop = 0;
        ident(mv[0]); ident(pr[0]); ident(tm);
        mode = GL_MODELVIEW;
        color[0] = color[1] = color[2] = color[3] = 1.0f;
        uv[0] = uv[1] = 0.0f;
        prim = GL_TRIANGLES;
        inBegin = false;
        tex2d = alphaTest = false;
        alphaRef = 0.0f;
        prog = 0;
        locMVP = locUseTex = locAlphaOn = locAlphaRef = locTex = locEnv = locAlphaFn = locTM = -1;
        envMode = 0; alphaFn = 0; curTex = 0;
    }
    static void ident(float* m) {
        memset(m, 0, 16 * sizeof(float));
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    }
};

inline State& S() { static State s; return s; }

// ---------- ตัวนับไว้ดูใน log ว่าเกมวาดอะไรอยู่ ----------
struct Stats { long draws, textured, uploads, uploadErrors; time_t last; };
inline Stats& stats() { static Stats st = {0, 0, 0, 0, 0}; return st; }
inline void report() {
    Stats& st = stats();
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    if (ts.tv_sec - st.last < 3) return;
    st.last = ts.tv_sec;
    GLint vp[4] = {0, 0, 0, 0};
    glGetIntegerv(GL_VIEWPORT, vp);
    __android_log_print(ANDROID_LOG_INFO, "MU",
        "GL stat: draws=%ld textured=%ld uploads=%ld uploadErrors=%ld viewport=%d,%d,%d,%d err=0x%x",
        st.draws, st.textured, st.uploads, st.uploadErrors, vp[0], vp[1], vp[2], vp[3], glGetError());
    st.draws = st.textured = 0;
}

// out = a * b (เมทริกซ์ 4x4 แบบ column-major)
inline void mul(float* out, const float* a, const float* b) {
    float r[16];
    for (int c = 0; c < 4; c++)
        for (int row = 0; row < 4; row++) {
            float sum = 0;
            for (int k = 0; k < 4; k++) sum += a[k * 4 + row] * b[c * 4 + k];
            r[c * 4 + row] = sum;
        }
    memcpy(out, r, sizeof(r));
}

inline float* cur() {
    State& s = S();
    if (s.mode == GL_PROJECTION) return s.pr[s.prTop];
    if (s.mode == GL_TEXTURE) return s.tm;
    return s.mv[s.mvTop];
}

inline void mulCur(const float* m) { float* c = cur(); mul(c, c, m); }

inline GLuint compile(GLenum type, const char* src) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(sh, 512, nullptr, log);
        __android_log_print(ANDROID_LOG_ERROR, "MU", "shader error: %s", log);
    }
    return sh;
}

inline void ensureProgram() {
    State& s = S();
    if (s.prog) return;
    const char* vs =
        "attribute vec3 aPos;\n"
        "attribute vec4 aColor;\n"
        "attribute vec2 aUV;\n"
        "uniform mat4 uMVP;\n"
        "uniform mat4 uTM;\n"
        "varying vec4 vColor;\n"
        "varying vec2 vUV;\n"
        "void main() {\n"
        "  vColor = aColor;\n"
        "  vUV = (uTM * vec4(aUV, 0.0, 1.0)).xy;\n"
        "  gl_Position = uMVP * vec4(aPos, 1.0);\n"
        "  gl_PointSize = 1.0;\n"
        "}\n";
    const char* fs =
        "precision mediump float;\n"
        "varying vec4 vColor;\n"
        "varying vec2 vUV;\n"
        "uniform sampler2D uTex;\n"
        "uniform float uUseTex;\n"
        "uniform float uAlphaOn;\n"
        "uniform float uAlphaRef;\n"
        "uniform float uEnv;\n"
        "uniform float uAlphaFn;\n"
        "void main() {\n"
        "  vec4 c = vColor;\n"
        "  if (uUseTex > 0.5) {\n"
        "    vec4 t = texture2D(uTex, vUV);\n"
        "    if (uEnv < 0.5) c *= t;\n"
        "    else if (uEnv < 1.5) c = t;\n"
        "    else if (uEnv < 2.5) c = vec4(mix(c.rgb, t.rgb, t.a), c.a);\n"
        "    else c = vec4(c.rgb + t.rgb, c.a * t.a);\n"
        "  }\n"
        "  if (uAlphaOn > 0.5) {\n"
        "    if (uAlphaFn < 0.5) { if (c.a <= uAlphaRef) discard; }\n"
        "    else if (uAlphaFn < 1.5) { if (c.a < uAlphaRef) discard; }\n"
        "    else if (uAlphaFn < 2.5) { if (c.a >= uAlphaRef) discard; }\n"
        "    else if (uAlphaFn < 3.5) { if (c.a > uAlphaRef) discard; }\n"
        "  }\n"
        "  gl_FragColor = c;\n"
        "}\n";
    GLuint v = compile(GL_VERTEX_SHADER, vs);
    GLuint f = compile(GL_FRAGMENT_SHADER, fs);
    s.prog = glCreateProgram();
    glAttachShader(s.prog, v);
    glAttachShader(s.prog, f);
    glBindAttribLocation(s.prog, 0, "aPos");
    glBindAttribLocation(s.prog, 1, "aColor");
    glBindAttribLocation(s.prog, 2, "aUV");
    glLinkProgram(s.prog);
    s.locMVP      = glGetUniformLocation(s.prog, "uMVP");
    s.locUseTex   = glGetUniformLocation(s.prog, "uUseTex");
    s.locAlphaOn  = glGetUniformLocation(s.prog, "uAlphaOn");
    s.locAlphaRef = glGetUniformLocation(s.prog, "uAlphaRef");
    s.locTex      = glGetUniformLocation(s.prog, "uTex");
    s.locEnv      = glGetUniformLocation(s.prog, "uEnv");
    s.locAlphaFn  = glGetUniformLocation(s.prog, "uAlphaFn");
    s.locTM       = glGetUniformLocation(s.prog, "uTM");
}

inline void pushVert(float x, float y, float z) {
    State& s = S();
    s.verts.push_back(x); s.verts.push_back(y); s.verts.push_back(z);
    s.verts.push_back(s.color[0]); s.verts.push_back(s.color[1]);
    s.verts.push_back(s.color[2]); s.verts.push_back(s.color[3]);
    s.verts.push_back(s.uv[0]); s.verts.push_back(s.uv[1]);
}

// ---------- พื้นผิว: ES2 เข้มกว่า OpenGL เก่า ----------
// - พื้นผิวขนาดไม่เป็นเลขยกกำลัง 2 ใช้ REPEAT/mipmap ไม่ได้ (ไม่งั้นกลายเป็นสีดำ เอฟเฟกต์แบบบวกสีจึงหายไป)
// - ตัวกรอง mipmap โดยไม่มี mipmap ก็ทำให้พื้นผิวใช้ไม่ได้เช่นกัน
struct TexInfo { bool npot = false, minSet = false; GLint minF = GL_LINEAR; };
inline std::unordered_map<GLuint, TexInfo>& texTable() { static std::unordered_map<GLuint, TexInfo> t; return t; }
inline TexInfo& tinfo(GLuint id) { return texTable()[id]; }
inline GLint collapseMin(GLint f) {
    if (f == 0x2700 || f == 0x2702) return GL_NEAREST;     // *_MIPMAP_NEAREST/LINEAR ของ NEAREST
    if (f == 0x2701 || f == 0x2703) return GL_LINEAR;
    return f;
}
inline bool isPot(int v) { return v > 0 && (v & (v - 1)) == 0; }
inline void fixTexture(int w, int h) {
    TexInfo& ti = tinfo(S().curTex);
    ti.npot = !(isPot(w) && isPot(h));
    if (ti.npot) {
        ::glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        ::glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        static int logged = 0;
        if (logged++ < 10) __android_log_print(ANDROID_LOG_INFO, "MU", "texture %dx%d ไม่ใช่เลขยกกำลัง 2: ใช้ CLAMP_TO_EDGE", w, h);
    }
    ::glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, collapseMin(ti.minSet ? ti.minF : GL_LINEAR));
}

// เรียกเมื่อ GL context ถูกสร้างใหม่ (shader เดิมใช้ไม่ได้แล้ว)
inline void contextLost() { S().prog = 0; texTable().clear(); S().curTex = 0; }

}  // namespace mu_gl

// ---------- glBegin / glEnd ----------
inline void glBegin(GLenum mode) {
    mu_gl::State& s = mu_gl::S();
    s.prim = mode;
    s.inBegin = true;
    s.verts.clear();
}

inline void glEnd() {
    using namespace mu_gl;
    State& s = S();
    if (!s.inBegin) return;
    s.inBegin = false;
    int n = (int)(s.verts.size() / 9);
    if (n == 0) return;
    ensureProgram();

    std::vector<float> tmp;
    const float* data = s.verts.data();
    GLenum mode = s.prim;
    int count = n;

    if (s.prim == GL_QUADS) {
        int quads = n / 4;
        tmp.reserve(quads * 6 * 9);
        for (int q = 0; q < quads; q++) {
            const float* v = s.verts.data() + q * 4 * 9;
            const int order[6] = {0, 1, 2, 0, 2, 3};
            for (int i = 0; i < 6; i++)
                tmp.insert(tmp.end(), v + order[i] * 9, v + order[i] * 9 + 9);
        }
        data = tmp.data();
        mode = GL_TRIANGLES;
        count = quads * 6;
    } else if (s.prim == GL_QUAD_STRIP) {
        mode = GL_TRIANGLE_STRIP;
    } else if (s.prim == GL_POLYGON) {
        mode = GL_TRIANGLE_FAN;
    }
    if (count <= 0) return;

    float mvp[16];
    mul(mvp, s.pr[s.prTop], s.mv[s.mvTop]);

    glUseProgram(s.prog);
    glUniformMatrix4fv(s.locMVP, 1, GL_FALSE, mvp);
    glUniform1f(s.locUseTex, s.tex2d ? 1.0f : 0.0f);
    glUniform1f(s.locAlphaOn, s.alphaTest ? 1.0f : 0.0f);
    glUniform1f(s.locAlphaRef, s.alphaRef);
    glUniform1i(s.locTex, 0);
    glUniform1f(s.locEnv, (float)s.envMode);
    glUniform1f(s.locAlphaFn, (float)s.alphaFn);
    glUniformMatrix4fv(s.locTM, 1, GL_FALSE, s.tm);

    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 9 * sizeof(float), data);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 9 * sizeof(float), data + 3);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 9 * sizeof(float), data + 7);
    glDrawArrays(mode, 0, count);
    stats().draws++;
    if (s.tex2d) stats().textured++;
    report();
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
}

// ---------- ส่งจุด สี พิกัดพื้นผิว ----------
inline void glVertex2f(GLfloat x, GLfloat y) { mu_gl::pushVert(x, y, 0.0f); }
inline void glVertex3f(GLfloat x, GLfloat y, GLfloat z) { mu_gl::pushVert(x, y, z); }
inline void glVertex2i(GLint x, GLint y) { mu_gl::pushVert((float)x, (float)y, 0.0f); }
inline void glVertex3i(GLint x, GLint y, GLint z) { mu_gl::pushVert((float)x, (float)y, (float)z); }
inline void glVertex2fv(const GLfloat* v) { mu_gl::pushVert(v[0], v[1], 0.0f); }
inline void glVertex3fv(const GLfloat* v) { mu_gl::pushVert(v[0], v[1], v[2]); }

inline void glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) {
    float* c = mu_gl::S().color; c[0] = r; c[1] = g; c[2] = b; c[3] = a;
}
inline void glColor3f(GLfloat r, GLfloat g, GLfloat b) { glColor4f(r, g, b, 1.0f); }
inline void glColor3fv(const GLfloat* v) { glColor4f(v[0], v[1], v[2], 1.0f); }
inline void glColor4fv(const GLfloat* v) { glColor4f(v[0], v[1], v[2], v[3]); }
inline void glColor4ub(GLubyte r, GLubyte g, GLubyte b, GLubyte a) {
    glColor4f(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
}
inline void glColor3ub(GLubyte r, GLubyte g, GLubyte b) { glColor4ub(r, g, b, 255); }
inline void glColor3ubv(const GLubyte* v) { glColor4ub(v[0], v[1], v[2], 255); }
inline void glColor4ubv(const GLubyte* v) { glColor4ub(v[0], v[1], v[2], v[3]); }

inline void glTexCoord2f(GLfloat u, GLfloat v) {
    float* t = mu_gl::S().uv; t[0] = u; t[1] = v;
}
inline void glTexCoord2fv(const GLfloat* v) { glTexCoord2f(v[0], v[1]); }

// ---------- เมทริกซ์ ----------
inline void glMatrixMode(GLenum m) { mu_gl::S().mode = m; }
inline void glLoadIdentity() { mu_gl::State::ident(mu_gl::cur()); }
inline void glLoadMatrixf(const GLfloat* m) { memcpy(mu_gl::cur(), m, 16 * sizeof(float)); }
inline void glMultMatrixf(const GLfloat* m) { mu_gl::mulCur(m); }

inline void glPushMatrix() {
    mu_gl::State& s = mu_gl::S();
    if (s.mode == GL_PROJECTION) {
        if (s.prTop < 31) { memcpy(s.pr[s.prTop + 1], s.pr[s.prTop], 64); s.prTop++; }
    } else if (s.mode == GL_MODELVIEW) {
        if (s.mvTop < 31) { memcpy(s.mv[s.mvTop + 1], s.mv[s.mvTop], 64); s.mvTop++; }
    } else if (s.mode == GL_TEXTURE) {
        if (s.tmTop < 8) memcpy(s.tmS[s.tmTop++], s.tm, 64);
    }
}
inline void glPopMatrix() {
    mu_gl::State& s = mu_gl::S();
    if (s.mode == GL_PROJECTION) { if (s.prTop > 0) s.prTop--; }
    else if (s.mode == GL_MODELVIEW) { if (s.mvTop > 0) s.mvTop--; }
    else if (s.mode == GL_TEXTURE) { if (s.tmTop > 0) memcpy(s.tm, s.tmS[--s.tmTop], 64); }
}

inline void glTranslatef(GLfloat x, GLfloat y, GLfloat z) {
    float m[16]; mu_gl::State::ident(m);
    m[12] = x; m[13] = y; m[14] = z;
    mu_gl::mulCur(m);
}
inline void glScalef(GLfloat x, GLfloat y, GLfloat z) {
    float m[16]; mu_gl::State::ident(m);
    m[0] = x; m[5] = y; m[10] = z;
    mu_gl::mulCur(m);
}
inline void glRotatef(GLfloat angle, GLfloat x, GLfloat y, GLfloat z) {
    float len = sqrtf(x * x + y * y + z * z);
    if (len < 1e-6f) return;
    x /= len; y /= len; z /= len;
    float a = angle * 3.14159265f / 180.0f;
    float c = cosf(a), s = sinf(a), t = 1.0f - c;
    float m[16]; mu_gl::State::ident(m);
    m[0] = x * x * t + c;      m[4] = x * y * t - z * s;  m[8]  = x * z * t + y * s;
    m[1] = y * x * t + z * s;  m[5] = y * y * t + c;      m[9]  = y * z * t - x * s;
    m[2] = x * z * t - y * s;  m[6] = y * z * t + x * s;  m[10] = z * z * t + c;
    mu_gl::mulCur(m);
}

inline void glOrtho(double l, double r, double b, double t, double n, double f) {
    float m[16]; mu_gl::State::ident(m);
    m[0] = (float)(2.0 / (r - l));
    m[5] = (float)(2.0 / (t - b));
    m[10] = (float)(-2.0 / (f - n));
    m[12] = (float)(-(r + l) / (r - l));
    m[13] = (float)(-(t + b) / (t - b));
    m[14] = (float)(-(f + n) / (f - n));
    mu_gl::mulCur(m);
}
inline void gluOrtho2D(double l, double r, double b, double t) { glOrtho(l, r, b, t, -1.0, 1.0); }

inline void glFrustum(double l, double r, double b, double t, double n, double f) {
    float m[16]; memset(m, 0, sizeof(m));
    m[0] = (float)(2.0 * n / (r - l));
    m[5] = (float)(2.0 * n / (t - b));
    m[8] = (float)((r + l) / (r - l));
    m[9] = (float)((t + b) / (t - b));
    m[10] = (float)(-(f + n) / (f - n));
    m[11] = -1.0f;
    m[14] = (float)(-2.0 * f * n / (f - n));
    mu_gl::mulCur(m);
}
inline void gluPerspective(double fovy, double aspect, double zNear, double zFar) {
    double t = zNear * tan(fovy * 3.14159265358979 / 360.0);
    double r = t * aspect;
    glFrustum(-r, r, -t, t, zNear, zFar);
}

// ---------- ฟังก์ชันที่ ES2 ไม่มี: ทำให้ทำงานได้หรือทำเป็นเงียบๆ ----------
inline void glAlphaFunc(GLenum fn, GLfloat ref) {
    mu_gl::State& s = mu_gl::S();
    s.alphaRef = ref;
    s.alphaFn = fn == 0x0204 ? 0 : fn == 0x0206 ? 1 : fn == 0x0201 ? 2 : fn == 0x0203 ? 3 : 9;
}
inline void glShadeModel(GLenum) {}
inline void glTexEnvi(GLenum, GLenum pname, GLint v) {
    if (pname != GL_TEXTURE_ENV_MODE) return;
    mu_gl::S().envMode = v == 0x1E01 ? 1 : v == 0x2101 ? 2 : v == 0x0104 ? 3 : 0;   // REPLACE / DECAL / ADD / อื่นๆ = MODULATE
}
inline void glTexEnvf(GLenum t, GLenum pname, GLfloat v) { glTexEnvi(t, pname, (GLint)v); }
inline void glPolygonMode(GLenum, GLenum) {}
inline void glFogi(GLenum, GLint) {}
inline void glFogf(GLenum, GLfloat) {}
inline void glFogfv(GLenum, const GLfloat*) {}

inline void mu_glEnable(GLenum cap) {
    mu_gl::State& s = mu_gl::S();
    if (cap == GL_TEXTURE_2D) { s.tex2d = true; return; }
    if (cap == GL_ALPHA_TEST) { s.alphaTest = true; return; }
    if (cap == GL_BLEND || cap == GL_DEPTH_TEST || cap == GL_CULL_FACE ||
        cap == GL_SCISSOR_TEST || cap == GL_STENCIL_TEST || cap == GL_DITHER ||
        cap == GL_POLYGON_OFFSET_FILL)
        ::glEnable(cap);
    // อย่างอื่น (แสง, หมอก ฯลฯ) ข้ามไปก่อน
}
inline void mu_glDisable(GLenum cap) {
    mu_gl::State& s = mu_gl::S();
    if (cap == GL_TEXTURE_2D) { s.tex2d = false; return; }
    if (cap == GL_ALPHA_TEST) { s.alphaTest = false; return; }
    if (cap == GL_BLEND || cap == GL_DEPTH_TEST || cap == GL_CULL_FACE ||
        cap == GL_SCISSOR_TEST || cap == GL_STENCIL_TEST || cap == GL_DITHER ||
        cap == GL_POLYGON_OFFSET_FILL)
        ::glDisable(cap);
}
#define glEnable  mu_glEnable
#define glDisable mu_glDisable
#define glClearDepth(d) glClearDepthf((GLfloat)(d))

#define GL_EXP2              0x0801
#define GL_MODELVIEW_MATRIX  0x0BA6
#define GL_PROJECTION_MATRIX 0x0BA7
// ES2 ไม่มีเมทริกซ์ในตัว: คืนค่าจากชุดที่จำลองไว้
inline void mu_glGetFloatv(GLenum name, GLfloat* out) {
    mu_gl::State& s = mu_gl::S();
    if (name == GL_MODELVIEW_MATRIX) memcpy(out, s.mv[s.mvTop], 16 * sizeof(float));
    else if (name == GL_PROJECTION_MATRIX) memcpy(out, s.pr[s.prTop], 16 * sizeof(float));
    else ::glGetFloatv(name, out);
}
#define glGetFloatv mu_glGetFloatv
// ---------- texture: OpenGL เก่ายอมให้บอก internalformat เป็น 3/4 หรือ GL_RGB8 ได้ แต่ ES2 ต้องตรงกับ format ----------
inline void mu_glTexImage2D(GLenum target, GLint level, GLint internalFormat, GLsizei w, GLsizei h,
                            GLint /*border*/, GLenum format, GLenum type, const void* data) {
    while (::glGetError() != GL_NO_ERROR) {}
    ::glTexImage2D(target, level, (GLint)format, w, h, 0, format, type, data);
    if (target == GL_TEXTURE_2D && level == 0) mu_gl::fixTexture(w, h);
    mu_gl::Stats& st = mu_gl::stats();
    st.uploads++;
    GLenum e = ::glGetError();
    if (e != GL_NO_ERROR && st.uploadErrors++ < 10)
        __android_log_print(ANDROID_LOG_ERROR, "MU", "glTexImage2D error 0x%x: internal=0x%x format=0x%x type=0x%x %dx%d",
                            e, internalFormat, format, type, (int)w, (int)h);
}
#define glTexImage2D mu_glTexImage2D
// GL_CLAMP (0x2900) ไม่มีใน ES2
inline void mu_glTexParameteri(GLenum target, GLenum name, GLint value) {
    if (target == GL_TEXTURE_2D) {
        mu_gl::TexInfo& ti = mu_gl::tinfo(mu_gl::S().curTex);
        if (name == GL_TEXTURE_MIN_FILTER) { ti.minSet = true; ti.minF = value; value = mu_gl::collapseMin(value); }
        else if ((name == GL_TEXTURE_WRAP_S || name == GL_TEXTURE_WRAP_T) && ti.npot) value = GL_CLAMP_TO_EDGE;
    }
    ::glTexParameteri(target, name, value == 0x2900 ? GL_CLAMP_TO_EDGE : value);
}
inline void mu_glBindTexture(GLenum target, GLuint id) {
    if (target == GL_TEXTURE_2D) mu_gl::S().curTex = id;
    ::glBindTexture(target, id);
}
inline void mu_glDeleteTextures(GLsizei n, const GLuint* ids) {
    for (GLsizei i = 0; i < n; i++) mu_gl::texTable().erase(ids[i]);
    ::glDeleteTextures(n, ids);
}
// เก็บชนิดการผสมสีที่เกมใช้ไว้ดูใน log (เอฟเฟกต์สกิลมักใช้แบบบวกสี)
inline void mu_glBlendFunc(GLenum sf, GLenum df) {
    static unsigned seen[32][2]; static int n = 0;
    bool known = false;
    for (int i = 0; i < n; i++) if (seen[i][0] == sf && seen[i][1] == df) known = true;
    if (!known && n < 32) {
        seen[n][0] = sf; seen[n][1] = df; n++;
        __android_log_print(ANDROID_LOG_INFO, "MU", "blend: src=0x%x dst=0x%x", sf, df);
    }
    ::glBlendFunc(sf, df);
}
#define glBindTexture mu_glBindTexture
#define glDeleteTextures mu_glDeleteTextures
#define glBlendFunc mu_glBlendFunc
inline void mu_glTexParameterf(GLenum target, GLenum name, GLfloat value) {
    mu_glTexParameteri(target, name, (GLint)value);
}
#define glTexParameteri mu_glTexParameteri
#define glTexParameterf mu_glTexParameterf
// MU_GL_R12
