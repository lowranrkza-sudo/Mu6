// ส่วนที่ 1/3 ของเซิร์ฟเวอร์จำลอง Season 6 (LouisEmulator/Main5.2 - include จาก mu_server.cpp)
typedef uint8_t u8;
typedef std::vector<u8> Bytes;

std::atomic<int> g_potion{-1}; // ปุ่มยาใน Java: 0 = เลือด, 1 = มานา
std::atomic<int> g_warp{-1};   // ปุ่มวาร์ปใน Java ตั้งค่า แล้วเธรดเซิร์ฟเวอร์ทำต่อ

struct Town { u8 map, x, y; };
// ลำดับต้องตรงกับรายชื่อเมืองใน MainActivity (พิกัดอยู่ในกรอบเมืองตาม gate.txt)
const Town TOWNS[] = {
    {6, 62, 120},   // 0: Arena
    {0, 140, 126},  // 1: Lorencia
    {3, 174, 112},  // 2: Noria
    {51, 51, 216},  // 3: Elveland
    {51, 167, 173}, // 4: Elveland2
    {51, 113, 31},  // 5: Elveland3
    {2, 208, 42},   // 6: Devias
    {2, 24, 29},    // 7: Devias2
    {2, 225, 226},  // 8: Devias3
    {2, 73, 180},   // 9: Devias4
    {1, 108, 247},  // 10: Dungeon
    {1, 232, 127},  // 11: Dungeon2
    {1, 4, 84},     // 12: Dungeon3
    {7, 20, 17},    // 13: Atlans
    {7, 226, 52},   // 14: Atlans2
    {7, 64, 165},   // 15: Atlans3
    {4, 208, 75},   // 16: LostTower
    {4, 241, 237},  // 17: LostTower2
    {4, 86, 167},   // 18: LostTower3
    {4, 87, 87},    // 19: LostTower4
    {4, 129, 53},   // 20: LostTower5
    {4, 53, 53},    // 21: LostTower6
    {4, 8, 86},     // 22: LostTower7
    {8, 195, 61},   // 23: Tarkan
    {8, 100, 145},  // 24: Tarkan2
    {33, 82, 8},    // 25: Aida1
    {33, 112, 147}, // 26: Aida2
    {10, 15, 12},   // 27: Icarus
    {34, 134, 42},  // 28: Crywolf
    {37, 17, 223},  // 29: KanturuRuins1
    {37, 140, 102}, // 30: KanturuRuins2
    {38, 141, 186}, // 31: KanturuRuins3
    {39, 77, 176},  // 32: KanturuRuins4
    {57, 223, 211}, // 33: LaCleon
    {56, 137, 107}, // 34: SwampOfPeace
    {63, 120, 129}, // 35: Vulcanus
    {30, 93, 214},  // 36: LorenDeep
    {79, 208, 45},  // 37: Loren Market
    {62, 224, 38},  // 38: Santa Village
    {58, 173, 25},  // 39: Raklion Boss
    {24, 7, 19},    // 40: Kalima 1
    {36, 7, 19},    // 41: Kalima 7
    {31, 60, 10},   // 42: Land of Trials
    {41, 119, 168}, // 43: Barracks
    {42, 95, 187},  // 44: Refuge
    {9, 137, 95},   // 45: Devil Square
    {11, 13, 7},    // 46: Blood Castle 1
    {12, 13, 7},    // 47: Blood Castle 2
    {13, 13, 7},    // 48: Blood Castle 3
    {14, 13, 7},    // 49: Blood Castle 4
    {15, 13, 7},    // 50: Blood Castle 5
    {16, 13, 7},    // 51: Blood Castle 6
    {18, 28, 92},   // 52: Chaos Castle 1
    {45, 168, 125}, // 53: Illusion Temple
    {64, 120, 120}, // 54: Duel Arena
    {65, 224, 100}, // 55: Doppelganger
    {69, 232, 16},  // 56: Empire Guardian
};
const int TOWN_COUNT = (int)(sizeof(TOWNS) / sizeof(TOWNS[0]));

