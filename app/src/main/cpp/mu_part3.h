// ส่วนที่ 3/3 ของเซิร์ฟเวอร์จำลอง Season 6 (LouisEmulator/Main5.2 - include จาก mu_server.cpp)
// ---------- ระบบ Log กลาง & แจ้งเตือนในเกม (mu_debug.log) ----------
void diagLog(bool alert, const char* msg) {
    SLOG("%s %s", alert ? "[ALERT]" : "[DIAG]", msg);
    mkdir(MU_SAVE_DIR, 0700);
    FILE* f = fopen(MU_SAVE_DIR "/mu_debug.log", "a");
    if (!f) return;
    fprintf(f, "%s %s\n", alert ? "[ALERT]" : "[INFO]", msg);
    fclose(f);
}

// ---------- ร้านค้า / ไอเทม ----------
void talk(int fd, int key) {
    int i = key - KEY_BASE;
    if (i < 0 || i >= spawnCount()) return;
    u8 npc = g_spawns[i].type;
    Bytes b = { 0x00, 0 };
    for (const MuShopItem& s : MU_SHOPS) {
        if (s.npc != npc) continue;
        b.push_back(s.slot);
        addItem(b, { true, s.item, s.opt, s.dur });
        b[1]++;
    }
    if (!b[1]) return;          // NPC ที่ยังไม่มีบริการ
    sendC1(fd, 0x30, { 0x00 });
    sendC2(fd, 0x31, b);
}

void buy(int fd, World& g, int shopSlot, u8 npc) {   // โหมดทดสอบ: ซื้อฟรี
    for (const MuShopItem& s : MU_SHOPS) {
        if (s.npc != npc || s.slot != shopSlot) continue;
        int slot = freeSlot(g, s.item);
        if (slot < 0) break;
        g.inv[slot] = { true, s.item, s.opt, s.dur };
        Bytes b = { (u8)slot };
        addItem(b, g.inv[slot]);
        sendC1(fd, 0x32, b);
        return;
    }
    sendC1(fd, 0x32, { 0xFF });
}

void sell(int fd, World& g, int slot) {
    Bytes p = { 0xC1, 8, 0x33, 0, 0, 0, 0, 0 };
    if (slot >= 0 && slot < 76 && g.inv[slot].used) {
        g.inv[slot] = Item();
        g.zen += 100;
        p[3] = 1;
    }
    put32(p, 4, g.zen);
    sendAll(fd, p);
}

void moveItem(int fd, World& g, int from, int to) {
    bool ok = from >= 0 && from < 76 && to >= 0 && to < 76 && g.inv[from].used;
    if (ok) ok = to < 12 ? (to == from || !g.inv[to].used) : fits(g, to, g.inv[from].type, from);
    if (!ok) { sendC1(fd, 0x24, { 0xFF, 0, 0, 0, 0, 0 }); return; }
    Item it = g.inv[from];
    g.inv[from] = Item();
    g.inv[to] = it;
    Bytes b = { 0, (u8)to };
    addItem(b, it);
    sendC1(fd, 0x24, b);
}

void pickUp(int fd, World& g, int id) {
    if (id < 0 || id >= 64 || !g.ground[id].used) { sendC1(fd, 0x22, { 0xFF }); return; }
    int slot = freeSlot(g, g.ground[id].item.type);
    if (slot < 0) { sendC1(fd, 0x22, { 0xFF }); return; }
    g.inv[slot] = g.ground[id].item;
    Bytes b = { (u8)slot };
    addItem(b, g.inv[slot]);
    sendC1(fd, 0x22, b);
    removeGround(fd, g, id);
}

void usePotion(int fd, World& g, int slot) {
    if (slot < 12 || slot >= 76 || !g.inv[slot].used) return;
    int type = g.inv[slot].type;
    if (type >= 14 * 32 && type <= 14 * 32 + 6) {
        sendC1(fd, 0x26, { (u8)slot });             // ไคลเอนต์ลดจำนวนยาเอง
        if (g.inv[slot].dur) g.inv[slot].dur--;
        if (!g.inv[slot].dur) g.inv[slot] = Item();
        if (type >= 14 * 32 + 4) { g.mp = mpMax(g); sendLife(fd, 0x27, g.mp); }
        else { g.heroHp = hpMax(g); sendLife(fd, 0x26, g.heroHp); }
    }
    sendC1(fd, 0x26, { 0xFD });                     // ให้ใช้ของชิ้นต่อไปได้
}

