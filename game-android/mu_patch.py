# mu_patch.py - เติมเสียง, ปุ่มโจมตี + ช่องสกิลแบบ RoV และระบบล็อกเป้าอัตโนมัติ ก่อนคอมไพล์ (รันจาก build.yml)
import pathlib, re

# ---------- 1) เสียง: ให้ฟังก์ชันเสียงของเกมเรียก mu_audio.cpp ----------
HEAD = re.compile(r'^[ \t]*((?:\w+[ \t\*]+)+?)(LoadWaveFile|PlayBuffer|StopBuffer)[ \t]*'
                  r'\(([^;{}()]*)\)\s*(?://[^\n]*\s*)*\{', re.M)
DECL = ('extern "C" void mu_snd_load(int, const char*);\n'
        'extern "C" void mu_snd_play(int, int);\n'
        'extern "C" void mu_snd_stop(int);\n')
found = set()

def inject(m):
    kind, name = m[1], m[2]
    args = [re.findall(r'\w+', a.split('=')[0])[-1] for a in m[3].split(',') if a.strip()]
    if name == 'LoadWaveFile' and len(args) >= 2:
        call = 'mu_snd_load((int)(%s), (const char*)(%s));' % (args[0], args[1])
    elif name == 'PlayBuffer' and args:
        call = 'mu_snd_play((int)(%s), (int)(%s));' % (args[0], args[2] if len(args) > 2 else '0')
    elif name == 'StopBuffer' and args:
        call = 'mu_snd_stop((int)(%s));' % args[0]
    else:
        return m[0]
    found.add(name)
    ret = 'return;' if 'void' in kind and '*' not in kind else 'return 0;'
    print('sound:', name, args)
    return '%s %s %s' % (m[0], call, ret)

for p in pathlib.Path('mu-src/Source/Client').rglob('*.cpp'):
    s = p.read_bytes().decode('latin-1')
    t = HEAD.sub(inject, s)
    if t != s:
        p.write_bytes((DECL + t).encode('latin-1'))
for name in ('LoadWaveFile', 'PlayBuffer', 'StopBuffer'):
    if name not in found:
        print('::warning::ไม่พบฟังก์ชันเสียง', name)

# ---------- 2) ปุ่มสกิล & จอย & API อ่าน/เลือกสกิลใน mu_platform.cpp ----------
p = pathlib.Path('app/src/main/cpp/mu_platform.cpp')
s = p.read_text(encoding='utf-8')

def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)

sub('SHORT GetAsyncKeyState(int vk) {\n',
    'std::atomic<bool> g_rightDown{false}, g_joyActive{false};\n'
    'extern "C" int mu_skill_held() { return g_rightDown.load() ? 1 : 0; }\n'
    'extern "C" void mu_get_skills(int* out21);\n'
    'extern "C" void mu_select_skill(int idx);\n'
    'extern "C" void mu_get_skill_name(int skillId, char* out, int cap);\n\n'
    'SHORT GetAsyncKeyState(int vk) {\n'
    '    if (vk == 0x02 /* VK_RBUTTON */ && g_rightDown.load()) return (SHORT)0x8000;\n')

# จอยเดิน: กดค้างคลิกซ้ายที่จุดรอบตัวฮีโร่ตามทิศของจอย (ฮีโร่อยู่กลางจอ) ระหว่างนั้นไม่รับการแตะจอเดิน
sub('Java_com_example_mygame_MainActivity_nativeTouch(JNIEnv*, jclass, jint action, jfloat x, jfloat y, jint vw, jint vh) {\n',
    'Java_com_example_mygame_MainActivity_nativeTouch(JNIEnv*, jclass, jint action, jfloat x, jfloat y, jint vw, jint vh) {\n'
    '    if (g_joyActive.load()) return;\n')