inline std::vector<MuSpawn> g_spawns;
inline bool g_spawnsInit = false;
inline void initSpawns() {
    if (g_spawnsInit) return;
    g_spawnsInit = true;
    int baseN = (int)(sizeof(MU_SPAWNS) / sizeof(MU_SPAWNS[0]));
    g_spawns.assign(MU_SPAWNS, MU_SPAWNS + baseN);
    static const u8 m_lor[8]  = { 0, 1, 2, 3, 4, 6, 7, 14 };
    static const u8 m_dun[8]  = { 5, 11, 12, 14, 15, 16, 17, 18 };
    static const u8 m_dev[8]  = { 19, 20, 21, 22, 23, 24, 25, 20 };
    static const u8 m_nor[8]  = { 26, 27, 28, 29, 30, 31, 32, 33 };
    static const u8 m_lt[8]   = { 34, 35, 36, 37, 38, 39, 40, 41 };
    static const u8 m_arn[8]  = { 18, 25, 38, 49, 59, 63, 72, 77 };
    static const u8 m_atl[8]  = { 45, 46, 47, 48, 49, 51, 52, 49 };
    static const u8 m_tar[8]  = { 57, 58, 59, 60, 61, 62, 63, 59 };
    static const u8 m_ica[8]  = { 69, 70, 71, 72, 73, 74, 75, 77 };
    static const u8 m_high[8] = { 57, 58, 60, 61, 69, 70, 73, 75 };
    static const int off[8][2] = { {6,0}, {6,6}, {0,6}, {-6,6}, {-6,0}, {-6,-6}, {0,-6}, {6,-6} };
    for (int ti = 0; ti < TOWN_COUNT; ti++) {
        u8 mp = TOWNS[ti].map;
        const u8* mt = m_high;
        if (mp == 0) mt = m_lor;
        else if (mp == 1) mt = m_dun;
        else if (mp == 2) mt = m_dev;
        else if (mp == 3 || mp == 51 || mp == 62 || mp == 79) mt = m_nor;
        else if (mp == 4) mt = m_lt;
        else if (mp == 6) mt = m_arn;
        else if (mp == 7) mt = m_atl;
        else if (mp == 8) mt = m_tar;
        else if (mp == 10) mt = m_ica;
        for (int k = 0; k < 8; k++) {
            int mx = std::max(4, std::min(250, (int)TOWNS[ti].x + off[k][0]));
            int my = std::max(4, std::min(250, (int)TOWNS[ti].y + off[k][1]));
            MuSpawn sp; sp.map = mp; sp.type = mt[k]; sp.x = (u8)mx; sp.y = (u8)my; sp.dir = (u8)(k % 8);
            g_spawns.push_back(sp);
        }
    }
}
inline int spawnCount() { initSpawns(); return (int)g_spawns.size(); }
const int KEY_BASE = 100;       // ฮีโร่ใช้ key 1
const int HERO_KEY = 1;
const int DIRS[8][2] = { {-1,-1}, {0,-1}, {1,-1}, {1,0}, {1,1}, {0,1}, {-1,1}, {-1,0} };

struct Mob {
    u8 x, y;
    int hp;
    bool seen;
    long long removeAt, respawnAt, lastHit, nextAttack, nextMove;
};
struct Item { bool used; int type; u8 opt, dur; };
struct Ground { bool used; u8 map, x, y; Item item; long long until; };

struct World {
    bool entered = false;
    bool wizard = false;
    int cls = 0;                              // 0=Knight 1=Wizard 2=Elf 3=Magic Gladiator 4=Dark Lord
    int mp = 0;
    long long nextSkill = 0, defUntil = 0, dmgUntil = 0, nextMp = 0;
    u8 map = 0;
    int hx = 174, hy = 125;
    int heroHp = 200, level = 1, points = 0;
    unsigned exp = 0, zen = 100000;
    int str = 0, dex = 60, vit = 60, ene = 0;
    long long reviveAt = 0, nextSave = 0;     // reviveAt != 0 = ตัวละครตายอยู่
    std::vector<Mob> mob = std::vector<Mob>(spawnCount());
    Item inv[76] = {};          // 0-11 = สวมใส่, 12-75 = กระเป๋า 8x8
    Ground ground[64] = {};
};

