// mu_audio.cpp - เล่นไฟล์ WAV ของเกมด้วย AAudio (แทน DirectSound ของ Windows)
#include <dirent.h>
#include <strings.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#ifdef __ANDROID__
#include <aaudio/AAudio.h>
#include <android/log.h>
#include <jni.h>
#define ALOG(...) __android_log_print(ANDROID_LOG_INFO, "MU", __VA_ARGS__)
#else
#define ALOG(...) (printf(__VA_ARGS__), puts(""))
#endif

namespace {

const int RATE = 22050;
const int SLOTS = 2048;
const int VOICES = 24;

typedef std::shared_ptr<std::vector<int16_t>> Sample;   // โมโน 22050 Hz
struct Voice { Sample data; size_t pos = 0; int id = -1; bool loop = false; };

std::mutex g_lock;
Sample g_sample[SLOTS];
Voice g_voice[VOICES];

// ชื่อไฟล์ของเกมใช้ \ และตัวพิมพ์เล็กใหญ่ไม่ตรงกับเครื่องได้: หาแบบไม่สนตัวพิมพ์
std::string findFile(const char* name) {
    std::string in(name), path = ".";
    for (char& c : in) if (c == '\\') c = '/';
    size_t start = 0;
    while (start < in.size()) {
        size_t end = in.find('/', start);
        if (end == std::string::npos) end = in.size();
        std::string part = in.substr(start, end - start);
        start = end + 1;
        if (part.empty()) continue;
        DIR* d = opendir(path.c_str());
        if (!d) return "";
        std::string found;
        while (dirent* e = readdir(d))
            if (strcasecmp(e->d_name, part.c_str()) == 0) { found = e->d_name; break; }
        closedir(d);
        if (found.empty()) return "";
        path += "/" + found;
    }
    return path;
}

uint32_t le32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
uint16_t le16(const uint8_t* p) { return (uint16_t)(p[0] | p[1] << 8); }

Sample readWav(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return nullptr;
    std::vector<uint8_t> b;
    uint8_t chunk[4096];
    size_t n;
    while ((n = fread(chunk, 1, sizeof(chunk), f)) > 0 && b.size() < 8u * 1024 * 1024)
        b.insert(b.end(), chunk, chunk + n);
    fclose(f);
    if (b.size() < 44 || memcmp(b.data(), "RIFF", 4) || memcmp(b.data() + 8, "WAVE", 4)) return nullptr;
    int channels = 0, bits = 0, format = 0;
    uint32_t rate = 0;
    const uint8_t* pcm = nullptr;
    size_t pcmLen = 0;
    for (size_t at = 12; at + 8 <= b.size();) {
        size_t len = le32(&b[at + 4]), left = b.size() - at - 8;
        if (len > left) len = left;
        if (!memcmp(&b[at], "fmt ", 4) && len >= 16) {
            format = le16(&b[at + 8]);
            channels = le16(&b[at + 10]);
            rate = le32(&b[at + 12]);
            bits = le16(&b[at + 22]);
        } else if (!memcmp(&b[at], "data", 4)) {
            pcm = &b[at + 8];
            pcmLen = len;
        }
        at += 8 + len + (len & 1);
    }
    if (!pcm || format != 1 || channels < 1 || channels > 2 || (bits != 8 && bits != 16) || !rate) return nullptr;
    size_t frame = (size_t)channels * bits / 8, frames = pcmLen / frame;
    size_t out = (size_t)((uint64_t)frames * RATE / rate);
    Sample s = std::make_shared<std::vector<int16_t>>(out);
    for (size_t i = 0; i < out; i++) {
        const uint8_t* p = pcm + (size_t)((uint64_t)i * rate / RATE) * frame;
        int sum = 0;
        for (int c = 0; c < channels; c++)
            sum += bits == 8 ? (p[c] - 128) * 256 : (int16_t)le16(p + c * 2);
        (*s)[i] = (int16_t)(sum / channels);
    }
    return s;
}

void mix(int16_t* out, int frames) {
    std::lock_guard<std::mutex> g(g_lock);
    for (int i = 0; i < frames; i++) {
        int sum = 0;
        for (Voice& v : g_voice) {
            if (!v.data) continue;
            sum += (*v.data)[v.pos] / 2;
            if (++v.pos >= v.data->size()) {
                if (v.loop) v.pos = 0; else v.data.reset();
            }
        }
        out[i] = (int16_t)(sum > 32767 ? 32767 : sum < -32768 ? -32768 : sum);
    }
}

#ifdef __ANDROID__
AAudioStream* g_stream = nullptr;
bool g_tried = false;

aaudio_data_callback_result_t onAudio(AAudioStream*, void*, void* data, int32_t frames) {
    mix((int16_t*)data, frames);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
void openStream() {
    if (g_tried) return;
    g_tried = true;
    AAudioStreamBuilder* b = nullptr;
    if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return;
    AAudioStreamBuilder_setSampleRate(b, RATE);
    AAudioStreamBuilder_setChannelCount(b, 1);
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16);
    AAudioStreamBuilder_setDataCallback(b, onAudio, nullptr);
    if (AAudioStreamBuilder_openStream(b, &g_stream) == AAUDIO_OK) AAudioStream_requestStart(g_stream);
    else { g_stream = nullptr; ALOG("[sound] เปิดอุปกรณ์เสียงไม่ได้"); }
    AAudioStreamBuilder_delete(b);
}
#else
void openStream() {}
#endif

}  // namespace

extern "C" void mu_snd_load(int id, const char* name) {
    if (id < 0 || id >= SLOTS || !name) return;
    Sample s;
    std::string path = findFile(name);
    if (!path.empty()) s = readWav(path);
    if (!s || s->empty()) { ALOG("[sound] โหลดไม่ได้: %s", name); return; }
    openStream();
    std::lock_guard<std::mutex> g(g_lock);
    g_sample[id] = s;
}

extern "C" void mu_snd_play(int id, int loop) {
    if (id < 0 || id >= SLOTS) return;
    std::lock_guard<std::mutex> g(g_lock);
    if (!g_sample[id]) return;
    int same = 0;
    Voice* slot = nullptr;
    for (Voice& v : g_voice) {
        if (!v.data) { if (!slot) slot = &v; }
        else if (v.id == id) { if (v.loop) return; same++; }
    }
    if (!slot || same >= 3) return;
    slot->data = g_sample[id];
    slot->pos = 0;
    slot->id = id;
    slot->loop = loop != 0;
}

extern "C" void mu_snd_stop(int id) {
    std::lock_guard<std::mutex> g(g_lock);
    for (Voice& v : g_voice) if (v.id == id) v.data.reset();
}

#ifdef __ANDROID__
extern "C" JNIEXPORT void JNICALL
Java_com_example_mygame_MainActivity_nativeSoundPause(JNIEnv*, jclass, jboolean pause) {
    if (!g_stream) return;
    if (pause) AAudioStream_requestPause(g_stream); else AAudioStream_requestStart(g_stream);
}
#endif
// จบไฟล์ mu_audio.cpp
