// ส่วนที่ 2/3 ของเซิร์ฟเวอร์จำลอง Season 6 (LouisEmulator/Main5.2 - include จาก mu_server.cpp)
// ---------- มุมมองรอบตัว (viewport) ----------
bool near(int ax, int ay, int bx, int by, int r) { return abs(ax - bx) <= r && abs(ay - by) <= r; }

void sendEntities(int fd, const World& g, const std::vector<int>& ids, bool appear) {
    for (size_t first = 0; first < ids.size(); first += 20) {
        size_t n = ids.size() - first < 20 ? ids.size() - first : 20;
        Bytes b = { (u8)n };
        for (size_t i = first; i < first + n; i++) {
            const MuSpawn& s = g_spawns[ids[i]];
            const Mob& m = g.mob[ids[i]];
            int key = (KEY_BASE + ids[i]) | (appear ? 0x8000 : 0);
            const u8 e[10] = { hi(key), lo(key), (u8)((s.type >> 8) & 0x03), (u8)(s.type & 0xFF), m.x, m.y, m.x, m.y, (u8)(s.dir << 4), 0 };
            b.insert(b.end(), e, e + 10);
        }
        sendC2(fd, 0x13, b);
    }
}

void sendGround(int fd, int id, const Ground& d, bool fresh) {
    int key = id | (fresh ? 0x8000 : 0);
    Bytes b = { 1, hi(key), lo(key), d.x, d.y };
    addItem(b, d.item);
    sendC2(fd, 0x20, b);
}
void removeGround(int fd, World& g, int id) {
    g.ground[id].used = false;
    sendC2(fd, 0x21, { 1, hi(id), lo(id) });
}

void updateViewport(int fd, World& g) {
    std::vector<int> add;
    Bytes del = { 0 };
    for (int i = 0; i < spawnCount(); i++) {
        const MuSpawn& s = g_spawns[i];
        Mob& m = g.mob[i];
        if (s.map != g.map) continue;
        bool alive = s.type >= 200 || m.hp > 0;
        if (!m.seen && alive && near(m.x, m.y, g.hx, g.hy, 14)) { m.seen = true; add.push_back(i); }
        else if (m.seen && alive && !near(m.x, m.y, g.hx, g.hy, 18) && del[0] < 100) {
            m.seen = false;
            del.push_back(hi(KEY_BASE + i)); del.push_back(lo(KEY_BASE + i)); del[0]++;
        }
    }
    if (del[0]) sendC1(fd, 0x14, del);
    if (!add.empty()) sendEntities(fd, g, add, false);
}

void resetMobs(World& g) {
    for (int i = 0; i < spawnCount(); i++) {
        const MuStat* st = statOf(g_spawns[i].type);
        g.mob[i] = Mob();
        g.mob[i].x = g_spawns[i].x;
        g.mob[i].y = g_spawns[i].y;
        g.mob[i].hp = st ? st->hp : 100;
    }
}

void give(World& g, int group, int index, int dur) {
    int type = group * 32 + index, slot = freeSlot(g, type);
    if (slot >= 0) g.inv[slot] = { true, type, 0, (u8)dur };
}

void newCharacter(World& g) {
    g.level = 400; g.points = 0; g.exp = 0; g.zen = 100000; g.map = 0; g.hx = 174; g.hy = 125;
    g.str = 10000; g.dex = 10000; g.vit = 10000; g.ene = 10000;
    for (Item& it : g.inv) it = Item();
    if (!g.wizard) {
        // สวมใส่: ดาบ โล่ หมวก เกราะ กางเกง ถุงมือ รองเท้า (ช่อง 0-6)
        int gear[7] = { 1, 6 * 32, 7 * 32, 8 * 32, 9 * 32, 10 * 32, 11 * 32 };
        if (g.cls == 2) { gear[0] = 4 * 32; gear[1] = 4 * 32 + 15; }   // เอลฟ์: ธนู + ลูกธนู
        for (int i = 0; i < 7; i++) {
            if (g.cls == 3 && i == 2) continue;          // Magic Gladiator ไม่สวมหมวก
            g.inv[i] = { true, gear[i], 0, 30 };
        }
        for (int group = 1; group <= 5; group++) give(g, group, 0, 30);   // ขวาน กระบอง หอก ธนู ไม้เท้า
    }
    give(g, 14, 1, 50); give(g, 14, 2, 20); give(g, 14, 4, 50);          // ยา
    give(g, 14, 13, 1); give(g, 14, 14, 1);                             // Bless, Soul
}