// ---------- แพ็กเก็ตจากเกม ----------
Bytes unxor(const u8* p, int len) {
    static const u8 f[32] = {
        0xE7, 0x6D, 0x3A, 0x89, 0xBC, 0xB2, 0x9F, 0x73, 0x23, 0xA8, 0xFE, 0xB6, 0x49, 0x5D, 0x39, 0x5D,
        0x8A, 0xCB, 0x63, 0x8D, 0xEA, 0x7D, 0x2B, 0x5F, 0xC3, 0xB1, 0xE9, 0x83, 0x29, 0x51, 0xE8, 0x56 };
    Bytes d(p, p + len);
    for (int i = len - 1; i >= 3; i--) d[i] ^= (u8)(d[i - 1] ^ f[i % 32]);
    return d;
}

struct Session { bool loggedIn = false; u8 shopNpc = 0; };

void loginOk(int fd, Session& s) {
    if (s.loggedIn) return;
    s.loggedIn = true;
    sendC1(fd, 0xF1, { 0x01, 0x01 });
    SLOG("[server] ตอบ Login สำเร็จ");
}

// ค่ามานาของแต่ละสกิล (สกิลที่ไม่รู้จักใช้ 9)
int skillCost(int id) {
    switch (id) {
        case 17: case 4: return 3;   case 1: return 4;     case 3: return 5;   case 2: return 12;
        case 7: return 10;           case 5: return 20;    case 8: return 25;  case 9: return 30;
        case 10: return 60;          case 11: return 40;   case 12: return 30; case 13: return 50;
        case 14: return 70;          case 16: return 40;   case 6: return 30;   case 19: case 20: case 21: case 22: case 23: return 5;
        case 24: return 10;          case 26: return 20;   case 27: case 28: return 30; case 41: return 10;
        default: return 9;
    }
}
// หักมานา + คูลดาวน์ 0.4 วินาที คืน false = ใช้ไม่ได้ (มานาไม่พอ/ยังไม่พร้อม)
bool castOk(int fd, World& g, int id) {
    long long t = nowMs();
    int cost = skillCost(id);
    if (t < g.nextSkill || g.mp < cost) return false;
    g.nextSkill = t + 400;
    g.mp -= cost;
    sendLife(fd, 0x27, g.mp);
    return true;
}

// ปุ่มยาบนจอ: ใช้ยาตัวแรกที่เจอในกระเป๋า (kind 0 = เลือด, 1 = มานา)
void autoPotion(int fd, World& g, int kind) {
    if (!g.entered || g.reviveAt) return;
    int lo_t = kind == 0 ? 14 * 32 : 14 * 32 + 4, hi_t = kind == 0 ? 14 * 32 + 3 : 14 * 32 + 6;
    for (int i = 12; i < 76; i++)
        if (g.inv[i].used && g.inv[i].type >= lo_t && g.inv[i].type <= hi_t) { usePotion(fd, g, i); return; }
}

// เก็บของที่ตกใกล้ตัว (ห่างไม่เกิน 1 ช่อง) อัตโนมัติ
void autoPickup(int fd, World& g) {
    if (!g.entered || g.reviveAt) return;
    for (int i = 0; i < 64; i++)
        if (g.ground[i].used && g.ground[i].map == g.map && near(g.hx, g.hy, g.ground[i].x, g.ground[i].y, 1)) {
            pickUp(fd, g, i);
            break;
        }
}

