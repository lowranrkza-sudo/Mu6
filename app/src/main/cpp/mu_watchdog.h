// mu_watchdog.h - ตัวติดตามฟังก์ชัน (shadow stack) และตัวเฝ้าดูเกมค้าง
// แยกออกมาจาก mu_platform.cpp (ถูก #include กลางไฟล์นั้น หลังประกาศ g_frames, SceneFlag, mu_open_ok ฯลฯ แล้ว)
// ไฟล์เดียวกับเดิมทุกบรรทัด เพียงย้ายที่ เพื่อให้ mu_platform.cpp สั้นพอจะวางผ่านมือถือได้ (จำกัด 20,000 ตัวอักษร)
#pragma once

// ---- ติดตามลำดับการเรียกฟังก์ชันของเกม (shadow stack) ----
// build.yml คอมไพล์ซอร์สเกมด้วย -finstrument-functions ทำให้ทุกฟังก์ชันเรียก 2 ฟังก์ชันนี้ตอนเข้า/ออก
// ตัวเฝ้าดูอ่านกองนี้ตอนเกมค้าง เพื่อบอกว่าติดอยู่ในฟังก์ชันไหน (ไม่ใช้ signal จึงไม่ติด deadlock)
extern "C" {
static void* g_shadow[256];
static volatile unsigned g_shadowDepth = 0;
__attribute__((no_instrument_function)) void __cyg_profile_func_enter(void* fn, void*) {
    unsigned d = g_shadowDepth;
    g_shadow[d & 255] = fn;
    g_shadowDepth = d + 1;
}
__attribute__((no_instrument_function)) void __cyg_profile_func_exit(void*, void*) {
    unsigned d = g_shadowDepth;
    if (d) g_shadowDepth = d - 1;
}
}

static void dumpShadowStack() {
    unsigned d = g_shadowDepth;
    MU_LOGI("[trace] depth=%u (บนสุด = ฟังก์ชันที่กำลังทำงานอยู่)", d);
    for (int i = 0; i < 16 && i < (int)d; i++) {
        void* fn = g_shadow[(d - 1 - i) & 255];
        Dl_info di;
        memset(&di, 0, sizeof(di));
        if (dladdr(fn, &di) && di.dli_sname) {
            int st = 0;
            char* dm = abi::__cxa_demangle(di.dli_sname, nullptr, nullptr, &st);
            MU_LOGI("[trace] #%d %s", i, (st == 0 && dm) ? dm : di.dli_sname);
            if (dm) free(dm);
        } else {
            MU_LOGI("[trace] #%d %p (+0x%lx)", i, fn,
                    di.dli_fbase ? (unsigned long)((char*)fn - (char*)di.dli_fbase) : 0UL);
        }
    }
}

// เธรดเฝ้าดู: ทุก 3 วินาทีรายงานว่าเกมอยู่ฉากไหน วาดไปกี่เฟรม เปิดไฟล์อะไรอยู่ (ใช้หาจุดที่ค้าง)
// ถ้าไม่ขยับ จะพิมพ์ลำดับฟังก์ชันที่กำลังเรียกอยู่ (สูงสุด 3 ครั้ง)
static void* watchdogThread(void*) {
    int prevFrames = -1, prevOk = -1, dumps = 0;
    for (;;) {
        sleep(3);
        int fr = g_frames.load(), ok = mu_open_ok;
        bool stuck = (fr == prevFrames && ok == prevOk);
        float fps = prevFrames >= 0 ? (fr - prevFrames) / 3.0f : 0.0f;
        MU_LOGI("[watch] scene=%d frames=%d fps=%.1f%s files ok=%d fail=%d last=%s",
                SceneFlag, fr, fps, stuck ? " (ไม่ขยับ!)" : "",
                ok, mu_open_fail, mu_last_open);
        if (stuck && dumps < 3) { dumps++; dumpShadowStack(); }
        prevFrames = fr; prevOk = ok;
    }
    return nullptr;
}