long long nowMs() {
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

u8 hi(int v) { return (u8)(v >> 8); }
u8 lo(int v) { return (u8)(v & 0xFF); }

void sendAll(int fd, const Bytes& p) {
    size_t done = 0;
    while (done < p.size()) {
        ssize_t n = send(fd, p.data() + done, p.size() - done, MSG_NOSIGNAL);
        if (n <= 0) return;
        done += (size_t)n;
    }
}
void sendC1(int fd, u8 head, const Bytes& body) {
    Bytes p = { 0xC1, (u8)(body.size() + 3), head };
    p.insert(p.end(), body.begin(), body.end());
    sendAll(fd, p);
}
void sendC2(int fd, u8 head, const Bytes& body) {
    int len = (int)body.size() + 4;
    Bytes p = { 0xC2, hi(len), lo(len), head };
    p.insert(p.end(), body.begin(), body.end());
    sendAll(fd, p);
}

void put16(Bytes& p, size_t o, unsigned v) { p[o] = (u8)(v & 0xFF); p[o + 1] = (u8)((v >> 8) & 0xFF); }
void put32(Bytes& p, size_t o, unsigned v) { put16(p, o, v & 0xFFFF); put16(p, o + 2, v >> 16); }

void addItem(Bytes& p, const Item& it) {       // 12 ไบต์ Season 6 MAX_ITEM_INFO
    int cat = (it.type >> 5) & 15;
    int idx = it.type & 31;
    p.push_back((u8)(idx & 0xFF));
    p.push_back(it.opt);
    p.push_back(it.dur);
    p.push_back(0);
    p.push_back(0);
    p.push_back((u8)((cat & 15) << 4));
    p.push_back(0);
    for (int s = 0; s < 5; s++) p.push_back(0xFF);
}

const MuStat* statOf(int type) {
    for (const MuStat& s : MU_STATS) if (s.type == type) return &s;
    return nullptr;
}

// ---------- กระเป๋า ----------
void sizeOf(int type, int& w, int& h) {
    w = h = 1;
    for (const MuSize& s : MU_SIZES) if (s.item == type) { w = s.w; h = s.h; return; }
}
bool fits(const World& g, int slot, int type, int ignore) {
    int w, h; sizeOf(type, w, h);
    int x = (slot - 12) % 8, y = (slot - 12) / 8;
    if (slot < 12 || slot >= 76 || x + w > 8 || y + h > 8) return false;
    for (int i = 12; i < 76; i++) {
        if (!g.inv[i].used || i == ignore) continue;
        int ow, oh; sizeOf(g.inv[i].type, ow, oh);
        int ox = (i - 12) % 8, oy = (i - 12) / 8;
        if (x < ox + ow && ox < x + w && y < oy + oh && oy < y + h) return false;
    }
    return true;
}
int freeSlot(const World& g, int type) {
    for (int i = 12; i < 76; i++) if (fits(g, i, type, -1)) return i;
    return -1;
}
void sendInventory(int fd, const World& g) {
    Bytes b = { 0x10, 0 };
    for (int i = 0; i < 76; i++)
        if (g.inv[i].used) { b.push_back((u8)i); addItem(b, g.inv[i]); b[1]++; }
    sendC2(fd, 0xF3, b);
}

// ---------- ค่าพลังฮีโร่ ----------
// อาชีพ (ชื่อตัวละครใช้บอกอาชีพตอนเลือก ต้องไม่ซ้ำใน 6 ตัวอักษรแรก)
// MU_CLASS_COUNT = 4 เปิด Knight/Wizard/Elf/Magic Gladiator
// Season 6 (Main5.2): รองรับครบ 7 อาชีพ (0=DK 1=DW 2=Elf 3=MG 4=DL 5=Summoner 6=RF)
const int MU_CLASS_COUNT = 5;
const char* const CLASS_NAME[7] = { "Tester", "Wizard", "Elf001", "Gladia", "Lord01", "Summon", "Fister" };
const u8 CLASS_CODE[7] = { 0x38, 0x18, 0x58, 0x78, 0x98, 0xB8, 0xD8 };
const char* const CLASS_SAVE[7] = { MU_SAVE_DIR "/mu_save_knight.bin", MU_SAVE_DIR "/mu_save_wizard.bin",
    MU_SAVE_DIR "/mu_save_elf.bin", MU_SAVE_DIR "/mu_save_mg.bin", MU_SAVE_DIR "/mu_save_dl.bin",
    MU_SAVE_DIR "/mu_save_sum.bin", MU_SAVE_DIR "/mu_save_rf.bin" };
const int CLASS_STR[7] = { 150, 50, 30, 100, 100, 50, 150 };
const int CLASS_ENE[7] = { 30, 200, 80, 100, 120, 200, 50 };
int baseStr(const World& g) { return CLASS_STR[g.cls]; }
int baseEne(const World& g) { return CLASS_ENE[g.cls]; }
// สกิลที่ใช้พลัง Energy: จอมเวทใช้ทุกสกิล ; Magic Gladiator ใช้เฉพาะเวท (ไม่รวมสกิลดาบ 19-23 และ 41-44)
bool useEnergy(const World& g, int sk) {
    if (g.wizard) return true;
    return g.cls == 3 && !((sk >= 19 && sk <= 23) || (sk >= 41 && sk <= 44));
}
int hpMax(const World& g) { return 200 + (g.level - 1) * 5 + (g.vit - 60) * 3; }
int mpMax(const World& g) { return 500 + (g.ene - baseEne(g)) * 2; }
unsigned nextExp(int level) { unsigned lv = (unsigned)level; return (lv + 9) * lv * lv * 10; }

// ---------- บันทึกเกม (แยกไฟล์ตามอาชีพ) ----------
struct SaveData {
    uint32_t magic;
    int level, points, str, dex, vit, ene, x, y, map;
    unsigned exp, zen;
    Item inv[76];
};
const uint32_t SAVE_MAGIC = 0x4D553031;

const char* savePath(int cls) { return CLASS_SAVE[cls]; }
bool readSave(int cls, SaveData& d) {
    FILE* f = fopen(savePath(cls), "rb");
    if (!f) return false;
    bool ok = fread(&d, sizeof(d), 1, f) == 1 && d.magic == SAVE_MAGIC;
    fclose(f);
    return ok;
}
void saveGame(const World& g) {
    if (!g.entered) return;
    SaveData d = { SAVE_MAGIC, g.level, g.points, g.str, g.dex, g.vit, g.ene, g.hx, g.hy, g.map, g.exp, g.zen, {} };
    memcpy(d.inv, g.inv, sizeof(d.inv));
    mkdir(MU_SAVE_DIR, 0700);
    const char* path = savePath(g.cls);
    char tmp[256];
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    FILE* f = fopen(tmp, "wb");
    if (!f) { SLOG("[server] บันทึกเกมไม่ได้"); return; }
    bool ok = fwrite(&d, sizeof(d), 1, f) == 1;
    ok = fclose(f) == 0 && ok;
    if (ok) rename(tmp, path);
}
void sendLife(int fd, u8 head, unsigned value) {   // 26 = เลือด, 27 = มานา
    Bytes p(12, 0);
    p[0] = 0xC1; p[1] = 12; p[2] = head; p[3] = 0xFF;
    p[4] = (u8)((value >> 8) & 0xFF); p[5] = (u8)(value & 0xFF);
    sendAll(fd, p);
}

// ---------- Login / เลือกตัวละคร ----------
void joinResult(int fd) {
    const char* v = "2274:"; // S6 Version {1+1, 0+2, 4+3, 0+4, 5+5} -> 10405
    Bytes b = { 0x00, 0x01, 0x00, HERO_KEY };
    for (int i = 0; i < 5; i++) b.push_back((u8)(v[i] - (i + 1)));
    sendC1(fd, 0xF1, b);
}

void put16l(u8* p, int v) { p[0] = (u8)(v & 0xFF); p[1] = (u8)(v >> 8); }

struct CharSlot { bool used; char name[11]; u8 clsCode; int level; };
inline CharSlot g_slots[5] = {};
inline bool g_slotsInit = false;
inline void initSlots() {
    if (g_slotsInit) return;
    g_slotsInit = true;
    static const int startCls[5] = { 0, 1, 2, 3, 6 }; // Knight, Wizard, Elf, MG, Rage Fighter
    for (int i = 0; i < 5; i++) {
        int c = startCls[i];
        g_slots[i].used = true;
        memset(g_slots[i].name, 0, 11);
        strncpy(g_slots[i].name, CLASS_NAME[c], 10);
        g_slots[i].clsCode = CLASS_CODE[c];
        SaveData d;
        g_slots[i].level = readSave(c, d) ? std::max(d.level, 400) : 400;
    }
}
void characterList(int fd) {
    sendC1(fd, 0xDE, { 0x00, 0x0F });
    initSlots();
    int cnt = 0;
    for (int i = 0; i < 5; i++) if (g_slots[i].used) cnt++;
    Bytes b = { 0x00, 0x07, 0x00, (u8)cnt };
    for (int i = 0; i < 5; i++) {
        if (!g_slots[i].used) continue;
        u8 e[34] = { 0 };
        memset(e + 16, 0xFF, 17); e[33] = 0xFF;
        e[0] = (u8)i;
        memcpy(e + 1, g_slots[i].name, std::min((int)strlen(g_slots[i].name), 10));
        put16l(e + 12, g_slots[i].level);
        e[15] = g_slots[i].clsCode;
        b.insert(b.end(), e, e + sizeof(e));
    }
    sendC1(fd, 0xF3, b);
}

void characterInfo(int fd, const World& g) {
    Bytes p(68, 0);
    p[0] = 0xC1; p[1] = 68; p[2] = 0xF3; p[3] = 0x03;
    p[4] = (u8)g.hx; p[5] = (u8)g.hy; p[6] = g.map; p[7] = 3;
    uint64_t exp64 = g.exp, nexp64 = nextExp(g.level);
    for (int i = 0; i < 8; i++) {
        p[8 + i] = (u8)((exp64 >> ((7 - i) * 8)) & 0xFF);
        p[16 + i] = (u8)((nexp64 >> ((7 - i) * 8)) & 0xFF);
    }
    put16(p, 24, g.points);
    put16(p, 26, g.str); put16(p, 28, g.dex); put16(p, 30, g.vit); put16(p, 32, g.ene);
    put16(p, 34, hpMax(g)); put16(p, 36, hpMax(g));
    put16(p, 38, mpMax(g)); put16(p, 40, mpMax(g));
    put16(p, 42, 100); put16(p, 44, 100);
    put16(p, 46, 100); put16(p, 48, 100);
    put32(p, 52, g.zen);
    put16(p, 62, 25);
    sendAll(fd, p);
}

// F3 06: ไคลเอนต์ขออัปแต้ม (0=Str 1=Agi 2=Vit 3=Ene)
void addPoint(int fd, World& g, int stat) {
    Bytes p(16, 0);
    p[0] = 0xC1; p[1] = 16; p[2] = 0xF3; p[3] = 0x06;
    if (g.points > 0 && stat >= 0 && stat < 4) {
        g.points--;
        int* v[] = { &g.str, &g.dex, &g.vit, &g.ene };
        (*v[stat])++;
        p[4] = (u8)(0x10 | stat);
        put16(p, 8, 100);
        put32(p, 0x0C, stat == 2 ? hpMax(g) : mpMax(g));
        saveGame(g);
    }
    sendAll(fd, p);
}
// จบส่วนที่ 1