void enterWorld(int fd, World& g) {
    resetMobs(g);
    g.reviveAt = 0;
    newCharacter(g);
    SaveData d;
    if (readSave(g.cls, d)) {
        g.level = std::max(d.level, 400); g.points = d.points; g.exp = d.exp; g.zen = d.zen;
        g.str = std::max(d.str, 10000); g.dex = std::max(d.dex, 10000);
        g.vit = std::max(d.vit, 10000); g.ene = std::max(d.ene, 10000);
        g.map = (u8)d.map; g.hx = d.x; g.hy = d.y;
        memcpy(g.inv, d.inv, sizeof(g.inv));
    }
    characterInfo(fd, g);
    sendInventory(fd, g);
    {                                                      // F3 11: [จำนวน] {ช่อง, เวท, เลเวล}
        // เวทจอมเวท: Energy Ball, Fire Ball, Lightning, Meteorite, Poison, Ice, Flame, Twister,
        //            Evil Spirit, Hellfire, Power Wave, Aqua Beam, Cometfall, Inferno
        const int wiz[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 38, 39, 40, 233 };
        const int knt[] = { 19, 20, 21, 22, 23, 41, 42, 43, 47, 48, 232 };
        const int elf[] = { 24, 26, 27, 28, 30, 51, 52, 77, 234, 235 };
        const int mgs[] = { 19, 20, 21, 22, 23, 41, 55, 56, 236, 237, 1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 17 };
        const int dls[] = { 61, 62, 64, 65, 66, 78, 238 };
        const int sms[] = { 214, 215, 216, 217, 218, 219, 221, 222, 223, 224, 225, 230 };
        const int rfs[] = { 260, 261, 262, 263, 264, 265, 266, 267, 268 };
        const int* skills = knt; int n = (int)(sizeof(knt) / sizeof(knt[0]));
        if (g.cls == 1) { skills = wiz; n = (int)(sizeof(wiz) / sizeof(wiz[0])); }
        else if (g.cls == 2) { skills = elf; n = (int)(sizeof(elf) / sizeof(elf[0])); }
        else if (g.cls == 3) { skills = mgs; n = (int)(sizeof(mgs) / sizeof(mgs[0])); }
        else if (g.cls == 4) { skills = dls; n = (int)(sizeof(dls) / sizeof(dls[0])); }
        else if (g.cls == 5) { skills = sms; n = (int)(sizeof(sms) / sizeof(sms[0])); }
        else if (g.cls == 6) { skills = rfs; n = (int)(sizeof(rfs) / sizeof(rfs[0])); }
        Bytes b = { 0x11, (u8)n, 0x00 };
        for (int i = 0; i < n; i++) {
            b.push_back((u8)i);
            b.push_back((u8)(skills[i] & 0xFF));
            b.push_back((u8)((skills[i] >> 8) & 0xFF));
            b.push_back(0);
        }
        sendC1(fd, 0xF3, b);
    }
    g.heroHp = hpMax(g);
    g.mp = mpMax(g);
    g.entered = true;
    updateViewport(fd, g);
}

void warp(int fd, World& g, int town) {
    if (!g.entered || town < 0 || town >= TOWN_COUNT) return;
    const Town& t = TOWNS[town];
    g.map = t.map; g.hx = t.x; g.hy = t.y;
    for (Mob& m : g.mob) { m.seen = false; m.lastHit = 0; }
    for (Ground& d : g.ground) d.used = false;
    sendC1(fd, 0x1C, { 1, 0, t.map, t.x, t.y, 3 });
    SLOG("[server] วาร์ปไปแมพ %d (%d,%d)", t.map, t.x, t.y);
}

