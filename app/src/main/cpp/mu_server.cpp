// mu_server.cpp - เซิร์ฟเวอร์จำลองในแอป สำหรับทดสอบคนเดียวแบบออฟไลน์ (ฟังเฉพาะ 127.0.0.1)
// Login, ตัวละคร 2 อาชีพ, NPC/มอนสเตอร์ (เกิด/เดิน/ตี/ตาย), วาร์ป, ร้านค้า, กระเป๋า, ของดรอป, ยา, เวท,
// อัปแต้ม, ตาย/ฟื้น, บันทึกเกม
#include <android/log.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <sys/socket.h>
#include <unistd.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <sys/stat.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>
#ifdef __ANDROID__
#include <jni.h>
#endif
#include "mu_spawns.h"
#include "mu_gates.h"

#ifndef MU_SAVE_DIR
#define MU_SAVE_DIR "/data/data/com.example.mygame/files"   // พื้นที่ส่วนตัวของแอป
#endif
#define SLOG(...) __android_log_print(ANDROID_LOG_INFO, "MU", __VA_ARGS__)

namespace {

#include "mu_part1.h"
#include "mu_part2.h"
#include "mu_part3.h"

}  // namespace

void mu_server_warp(int town) { g_warp = town; }

#ifdef __ANDROID__
extern "C" JNIEXPORT void JNICALL
Java_com_example_mygame_MainActivity_nativeWarp(JNIEnv*, jclass, jint town) { mu_server_warp(town); }
#endif

#ifdef __ANDROID__
extern "C" JNIEXPORT void JNICALL
Java_com_example_mygame_MainActivity_nativePotion(JNIEnv*, jclass, jint kind) { g_potion = kind; }
#endif

// เรียกก่อน WinMain: พอฟังก์ชันคืนค่า พอร์ตพร้อมรับการเชื่อมต่อแล้ว
void mu_server_start(int port) {
    g_listen = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;
    setsockopt(g_listen, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_port = htons((uint16_t)port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(g_listen, (sockaddr*)&a, sizeof(a)) != 0 || listen(g_listen, 2) != 0) {
        SLOG("[server] เปิดพอร์ต %d ไม่ได้", port);
        return;
    }
    pthread_t t;
    pthread_create(&t, nullptr, serverThread, nullptr);
    pthread_detach(t);
    SLOG("[server] เซิร์ฟเวอร์จำลองพร้อมที่พอร์ต %d", port);
}
// จบไฟล์ mu_server.cpp