// เทเลพอร์ต: type = เลขประตู (gate.txt) ; type 0 = สกิล Teleport ในแมพเดิมไปที่ (x,y)
void gateTeleport(int fd, World& g, int type, int x, int y) {
    if (!g.entered) return;
    if (type == 0) {
        if (!castOk(fd, g, 6)) return;
        if (abs(x - g.hx) > 10 || abs(y - g.hy) > 10) return;
        g.hx = x; g.hy = y;
        sendC1(fd, 0x1C, { 0, 0, g.map, (u8)x, (u8)y, 3 });
        return;
    }
    const MuGate* from = nullptr;
    for (const MuGate& t : MU_GATES) if (t.no == type) from = &t;
    if (!from || from->flag != 1 || from->map != g.map) { diagLog(true, "ไม่พบประตูวาร์ปในแมพนี้"); sendC1(fd, 0x1C, { 0, 0, g.map, (u8)g.hx, (u8)g.hy, 3 }); return; }
    const MuGate* to = nullptr;
    for (const MuGate& t : MU_GATES) if (t.no == from->target) to = &t;
    if (!to) { diagLog(true, "ไม่พบจุดปลายทางประตูวาร์ป"); sendC1(fd, 0x1C, { 0, 0, g.map, (u8)g.hx, (u8)g.hy, 3 }); return; }
    int tx = to->x1 + (to->x2 > to->x1 ? rand() % (to->x2 - to->x1 + 1) : 0);
    int ty = to->y1 + (to->y2 > to->y1 ? rand() % (to->y2 - to->y1 + 1) : 0);
    g.map = to->map; g.hx = tx; g.hy = ty;
    for (Mob& m : g.mob) { m.seen = false; m.lastHit = 0; }
    for (Ground& d : g.ground) d.used = false;
    sendC1(fd, 0x1C, { 1, 0, to->map, (u8)tx, (u8)ty, to->dir });
    SLOG("[server] ประตู %d -> แมพ %d (%d,%d)", type, to->map, tx, ty);
}

// มอนสเตอร์ที่ยังมีชีวิตและอยู่ใกล้ฮีโร่ที่สุด (ในรัศมี r ช่อง) คืน key หรือ -1
int nearestMob(const World& g, int r) {
    int best = -1, bd = 1 << 30;
    for (int i = 0; i < spawnCount(); i++) {
        const MuSpawn& sp = g_spawns[i];
        const Mob& m = g.mob[i];
        if (sp.type >= 200 || !statOf(sp.type) || sp.map != g.map || m.hp <= 0) continue;
        if (!near(g.hx, g.hy, m.x, m.y, r)) continue;
        int dx = g.hx - m.x, dy = g.hy - m.y, d2 = dx * dx + dy * dy;
        if (d2 < bd) { bd = d2; best = KEY_BASE + i; }
    }
    return best;
}