// ---------- ต่อสู้ ----------
// ตายแล้วฟื้นที่เมืองของแมพนั้น (ไม่หัก EXP / Zen)
void revive(int fd, World& g) {
    int town = 0;                                   // ไม่พบเมืองของแมพนี้ = Lorencia
    for (int i = 0; i < TOWN_COUNT; i++) if (TOWNS[i].map == g.map) town = i;
    g.map = TOWNS[town].map; g.hx = TOWNS[town].x; g.hy = TOWNS[town].y;
    g.reviveAt = 0;
    g.heroHp = hpMax(g);
    g.mp = mpMax(g);
    for (Mob& m : g.mob) { m.seen = false; m.lastHit = 0; }
    for (Ground& d : g.ground) d.used = false;
    Bytes p(0x20, 0);
    p[0] = 0xC1; p[1] = 0x20; p[2] = 0xF3; p[3] = 0x04;
    p[4] = (u8)g.hx; p[5] = (u8)g.hy; p[6] = g.map; p[7] = 3;
    put16(p, 0x0C, 100);
    put32(p, 0x10, g.exp);
    put32(p, 0x14, g.zen);
    put32(p, 0x18, g.heroHp);
    put32(p, 0x1C, mpMax(g));
    sendAll(fd, p);
    saveGame(g);
}

void levelUp(int fd, World& g) {
    g.level++;
    g.points += 5;
    Bytes p(0x1C, 0);
    p[0] = 0xC1; p[1] = 0x1C; p[2] = 0xF3; p[3] = 0x05;
    put16(p, 0x04, g.level);
    put16(p, 0x06, g.points);
    put16(p, 0x0C, 100);
    put32(p, 0x14, hpMax(g));
    put32(p, 0x18, mpMax(g));
    g.heroHp = hpMax(g);
    sendAll(fd, p);
}

void dropItem(int fd, World& g, u8 x, u8 y, const Item& it) {
    for (int i = 0; i < 64; i++) {
        if (g.ground[i].used) continue;
        g.ground[i] = { true, g.map, x, y, it, nowMs() + 60000 };
        sendGround(fd, i, g.ground[i], true);
        return;
    }
}

// ---------- อัญมณีและของดรอป ----------
const int JEWEL_BLESS = 14 * 32 + 13, JEWEL_SOUL = 14 * 32 + 14;
int itemLevel(const Item& it) { return (it.opt >> 3) & 0x0F; }   // บิต 3-6 ของไบต์ออปชันคือ +0..+15
bool isJewel(int type) { return type == JEWEL_BLESS || type == JEWEL_SOUL; }
bool canUpgrade(int type) { return type < 12 * 32 && type != 4 * 32 + 7 && type != 4 * 32 + 15; }   // ไม่รวมลูกธนู

// หาช่องต้นของไอเทมที่ครอบช่อง slot อยู่ (-1 = ว่าง)
int itemAt(const World& g, int slot) {
    if (slot < 12 || slot >= 76) return -1;
    int x = (slot - 12) % 8, y = (slot - 12) / 8;
    for (int i = 12; i < 76; i++) {
        if (!g.inv[i].used) continue;
        int w, h; sizeOf(g.inv[i].type, w, h);
        int ox = (i - 12) % 8, oy = (i - 12) / 8;
        if (x >= ox && x < ox + w && y >= oy && y < oy + h) return i;
    }
    return -1;
}

// ใช้อัญมณีช่อง from กับไอเทมที่ช่อง to: Bless +1 (ถึง +6) สำเร็จแน่นอน,
// Soul +1 (ถึง +9) โอกาส 50% พลาดแล้วลด 1 ขั้น (ตั้งแต่ +7 พลาดแล้วเหลือ +0)
bool useJewel(int fd, World& g, int from, int to) {
    if (from < 12 || from >= 76 || !g.inv[from].used || !isJewel(g.inv[from].type)) return false;
    int target = itemAt(g, to);
    if (target < 0 || target == from) return false;
    Item& it = g.inv[target];
    if (!canUpgrade(it.type)) return false;
    bool bless = g.inv[from].type == JEWEL_BLESS;
    int lv = itemLevel(it);
    if (lv >= (bless ? 6 : 9)) return false;
    if (bless || rand() % 2 == 0) lv++;
    else lv = lv >= 7 ? 0 : (lv > 0 ? lv - 1 : 0);
    it.opt = (u8)((it.opt & 0x87) | (lv << 3));
    g.inv[from] = Item();
    sendC1(fd, 0x28, { (u8)from, 1 });             // ลบอัญมณีออกจากกระเป๋า
    Bytes b = { 0x14, (u8)target };
    addItem(b, it);
    sendC1(fd, 0xF3, b);                           // ส่งไอเทมที่ตีบวกแล้ว
    g.nextSave = 0;
    return true;
}