sub('// พิมพ์ตัวอักษร (Backspace=8',
    'JNIEXPORT void JNICALL\n'
    'Java_com_example_mygame_MainActivity_nativeJoystick(JNIEnv*, jclass, jboolean on, jfloat nx, jfloat ny) {\n'
    '    if (WindowWidth <= 0 || WindowHeight <= 0) return;\n'
    '    HWND h = (HWND)&g_window;\n'
    '    if (on) {\n'
    '        int gx = (int)(WindowWidth * 0.5f + nx * WindowHeight * 0.30f);\n'
    '        int gy = (int)(WindowHeight * 0.48f + ny * WindowHeight * 0.30f);\n'
    '        if (gx < 0) gx = 0; if (gy < 0) gy = 0;\n'
    '        if (gx >= WindowWidth) gx = WindowWidth - 1; if (gy >= WindowHeight) gy = WindowHeight - 1;\n'
    '        g_mouseX = gx; g_mouseY = gy;\n'
    '        LPARAM lp = (LPARAM)MAKELONG(gx, gy);\n'
    '        if (!g_joyActive.load()) {\n'
    '            g_joyActive = true; g_touchDown = true;\n'
    '            post(h, kWM_MOUSEMOVE, 0, lp);\n'
    '            post(h, kWM_LBUTTONDOWN, 1, lp);\n'
    '        } else post(h, kWM_MOUSEMOVE, 1, lp);\n'
    '    } else if (g_joyActive.load()) {\n'
    '        g_joyActive = false; g_touchDown = false;\n'
    '        LPARAM lp = (LPARAM)MAKELONG(g_mouseX.load(), g_mouseY.load());\n'
    '        post(h, kWM_MOUSEMOVE, 1, lp);\n'
    '        post(h, kWM_LBUTTONUP, 0, lp);\n'
    '    }\n'
    '}\n\n'
    '// พิมพ์ตัวอักษร (Backspace=8')

# ปุ่มสกิลแยกจากการสัมผัสจอ: กดค้าง = คลิกขวาที่ตำแหน่งเมาส์ล่าสุด ไม่แตะต้องระบบเดิน (คลิกซ้าย)
sub('// พิมพ์ตัวอักษร (Backspace=8',
    'JNIEXPORT void JNICALL\n'
    'Java_com_example_mygame_MainActivity_nativeSkillMode(JNIEnv*, jclass, jboolean on) {\n'
    '    HWND h = (HWND)&g_window;\n'
    '    if (on && !g_rightDown.load() && !g_joyActive.load() && WindowWidth > 0 && WindowHeight > 0) {\n'
    '        g_mouseX = WindowWidth / 2; g_mouseY = (int)(WindowHeight * 0.42f);\n'
    '    }\n'
    '    LPARAM lp = (LPARAM)MAKELONG(g_mouseX.load(), g_mouseY.load());\n'
    '    WPARAM left = g_touchDown.load() ? 1 : 0;\n'
    '    if (on && !g_rightDown.load()) {\n'
    '        g_rightDown = true;\n'
    '        post(h, kWM_MOUSEMOVE, left, lp);\n'
    '        post(h, 0x204 /* WM_RBUTTONDOWN */, left | 2, lp);\n'
    '    } else if (!on && g_rightDown.load()) {\n'
    '        g_rightDown = false;\n'
    '        post(h, 0x205 /* WM_RBUTTONUP */, left, lp);\n'
    '    }\n'
    '}\n\n'
    'JNIEXPORT jintArray JNICALL\n'
    'Java_com_example_mygame_MainActivity_nativeGetSkills(JNIEnv* env, jclass) {\n'
    '    jint buf[21];\n'
    '    mu_get_skills(buf);\n'
    '    jintArray arr = env->NewIntArray(21);\n'
    '    if (arr) env->SetIntArrayRegion(arr, 0, 21, buf);\n'
    '    return arr;\n'
    '}\n\n'
    'JNIEXPORT void JNICALL\n'
    'Java_com_example_mygame_MainActivity_nativeSelectSkill(JNIEnv*, jclass, jint idx) {\n'
    '    mu_select_skill((int)idx);\n'
    '}\n\n'
    'JNIEXPORT jstring JNICALL\n'
    'Java_com_example_mygame_MainActivity_nativeGetSkillName(JNIEnv* env, jclass, jint skillId) {\n'
    '    char buf[128] = {0};\n'
    '    mu_get_skill_name((int)skillId, buf, sizeof(buf));\n'
    '    return env->NewStringUTF(buf);\n'
    '}\n\n'
    '// พิมพ์ตัวอักษร (Backspace=8')

p.write_text(s, encoding='utf-8')
print('skill mode + jni: ok')