void handle(int fd, const u8* p, int len, Session& s, World& g) {
    if (p[0] == 0xC3 && len >= 4) {
        SLOG("[srv] C3 len=%d logged=%d b2=%02X b3=%02X b4=%02X b5=%02X b6=%02X b7=%02X", len, (int)s.loggedIn, p[2], p[3], len>4?p[4]:0, len>5?p[5]:0, len>6?p[6]:0, len>7?p[7]:0);
        if (!s.loggedIn) { loginOk(fd, s); return; }
        Bytes unwrapped;
        unwrapped.reserve(len - 1);
        unwrapped.push_back(0xC1);
        unwrapped.push_back((u8)(len - 1));
        unwrapped.insert(unwrapped.end(), p + 3, p + len);
        handle(fd, unwrapped.data(), (int)unwrapped.size(), s, g);
        return;
    }
    if (p[0] == 0xC4 && len >= 5) {
        if (!s.loggedIn) { loginOk(fd, s); return; }
        int nlen = len - 1;
        Bytes unwrapped;
        unwrapped.reserve(nlen);
        unwrapped.push_back(0xC2);
        unwrapped.push_back((u8)(nlen >> 8));
        unwrapped.push_back((u8)(nlen & 0xFF));
        unwrapped.insert(unwrapped.end(), p + 4, p + len);
        handle(fd, unwrapped.data(), (int)unwrapped.size(), s, g);
        return;
    }
    if (p[0] != 0xC1) { SLOG("[srv] nonC1=%02X len=%d", p[0], len); { char _dm[96]; snprintf(_dm, sizeof(_dm), "แพ็กเก็ตไม่รู้จัก 0x%02X (%d ไบต์)", p[0], len); diagLog(true, _dm); } return; }
    Bytes d = unxor(p, len);
    u8 head = d[2];
    auto need = [&](int n) { return len >= n; };
    if (g.reviveAt) return;                 // ตายอยู่: ไม่รับคำสั่ง
    if (head == 0xF1 && need(4) && d[3] == 0x01) loginOk(fd, s);
    else if (head == 0xF1 && need(4) && d[3] == 0x02) {
        saveGame(g);
        g.entered = false;
        sendC1(fd, 0xF1, { 0x02, 0x01 });
        SLOG("[server] Switch char -> CHARACTER_SCENE (F1 02)");
    }
    else if (head == 0xF3 && need(4)) {
        initSlots();
        if (d[3] == 0x00) characterList(fd);
        else if (d[3] == 0x01 && need(15)) {
            int idx = -1;
            for (int i = 0; i < 5; i++) if (!g_slots[i].used) { idx = i; break; }
            if (idx < 0) {
                sendC1(fd, 0xF3, { 0x01, 0x00 });
            } else {
                int cliCls = (d[14] >> 4) & 0x07;
                u8 srvCls = (u8)((cliCls << 5) | 0x18);
                g_slots[idx].used = true;
                memset(g_slots[idx].name, 0, 11);
                memcpy(g_slots[idx].name, &d[4], 10);
                g_slots[idx].clsCode = srvCls;
                g_slots[idx].level = 1;
                Bytes b(16, 0);
                b[0] = 0x01; b[1] = 0x01;
                memcpy(&b[2], &d[4], 10);
                b[12] = (u8)idx;
                b[13] = 1; b[14] = 0;
                b[15] = srvCls;
                sendC1(fd, 0xF3, b);
            }
        }
        else if (d[3] == 0x02 && need(14)) {
            for (int i = 0; i < 5; i++) {
                if (g_slots[i].used && strncmp(g_slots[i].name, (const char*)&d[4], 10) == 0) {
                    g_slots[i].used = false;
                    break;
                }
            }
            sendC1(fd, 0xF3, { 0x02, 0x01 });
        }
        else if (d[3] == 0x06 && need(5)) addPoint(fd, g, d[4]);
        else if (d[3] == 0x03) {
            g.cls = 0;
            for (int i = 0; i < 5; i++) {
                if (g_slots[i].used && len >= 14 && strncmp(g_slots[i].name, (const char*)&d[4], 10) == 0) {
                    int cc = g_slots[i].clsCode >> 5;
                    g.cls = (cc == 0) ? 1 : (cc == 1) ? 0 : (cc >= 2 && cc <= 6) ? cc : 0;
                    break;
                }
            }
            g.wizard = g.cls == 1;
            enterWorld(fd, g);
        } else if (d[3] == 0x12) {          // โหลดแมพใหม่เสร็จ
            for (Mob& m : g.mob) m.seen = false;
            updateViewport(fd, g);
        }
    }
    else if (head == 0x18) {} else if (head == 0xD4 && need(6)) { // S6 PACKET_MOVE     // เดิน: [x][y][ทิศ|จำนวนก้าว][ทิศทีละ 4 บิต]
        int x = d[3], y = d[4], steps = d[5] & 0x0F;
        for (int i = 1; i <= steps && 5 + (i + 1) / 2 < len; i++) {
            u8 b = d[5 + (i + 1) / 2];
            int dir = (i % 2 ? b >> 4 : b & 0x0F) & 7;
            x += DIRS[dir][0]; y += DIRS[dir][1];
        }
        g.hx = x; g.hy = y;
    }
    else if (head == 0x15 && need(5)) { g.hx = d[3]; g.hy = d[4]; }
    else if (head == 0x11 && need(7)) hitMob(fd, g, (d[3] << 8) | d[4], (g.inv[0].used ? 30 : 15) + (g.str - baseStr(g)) / 5);
    else if (head == 0x19 && need(7)) {                  // S6 สกิล/เวทเป้าหมายเดียว: [skH][skL][keyH][keyL]
        int key = (d[5] << 8) | d[6];
        {   // เล็งอัตโนมัติ: ถ้าเป้าที่เกมส่งมาไม่ใช่มอนสเตอร์ที่ยังมีชีวิตในระยะ 7 ช่อง ให้หันไปหาตัวที่ใกล้สุดแทน
            int i = key - KEY_BASE;
            bool ok = i >= 0 && i < spawnCount() && g.mob[i].hp > 0 && g_spawns[i].map == g.map
                      && near(g.hx, g.hy, g.mob[i].x, g.mob[i].y, 7);
            if (!ok) { int n = nearestMob(g, 7); if (n >= 0) key = n; }
        }
        int sk = (d[3] << 8) | d[4];
        SLOG("[skill] 19 sk=%d key=%d map=%d", sk, key, g.map); { char _dm[96]; snprintf(_dm, sizeof(_dm), "skill 0x19 sk=%d key=%d map=%d", sk, key, g.map); diagLog(false, _dm); }
        sendC1(fd, 0x19, { d[3], d[4], hi(HERO_KEY), lo(HERO_KEY), (u8)(hi(key) | 0x80), lo(key) });
        if (!castOk(fd, g, sk)) { SLOG("[skill] 19 blocked by castOk mp=%d", g.mp); diagLog(true, "สกิลเดี่ยวถูกบล็อก (มานาไม่พอหรือคูลดาวน์)"); return; }
        long long t = nowMs();
        if (sk == 26) {                                   // Heal ของเอลฟ์: ฟื้นเลือดตัวเอง
            g.heroHp = std::min(hpMax(g), g.heroHp + 40 + g.ene / 4);
            sendLife(fd, 0x26, g.heroHp);
        } else if (sk == 27 || sk == 16) g.defUntil = t + 60000;   // Greater Defense / Soul Barrier
        else if (sk == 28) g.dmgUntil = t + 60000;                 // Greater Damage
        else hitMob(fd, g, key, useEnergy(g, sk) ? 40 + (g.ene - baseEne(g)) / 5 : 30 + (g.str - baseStr(g)) / 5);
    }
    else if (head == 0x1E && need(10)) {
        u8 skH = d[3], skL = d[4], sx = d[5], sy = d[6], ang = d[7];
        int sk = (skH << 8) | skL;
        int tkey = (len >= 12) ? ((d[10] << 8) | d[11]) : 0;
        sendC1(fd, 0x1E, { skH, skL, hi(HERO_KEY), lo(HERO_KEY), sx, sy, ang });
        SLOG("[skill] 1E sk=%d tkey=%d pos=(%d,%d) map=%d mp=%d", sk, tkey, sx, sy, g.map, g.mp); { char _dm[96]; snprintf(_dm, sizeof(_dm), "skill 0x1E sk=%d tkey=%d (%d,%d)", sk, tkey, sx, sy); diagLog(false, _dm); }
        if (!castOk(fd, g, sk)) { SLOG("[skill] 1E blocked by castOk mp=%d", g.mp); diagLog(true, "สกิลพื้นที่ถูกบล็อก (มานาไม่พอหรือคูลดาวน์)"); return; }
        int dmg = 25 + (g.str + g.ene) / 4;
        int ti = tkey - KEY_BASE;
        if (ti >= 0 && ti < spawnCount() && g.mob[ti].hp > 0 && g_spawns[ti].map == g.map) hitMob(fd, g, tkey, dmg);
        else {
            int hits = 0;
            for (int mi = 0; mi < (int)g.mob.size() && hits < 5; mi++) {
                const auto& m = g.mob[mi]; const auto& s = g_spawns[mi];
                if (s.map == g.map && m.hp > 0 && std::abs((int)m.x - (int)sx) <= 5 && std::abs((int)m.y - (int)sy) <= 5) {
                    hitMob(fd, g, KEY_BASE + mi, dmg); hits++;
                }
            }
        }
    }
    else if (head == 0xDB && need(9)) { // S6 PACKET_MAGIC_ATTACK                  // สกิลพื้นที่: [สกิล][x][y][serial][จำนวน] {keyH keyL} x จำนวน
        int sk = (d[3] << 8) | d[4], count = d[8];
        SLOG("[skill] DB sk=%d count=%d map=%d", sk, count, g.map); { char _dm[96]; snprintf(_dm, sizeof(_dm), "skill 0xDB sk=%d count=%d map=%d", sk, count, g.map); diagLog(false, _dm); }
        bool melee = (sk >= 19 && sk <= 23) || (sk >= 41 && sk <= 44);
        if (melee && !castOk(fd, g, sk)) return;
        int power = useEnergy(g, sk) ? 35 + (g.ene - baseEne(g)) / 6 : 25 + (g.str - baseStr(g)) / 6;
        for (int i = 0; i < count && 9 + 3 * i + 1 < len; i++)
            hitMob(fd, g, (d[9 + 3 * i] << 8) | d[10 + 3 * i], power);
    }
    else if (head == 0x1C && need(8)) { // S6 gate/teleport
        int gtype = d[4] | (d[5] << 8);
        int gx = d[6];
        int gy = d[7];
        SLOG("[gate] len=%d type=%d (%d,%d) map=%d", len, gtype, gx, gy, g.map);
        gateTeleport(fd, g, gtype, gx, gy);
    }   // เข้าประตู (type>0) หรือสกิล Teleport (type=0)
    else if (head == 0x30 && need(5)) {
        int key = (d[3] << 8) | d[4], i = key - KEY_BASE;
        if (i >= 0 && i < spawnCount()) s.shopNpc = g_spawns[i].type;
        talk(fd, key);
    }
    else if (head == 0x32 && need(4)) buy(fd, g, d[3], s.shopNpc);
    else if (head == 0x33 && need(4)) sell(fd, g, d[3]);
    else if (head == 0x24 && need(19)) { // S6 item move
        int from = d[4], to = d[18];
        if (d[3] == 0 && d[17] == 0 && from >= 12 && from < 76 && g.inv[from].used && isJewel(g.inv[from].type)
                && itemAt(g, to) >= 0 && itemAt(g, to) != from) {      // ลากอัญมณีไปวางบนไอเทม
            sendC1(fd, 0x24, { 0xFF, 0, 0, 0, 0, 0 });                 // คืนอัญมณีเข้าที่ก่อน
            useJewel(fd, g, from, to);
        }
        else if (d[3] == 0 && d[9] == 0) moveItem(fd, g, d[4], d[10]);
        else sendC1(fd, 0x24, { 0xFF, 0, 0, 0, 0, 0 });
    }
    else if (head == 0x22 && need(5)) pickUp(fd, g, (d[3] << 8) | d[4]);
    else if (head == 0x23 && need(6)) {
        int slot = d[5];
        if (slot < 76 && g.inv[slot].used) {
            Item it = g.inv[slot];
            g.inv[slot] = Item();
            sendC1(fd, 0x23, { 1, (u8)slot });
            dropItem(fd, g, d[3], d[4], it);
        } else sendC1(fd, 0x23, { 0, (u8)slot });
    }
    else if (head == 0x26 && need(4)) {
        int slot = d[3];
        if (slot >= 12 && slot < 76 && g.inv[slot].used && isJewel(g.inv[slot].type)) {
            if (need(5)) useJewel(fd, g, slot, d[4]);
            sendC1(fd, 0x26, { 0xFD });
        } else usePotion(fd, g, slot);
    }
    else SLOG("[server] ยังไม่รองรับ head=%02X ยาว %d", head, len); { char _dm[96]; snprintf(_dm, sizeof(_dm), "ยังไม่รองรับแพ็กเก็ต 0x%02X (%d ไบต์)", head, len); diagLog(true, _dm); }
}