// ของดรอปตามเลเวลมอนสเตอร์
Item rollLoot(int mlv) {
    int r = rand() % 100;
    if (r < 8) return { true, rand() % 2 ? JEWEL_BLESS : JEWEL_SOUL, 0, 1 };   // อัตราสูงไว้ทดสอบ
    if (r < 55) {
        int potion = mlv < 15 ? 1 : (mlv < 30 ? 2 : 3);
        return { true, 14 * 32 + (rand() % 3 ? potion : potion + 3), 0, 1 };
    }
    int tier = mlv < 15 ? 0 : (mlv < 30 ? 1 : 2);
    int type;
    if (rand() % 3 == 0) {                        // อาวุธ: ดาบ คทา ธนู
        const int weapon[3][3] = { { 1, 5 * 32 + 0, 4 * 32 + 0 }, { 3, 5 * 32 + 1, 4 * 32 + 1 }, { 5, 5 * 32 + 2, 4 * 32 + 2 } };
        type = weapon[tier][rand() % 3];
    } else {                                      // ชุด: หมวก เสื้อ กางเกง ถุงมือ รองเท้า
        const int set[3][3] = { { 5, 2, 10 }, { 6, 4, 11 }, { 0, 7, 12 } };
        type = (7 + rand() % 5) * 32 + set[tier][rand() % 3];
    }
    u8 lv = (u8)(rand() % 100 < 20 ? 1 + rand() % 3 : 0);
    return { true, type, (u8)(lv << 3), 30 };
}

// เงินเข้ากระเป๋าทันที (ใช้แพ็กเก็ตตอบการขาย เพื่อให้ตัวเลขบนจออัปเดต)
void giveZen(int fd, World& g, int mlv) {
    g.zen += (unsigned)(mlv * 8 + rand() % (mlv * 4 + 10));
    Bytes b = { 1, 0, 0, 0, 0 };
    put32(b, 1, g.zen);
    sendC1(fd, 0x33, b);
}

void hitMob(int fd, World& g, int key, int power) {
    int i = key - KEY_BASE;
    if (!g.entered || i < 0 || i >= spawnCount()) return;
    const MuSpawn& s = g_spawns[i];
    const MuStat* st = statOf(s.type);
    Mob& m = g.mob[i];
    if (s.type >= 200 || !st || s.map != g.map || m.hp <= 0) return;
    if (g.dmgUntil > nowMs()) power += power * 3 / 10;      // Greater Damage
    int dmg = power + rand() % 10 + (g.level - 1) * 3 - st->def / 2
              + (g.inv[0].used ? itemLevel(g.inv[0]) * 3 : 0);      // อาวุธตีบวกแรงขึ้น
    if (dmg < 1) dmg = 1;
    m.hp -= dmg;
    long long t = nowMs();
    m.lastHit = t;
    if (m.nextAttack < t) m.nextAttack = t + 700;
    if (m.hp > 0) { sendC1(fd, 0x11, { (u8)(hi(key) | 0x80), lo(key), hi(dmg), lo(dmg), 0, 0, 0 }); return; }

    int exp = (st->level + 25) * st->level / 3;
    sendC1(fd, 0x16, { hi(key | 0x8000), lo(key), hi(exp), lo(exp), hi(dmg), lo(dmg) });
    m.removeAt = t + 3000;
    m.respawnAt = t + 10000;
    g.exp += exp;
    if (g.exp >= nextExp(g.level)) levelUp(fd, g);
    g.nextSave = 0;
    giveZen(fd, g, st->level);
    if (rand() % 2 == 0) dropItem(fd, g, m.x, m.y, rollLoot(st->level));
}