# ---------- 3) ล็อกเป้าอัตโนมัติ + จัดการสกิลของตัวละครใน ZzzInterface.cpp ----------
p = pathlib.Path('mu-src/Source/Client/Main/src/ZzzInterface.cpp')
b = p.read_bytes().decode('latin-1')
pat = re.compile(r'void SelectObjects\(void\)\s*\{')
assert len(pat.findall(b)) == 1, 'SelectObjects definition not found'
WRAP = (
    'extern "C" int mu_skill_held(void);\r\n'
    'extern "C" void mu_get_skills(int* out21)\r\n'
    '{\r\n'
    '    for (int i = 0; i < 21; i++) out21[i] = 0;\r\n'
    '    if (SceneFlag != MAIN_SCENE || CharacterAttribute == NULL || Hero == NULL) return;\r\n'
    '    for (int i = 0; i < 20; i++) out21[i] = (int)CharacterAttribute->Skill[i];\r\n'
    '    out21[20] = (int)Hero->CurrentSkill;\r\n'
    '}\r\n'
    'extern "C" void mu_select_skill(int idx)\r\n'
    '{\r\n'
    '    if (SceneFlag != MAIN_SCENE || CharacterAttribute == NULL || Hero == NULL) return;\r\n'
    '    if (idx >= 0 && idx < 20 && CharacterAttribute->Skill[idx] != 0)\r\n'
    '        Hero->CurrentSkill = (BYTE)idx;\r\n'
    '}\r\n'
    'extern "C" void mu_get_skill_name(int skillId, char* out, int cap)\r\n'
    '{\r\n'
    '    if (!out || cap <= 0) return;\r\n'
    '    out[0] = 0;\r\n'
    '    if (skillId <= 0 || SceneFlag != MAIN_SCENE) return;\r\n'
    '    char name[128] = {0};\r\n'
    '    int d1 = 0, d2 = 0, d3 = 0;\r\n'
    '    GetSkillInformation(skillId, 1, name, &d1, &d2, &d3);\r\n'
    '    for (int i = 0; i < cap - 1 && name[i]; i++) {\r\n'
    '        unsigned char c = (unsigned char)name[i];\r\n'
    '        out[i] = (c >= 0x20 && c < 0x7F) ? (char)c : \'?\';\r\n'
    '        out[i + 1] = 0;\r\n'
    '    }\r\n'
    '}\r\n'
    'void SelectObjects_MuOrig(void);\r\n'
    'static void MuAssistTarget(void)\r\n'
    '{\r\n'
    '    if (!mu_skill_held() || SceneFlag != MAIN_SCENE || Hero == NULL) return;\r\n'
    '    if (SelectedCharacter >= 0 && SelectedCharacter < MAX_CHARACTERS_CLIENT)\r\n'
    '    {\r\n'
    '        CHARACTER* sc = &CharactersClient[SelectedCharacter];\r\n'
    '        OBJECT* so = &sc->Object;\r\n'
    '        if (sc == Hero || !so->Live || !so->Visible || so->Kind != 2 || sc->Dead != 0 || !(so->Alpha > 0.f))\r\n'
    '            SelectedCharacter = -1;\r\n'
    '    }\r\n'
    '    if (SelectedCharacter != -1) return;\r\n'
    '    int best = -1;\r\n'
    '    double bd = 900.0 * 900.0;\r\n'
    '    double hx = Hero->Object.Position[0], hy = Hero->Object.Position[1];\r\n'
    '    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)\r\n'
    '    {\r\n'
    '        CHARACTER* c = &CharactersClient[i];\r\n'
    '        OBJECT* o = &c->Object;\r\n'
    '        if (c == Hero || !o->Live || !o->Visible || o->Kind != 2 || c->Dead != 0 || !(o->Alpha > 0.f)) continue;\r\n'
    '        double dx = (double)o->Position[0] - hx, dy = (double)o->Position[1] - hy;\r\n'
    '        double d = dx * dx + dy * dy;\r\n'
    '        if (d < bd) { bd = d; best = i; }\r\n'
    '    }\r\n'
    '    if (best >= 0) SelectedCharacter = best;\r\n'
    '}\r\n'
    'void SelectObjects(void)\r\n'
    '{\r\n'
    '    SelectObjects_MuOrig();\r\n'
    '    MuAssistTarget();\r\n'
    '}\r\n'
    'void SelectObjects_MuOrig(void)\r\n'
    '{')
b = pat.sub(lambda m: WRAP, b, count=1)
p.write_bytes(b.encode('latin-1'))
print('auto target + skill api: ok')