void serve(int fd) {
    joinResult(fd);
    Session s;
    World g;
    Bytes in;
    u8 buf[2048];
    g_warp = -1;
    g_potion = -1;
    for (;;) {
        int pk = g_potion.exchange(-1);
        if (pk >= 0) autoPotion(fd, g, pk);
        autoPickup(fd, g);
        tick(fd, g);
        pollfd pf = { fd, POLLIN, 0 };
        if (poll(&pf, 1, 200) == 0) continue;
        ssize_t n = recv(fd, buf, sizeof(buf), 0);
        if (n <= 0) { saveGame(g); return; }
        in.insert(in.end(), buf, buf + n);
        while (in.size() >= 3) {
            int len;
            if (in[0] == 0xC1 || in[0] == 0xC3) len = in[1];
            else if (in[0] == 0xC2 || in[0] == 0xC4) len = (in[1] << 8) | in[2];
            else { SLOG("[server] หัวแพ็กเก็ตแปลก %02X", in[0]); return; }
            if (len < 3) return;
            if ((int)in.size() < len) break;
            handle(fd, in.data(), len, s, g);
            in.erase(in.begin(), in.begin() + len);
        }
    }
}

int g_listen = -1;

void* serverThread(void*) {
    for (;;) {
        int fd = accept(g_listen, nullptr, nullptr);
        if (fd < 0) { sleep(1); continue; }
        SLOG("[server] เกมต่อเข้ามาแล้ว");
        serve(fd);
        close(fd);
        SLOG("[server] ปิดการเชื่อมต่อ");
    }
    return nullptr;
}
// จบส่วนที่ 3