void moveMob(int fd, World& g, int i, int x, int y, long long t) {
    Mob& m = g.mob[i];
    if (x < 1 || y < 1 || x > 254 || y > 254) return;
    int dir = g_spawns[i].dir;
    for (int d = 0; d < 8; d++)
        if (DIRS[d][0] == (x > m.x) - (x < m.x) && DIRS[d][1] == (y > m.y) - (y < m.y)) dir = d + 1;
    m.x = (u8)x; m.y = (u8)y;
    m.nextMove = t + 800;
    if (m.seen) sendC1(fd, 0xD4, { hi(KEY_BASE + i), lo(KEY_BASE + i), m.x, m.y, (u8)(dir << 4) });
}

void tick(int fd, World& g) {
    int town = g_warp.exchange(-1);
    if (town >= 0) warp(fd, g, town);
    if (!g.entered) return;
    long long t = nowMs();
    if (g.reviveAt) {
        if (t >= g.reviveAt) revive(fd, g);
        return;
    }
    if (t >= g.nextSave) { saveGame(g); g.nextSave = t + 3000; }
    if (t >= g.nextMp) {                                   // มานาฟื้นเองทุก 1 วินาที
        g.nextMp = t + 1000;
        if (g.mp < mpMax(g)) { g.mp = std::min(mpMax(g), g.mp + mpMax(g) / 50 + 1); sendLife(fd, 0x27, g.mp); }
    }
    for (int i = 0; i < 64; i++)
        if (g.ground[i].used && t > g.ground[i].until) removeGround(fd, g, i);

    for (int i = 0; i < spawnCount(); i++) {
        const MuSpawn& s = g_spawns[i];
        if (s.map != g.map || s.type >= 200) continue;
        const MuStat* st = statOf(s.type);
        if (!st) continue;
        Mob& m = g.mob[i];
        int key = KEY_BASE + i;
        if (m.removeAt && t >= m.removeAt) {
            m.removeAt = 0;
            m.seen = false;
            sendC1(fd, 0x14, { 1, hi(key), lo(key) });
        }
        if (m.respawnAt && t >= m.respawnAt) {
            m = Mob();
            m.x = s.x; m.y = s.y; m.hp = st->hp;
            if (near(m.x, m.y, g.hx, g.hy, 14)) { m.seen = true; sendEntities(fd, g, { i }, true); }
        }
        if (m.hp <= 0 || !m.seen) continue;

        bool angry = m.lastHit && t - m.lastHit < 8000 && near(m.x, m.y, g.hx, g.hy, 8);
        if (angry) {
            if (near(m.x, m.y, g.hx, g.hy, 1)) {
                if (t < m.nextAttack) continue;
                m.nextAttack = t + 1600;
                int dmg = st->dmin + rand() % (st->dmax - st->dmin + 1) - 6;
                for (int e = 1; e <= 6; e++) if (g.inv[e].used) dmg -= itemLevel(g.inv[e]) / 2;   // ชุดตีบวกกันได้มากขึ้น
                if (g.defUntil > t) dmg = dmg * 7 / 10;       // Greater Defense / Soul Barrier
                if (dmg < 0) dmg = 0;
                sendC1(fd, 0x18, { hi(key), lo(key), s.dir, 0x78, hi(HERO_KEY), lo(HERO_KEY) });
                sendC1(fd, 0x11, { (u8)(hi(HERO_KEY) | 0x80), lo(HERO_KEY), hi(dmg), lo(dmg), 0, 0, 0 });
                g.heroHp -= dmg;
                if (g.heroHp <= 0) {
                    sendC1(fd, 0x17, { hi(HERO_KEY), lo(HERO_KEY) });
                    g.reviveAt = t + 4000;
                    return;
                }
            } else if (t >= m.nextMove) {
                moveMob(fd, g, i, m.x + (g.hx > m.x) - (g.hx < m.x), m.y + (g.hy > m.y) - (g.hy < m.y), t);
            }
        } else if (t >= m.nextMove) {       // เดินเล่นรอบจุดเกิด
            if (m.nextMove) {
                int x = m.x + rand() % 3 - 1, y = m.y + rand() % 3 - 1;
                if (near(x, y, s.x, s.y, 3)) moveMob(fd, g, i, x, y, t);
            }
            m.nextMove = t + 1000 + rand() % 2500;
        }
    }
    updateViewport(fd, g);
}
// จบส่วนที่ 2
