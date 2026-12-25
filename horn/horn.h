// horn.h: a horn for whatever the player drives, on key H (Pablo, 2026-12-25: "precisamos adicionar buzina ao jogo ... ao menos os
// caminhoes precisam ter a buzina de caminhao caracteristica"; X, the key of the game's unused SoundHornSiren action, shows the place's
// information).
//
// The game carries three complete horns (attack, loop, tail) in its vehicle sound banks: two-tone (horn_chall_1, its loop in the
// player's own bank: a feature cut from Max's car), single tone (horn_chall_2) and the four-trumpet one of Scrotus's big ones
// (horn_big_hoss). They are read from the player's own archives, decoded by the game's own FMOD, joined (attack + loop with loop
// points, tail) and played on FMOD directly for as long as the key is held, without a place in space (the game's listener has its own
// origin near the camera, and the horn is always that of the player's own vehicle):
//   car    horn_chall_1 as it is
//   bike   horn_chall_2, 5 semitones up
//   truck  horn_big_hoss, 8 semitones down: trumpets of 212, 275, 351 and 423 Hz, a truck's air horn
// Playing the game's horn events instead needs their banks loaded by its sound bank manager, which keeps them only while such cars are
// near. All FMOD calls are made inside the game's own EventSystem::update call (FMOD is not thread safe); the horn's channels go into
// the channel group of the horn events' category, so the game's volume slider and pause reach them.
//
// Built into Enhanced Garage (archangels.cpp) and into the test plugin tools/carbodies/probe (HORN_TEST). The host includes this after minhook and calls
// horn::Init(its log, the game's GetPlayerVehicle) once and horn::Frame() once a frame. Nothing else of the game's code is used: FMOD's DLLs export the rest.
#pragma once
#include <windows.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace horn {
typedef void (*PrintFn)(const char* fmt, ...);
static PrintFn Print;
static int g_key = 'H';
static float g_truckSemitones = -8.f, g_volume = 1.f;
static volatile bool g_test;                            // tests: the key held by a script
static volatile DWORD g_frame;                          // the host's last game frame (Frame()); it gets none in a menu, a pause or a loading screen: no horn then
static void Frame() { g_frame = GetTickCount(); }
static const char* g_root;                              // the game's folder with a final \ (null: where the running exe is)
static float g_bigWheel = 0.55f;                        // m: a vehicle on wheels of this radius or more has the truck's horn (War Rig 0.75, Dune Vessel 0.60, Grime Reaper 0.39), as six wheels do

// ------------------------------------------------------------- raw deflate (RFC 1951), as Wasteland Storms' gamefont.cpp
struct Bits {
    const uint8_t* s; size_t n, at; uint32_t buf; int have; bool bad;
    int get(int need) {
        uint32_t v = buf;
        while (have < need) { if (at >= n) { bad = true; return 0; } v |= (uint32_t)s[at++] << have; have += 8; }
        buf = need ? v >> need : v; have -= need;
        return (int)(v & ((1u << need) - 1));
    }
};
struct Huff { short count[16], symbol[288]; };
static void Build(Huff& h, const short* len, int n) {
    memset(h.count, 0, sizeof h.count);
    for (int i = 0; i < n; i++) h.count[len[i]]++;
    short o[16]; o[1] = 0;
    for (int l = 1; l < 15; l++) o[l + 1] = o[l] + h.count[l];
    for (int i = 0; i < n; i++) if (len[i]) h.symbol[o[len[i]]++] = (short)i;
    h.count[0] = 0;
}
static int Sym(Bits& b, const Huff& h) {
    int code = 0, first = 0, idx = 0;
    for (int l = 1; l < 16; l++) {
        code |= b.get(1); if (b.bad) return -1;
        int c = h.count[l];
        if (code - c < first) return h.symbol[idx + code - first];
        idx += c; first += c; first <<= 1; code <<= 1;
    }
    return -1;
}
static bool Inflate(const uint8_t* src, size_t n, std::vector<uint8_t>& out, size_t want) {
    static const short LB[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 }, LX[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
    static const short DB[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 }, DX[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
    static const short ORDER[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
    Bits b = { src, n, 0, 0, 0, false }; out.clear(); out.reserve(want);
    for (int last = 0; !last;) {
        last = b.get(1); int type = b.get(2); if (b.bad) return false;
        if (type == 0) {
            b.buf = 0; b.have = 0; if (b.at + 4 > n) return false;
            size_t k = src[b.at] | src[b.at + 1] << 8; b.at += 4; if (b.at + k > n) return false;
            out.insert(out.end(), src + b.at, src + b.at + k); b.at += k; continue;
        }
        if (type == 3) return false;
        Huff L, D; short len[320] = { 0 };
        if (type == 1) {
            for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            Build(L, len, 288); for (int i = 0; i < 30; i++) len[i] = 5; Build(D, len, 30);
        } else {
            int nl = b.get(5) + 257, nd = b.get(5) + 1, nc = b.get(4) + 4; if (nl > 286 || nd > 30) return false;
            for (int i = 0; i < nc; i++) len[ORDER[i]] = (short)b.get(3);
            Build(L, len, 19);
            for (int i = 0; i < nl + nd;) {
                int s = Sym(b, L); if (s < 0) return false;
                if (s < 16) { len[i++] = (short)s; continue; }
                short v = 0; int rep;
                if (s == 16) { if (!i) return false; v = len[i - 1]; rep = 3 + b.get(2); } else rep = s == 17 ? 3 + b.get(3) : 11 + b.get(7);
                if (i + rep > nl + nd) return false;
                while (rep--) len[i++] = v;
            }
            Huff L2; Build(L2, len, nl); Build(D, len + nl, nd); L = L2;
        }
        for (;;) {
            int s = Sym(b, L); if (s < 0) return false;
            if (s < 256) { out.push_back((uint8_t)s); continue; }
            if (s == 256) break;
            s -= 257; if (s >= 29) return false;
            int k = LB[s] + b.get(LX[s]), d = Sym(b, D); if (d < 0 || d >= 30) return false;
            size_t dist = DB[d] + b.get(DX[d]); if (b.bad || dist > out.size() || out.size() + k > want) return false;
            for (size_t from = out.size() - dist; k--; from++) out.push_back(out[from]);
        }
    }
    return true;
}

// ------------------------------------------------------------- the archives (.tab: name hash -> place in the .arc)
static uint32_t Hash(const char* str) {                 // Jenkins lookup3, the game's name hash
    size_t n = strlen(str); const uint8_t* k = (const uint8_t*)str; uint32_t a, b, c; a = b = c = 0xDEADBEEF + (uint32_t)n;
    auto rot = [](uint32_t x, int r) { return x << r | x >> (32 - r); };
    auto word = [&](size_t i) { uint32_t v = 0; for (size_t j = 0; j < 4 && i + j < n; j++) v |= (uint32_t)k[i + j] << 8 * j; return v; };
    size_t i = 0;
    for (; n - i > 12; i += 12) {
        a += word(i); b += word(i + 4); c += word(i + 8);
        a -= c; a ^= rot(c, 4); c += b; b -= a; b ^= rot(a, 6); a += c; c -= b; c ^= rot(b, 8); b += a;
        a -= c; a ^= rot(c, 16); c += b; b -= a; b ^= rot(a, 19); a += c; c -= b; c ^= rot(b, 4); b += a;
    }
    if (n - i == 0) return c;
    a += word(i); b += word(i + 4); c += word(i + 8);
    c ^= b; c -= rot(b, 14); a ^= c; a -= rot(c, 11); b ^= a; b -= rot(a, 25); c ^= b; c -= rot(b, 16);
    a ^= c; a -= rot(c, 4); b ^= a; b -= rot(a, 14); c ^= b; c -= rot(b, 24);
    return c;
}
static bool ReadPart(const char* path, uint64_t off, size_t size, std::vector<uint8_t>& out) {
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL); if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER li; bool ok = true;
    if (!size) { ok = GetFileSizeEx(h, &li) != 0; size = ok ? (size_t)li.QuadPart : 0; }
    li.QuadPart = (LONGLONG)off; ok = ok && SetFilePointerEx(h, li, NULL, FILE_BEGIN);
    if (ok) { out.resize(size); DWORD got = 0; ok = ReadFile(h, out.data(), (DWORD)size, &got, NULL) && got == size; }
    CloseHandle(h); return ok;
}
static bool FromArchives(const char* name, std::vector<uint8_t>& out) {
    char exe[MAX_PATH]; if (g_root) strcpy_s(exe, g_root); else { GetModuleFileNameA(NULL, exe, MAX_PATH); if (char* s = strrchr(exe, '\\')) s[1] = 0; }
    uint32_t hash = Hash(name);
    for (int i = 0; i < 64; i++) {
        char tab[MAX_PATH], arc[MAX_PATH]; sprintf_s(tab, "%sarchives_win64\\game%d.tab", exe, i); sprintf_s(arc, "%sarchives_win64\\game%d.arc", exe, i);
        std::vector<uint8_t> t; if (!ReadPart(tab, 0, 0, t)) break;
        if (t.size() < 8) continue;
        size_t o = 8; uint32_t lists = *(uint32_t*)(t.data() + 4); bool chunked = false;
        for (uint32_t k = 0; k < lists && o + 8 <= t.size(); k++) { chunked |= *(uint32_t*)(t.data() + o) == hash; o += 8 + (size_t)*(uint32_t*)(t.data() + o + 4) * 8; }
        for (; o + 16 <= t.size(); o += 16) {
            const uint32_t* e = (const uint32_t*)(t.data() + o); if (e[0] != hash) continue;
            std::vector<uint8_t> raw;
            if (chunked || !ReadPart(arc, e[1], e[2], raw)) { Print("horn: %s in game%d.arc: %s", name, i, chunked ? "in chunks, not read" : "read error"); return false; }
            if (e[2] == e[3]) { out.swap(raw); return true; }
            bool ok = Inflate(raw.data(), raw.size(), out, e[3]) && out.size() == e[3]; if (!ok) Print("horn: %s in game%d.arc could not be unpacked", name, i);
            return ok;
        }
    }
    Print("horn: %s is not in the archives", name); return false;
}

// ------------------------------------------------------------- FMOD Ex 4.44 (the game's DLLs, C names)
enum { LOOP_OFF = 1, LOOP_NORMAL = 2, TWO_D = 8, SOFTWARE = 0x40, OPENUSER = 0x400, OPENMEMORY = 0x800, OPENRAW = 0x1000, OPENONLY = 0x2000, U_PCM = 2, U_PCMBYTES = 4, INFOONLY = 4 };
struct ExInfo {                                         // FMOD_CREATESOUNDEXINFO
    int cbsize; unsigned length, fileoffset; int numchannels, defaultfrequency, format; unsigned decodebuffersize; int initialsubsound, numsubsounds;
    int* inclusionlist; int inclusionlistnum; void* pcmread; void* pcmsetpos; void* nonblock; const char* dls; const char* key; int maxpolyphony; void* userdata; int suggestedtype;
    void* open; void* close; void* read; void* seek; void* aread; void* acancel; int speakermap; void* soundgroup; unsigned seekpos; int seektype; int ignorefs, cdda; unsigned queuepolicy, midigran; int nonblockid;
};
typedef void* H;
#define HORN_FMOD(X) \
    X(FMOD_System_CreateSound, (H, const char*, unsigned, ExInfo*, H*)) X(FMOD_Sound_GetNumSubSounds, (H, int*)) X(FMOD_Sound_GetSubSound, (H, int, H*)) X(FMOD_Sound_GetName, (H, char*, int)) \
    X(FMOD_Sound_GetFormat, (H, int*, int*, int*, int*)) X(FMOD_Sound_GetDefaults, (H, float*, float*, float*, int*)) X(FMOD_Sound_GetLength, (H, unsigned*, unsigned)) X(FMOD_Sound_SeekData, (H, unsigned)) \
    X(FMOD_Sound_ReadData, (H, void*, unsigned, unsigned*)) X(FMOD_Sound_Release, (H)) X(FMOD_Sound_SetLoopPoints, (H, unsigned, unsigned, unsigned, unsigned)) \
    X(FMOD_System_PlaySound, (H, int, H, int, H*)) X(FMOD_Channel_SetFrequency, (H, float)) X(FMOD_Channel_SetVolume, (H, float)) \
    X(FMOD_Channel_SetPaused, (H, int)) X(FMOD_Channel_Stop, (H)) X(FMOD_Channel_SetChannelGroup, (H, H)) X(FMOD_Channel_IsPlaying, (H, int*)) X(FMOD_Channel_SetPriority, (H, int))
#define HORN_EVENT(X) X(FMOD_EventSystem_GetSystemObject, (H, H*)) X(FMOD_EventSystem_GetEvent, (H, const char*, unsigned, H*)) X(FMOD_Event_GetCategory, (H, H*)) X(FMOD_EventCategory_GetChannelGroup, (H, H*)) \
    X(FMOD_EventCategory_GetInfo, (H, int*, char**))
#define HORN_DECL(n, a) typedef int (__stdcall* n##_t) a; static n##_t n;
HORN_FMOD(HORN_DECL)
HORN_EVENT(HORN_DECL)
#undef HORN_DECL

struct Pcm { std::vector<float> x; float hz = 0; };      // mono
struct Horn { const char* name; const char* title; float semitones, volume, gain; H hold = nullptr, tail = nullptr; float hz = 0; };
static Horn g_horn[3] = { { "horn_chall_1", "car", 0.f, 0.36f, 2.1f }, { "horn_chall_2", "bike", 5.f, 0.22f, 1.7f }, { "horn_big_hoss", "truck", -8.f, 0.55f, 2.6f } };
static const char* BANKS[] = { "vehicles_player_common.fsb", "vehicles_buzzard.fsb", "vehicles_roadkill.fsb", "vehicles_scrotus.fsb" };
static std::vector<uint8_t> g_bank[4]; static volatile LONG g_read;                             // 1: the banks are in memory
static H g_sys, g_group; static int g_state;                                                     // 0 waits, 1 ready, -1 off
static H g_ch, g_chTail, g_chOld; static Horn* g_now; static uint8_t* g_of; static float g_tailV;
typedef int (*UpdateFn)(H es); static UpdateFn Update_orig;

static bool Decode(H snd, const char* want, Pcm& p) {
    int n = 0; FMOD_Sound_GetNumSubSounds(snd, &n);
    for (int i = 0; i < n; i++) {
        H s = nullptr; char name[128] = ""; if (FMOD_Sound_GetSubSound(snd, i, &s) || !s) continue;
        FMOD_Sound_GetName(s, name, sizeof name); if (strcmp(name, want)) continue;
        int type, fmt, ch = 0, bits = 0, pri; float vol, pan; unsigned bytes = 0, got = 0;
        FMOD_Sound_GetFormat(s, &type, &fmt, &ch, &bits); FMOD_Sound_GetDefaults(s, &p.hz, &vol, &pan, &pri); FMOD_Sound_GetLength(s, &bytes, U_PCMBYTES);
        if (bits != 16 || ch < 1 || !bytes || bytes > 8000000) return false;
        std::vector<int16_t> b(bytes / 2); FMOD_Sound_SeekData(s, 0); int r = FMOD_Sound_ReadData(s, b.data(), bytes, &got); if (r && r != 22 || !got) return false;
        size_t k = got / 2 / ch; p.x.resize(k); for (size_t j = 0; j < k; j++) { float v = 0; for (int c = 0; c < ch; c++) v += b[j * ch + c]; p.x[j] = v / ch / 32768.f; }
        return true;
    }
    return false;
}
static H Make(const std::vector<float>& x, float hz, bool loop) {
    std::vector<int16_t> b(x.size()); for (size_t i = 0; i < x.size(); i++) b[i] = (int16_t)(fmaxf(-1.f, fminf(1.f, x[i])) * 32767.f);
    ExInfo e; memset(&e, 0, sizeof e); e.cbsize = sizeof e; e.length = (unsigned)(b.size() * 2); e.numchannels = 1; e.defaultfrequency = (int)hz; e.format = 2;     // PCM16
    H s = nullptr; int r = FMOD_System_CreateSound(g_sys, (const char*)b.data(), (loop ? LOOP_NORMAL : LOOP_OFF) | TWO_D | SOFTWARE | OPENMEMORY | OPENRAW, &e, &s);
    if (r) { Print("horn: sound not made: FMOD error %d", r); return nullptr; }
    return s;
}
static bool Prepare() {                                 // attack + loop as one sound that loops from the loop's start; the tail by itself
    H bank[4] = {};
    for (int i = 0; i < 4; i++) {
        ExInfo e; memset(&e, 0, sizeof e); e.cbsize = sizeof e; e.length = (unsigned)g_bank[i].size();
        int r = g_bank[i].empty() ? -1 : FMOD_System_CreateSound(g_sys, (const char*)g_bank[i].data(), LOOP_OFF | SOFTWARE | OPENMEMORY | OPENONLY, &e, &bank[i]);
        if (r) Print("horn: %s not opened: %d", BANKS[i], r);
    }
    int made = 0;
    for (Horn& h : g_horn) {
        Pcm p[3]; const char* part[3] = { "start", "loop", "stop" }; bool ok = true;
        for (int k = 0; k < 3; k++) { char n[64]; sprintf_s(n, "%s_%s", h.name, part[k]); bool got = false; for (H b : bank) if (b && !got) got = Decode(b, n, p[k]); ok &= got; if (!got) Print("horn: %s not found", n); }
        if (!ok) continue;
        size_t f = (size_t)(0.03f * p[0].hz), a = p[0].x.size(), l = p[1].x.size(); if (a <= f || l <= 2 * f) continue;
        std::vector<float> lp(p[1].x);                                                           // the loop's last 30 ms turn into its first 30 ms: its samples alone
        for (size_t i = 0; i < f; i++) { float w = (float)i / f; float& v = lp[l - f + i]; v = v * sqrtf(1.f - w) + p[1].x[i] * sqrtf(w); }     // meet with a step (a click every turn)
        std::vector<float> x(p[0].x); x.resize(a - f + l);                                       // the loop fades in over the attack's last 30 ms
        for (size_t i = 0; i < l; i++) { float w = i < f ? (float)i / f : 1.f; float& v = x[a - f + i]; v = (i < f ? v * sqrtf(1.f - w) : 0.f) + lp[i] * sqrtf(w); }
        const size_t past = 64; for (size_t i = 0; i < past; i++) { float v = x[a + i]; x.push_back(v); }     // FMOD's resampler reads past the loop's end: the same samples as at its start
        for (size_t i = 0; i < f / 2; i++) p[2].x[i] *= (float)i / (f / 2);
        for (float& v : x) v = tanhf(v * h.gain); for (float& v : p[2].x) v = tanhf(v * h.gain);
        h.hold = Make(x, p[0].hz, true); h.tail = Make(p[2].x, p[0].hz, false); h.hz = p[0].hz; if (!h.hold || !h.tail) continue;
        FMOD_Sound_SetLoopPoints(h.hold, (unsigned)a, U_PCM, (unsigned)(x.size() - past - 1), U_PCM);
        made++;
        Print("horn: %s ready: attack %.2f s, loop %.2f s, tail %.2f s at %.0f Hz", h.title, a / h.hz, l / h.hz, p[2].x.size() / h.hz, h.hz);
    }
    for (H b : bank) if (b) FMOD_Sound_Release(b);
    for (auto& b : g_bank) std::vector<uint8_t>().swap(b);
    return made == 3;
}

static uintptr_t g_playerVehicle;                       // the game's GetPlayerVehicle: null on foot
static uint8_t* PlayersVehicle() { __try { return ((uint8_t* (*)())g_playerVehicle)(); } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; } }
// The wheels in use and the largest radius. (The number of wheel slots is 4 for the motorcycle too, and the field once taken for the mass reads 2000 for every vehicle.)
static bool About(uint8_t* v, float& radius, int& wheels) {
    __try {
        uint8_t* ch = *(uint8_t**)(v + 0x1648); radius = 0; wheels = 0; if (!ch) return false;
        for (int k = 0, n = ch[0x481]; k < n && k < 16; ++k) {
            uint8_t* w = *(uint8_t**)(ch + 0x3E8) + k * 0x1C0; if (w[0x19D]) continue;
            ++wheels; float r = *(float*)(w + 0x150); if (r > radius) radius = r;
        }
        return wheels > 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static uint8_t* (*g_vehicle)() = PlayersVehicle; static bool (*g_about)(uint8_t*, float&, int&) = About;       // (the test outside the game has its own)
static bool KeyDown() {
    if (g_test) return true;
    DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); return pid == GetCurrentProcessId() && (GetAsyncKeyState(g_key) & 0x8000) != 0;
}
#ifdef HORN_TEST
// tests: a unit at the end of the game's mix keeps a copy of it for a WAV and passes it on at g_loud (the test runs at night)
static bool g_listenOnly;                               // another plugin's horn is under test: this one only records
static float g_loud = 1.f; static volatile int g_tapWant; static std::vector<float> g_tape; static volatile size_t g_tapeN; static int g_tapeHz; static H g_tap;
struct DspDesc { char name[32]; unsigned version; int channels; void *create, *release, *reset, *read, *setposition; int params; void *desc, *setparam, *getparam, *config; int cw, ch; void* user; };
typedef int (__stdcall* CreateDSP_t)(H, DspDesc*, H*); typedef int (__stdcall* AddDSP_t)(H, H, H*); typedef int (__stdcall* SoftwareFormat_t)(H, int*, int*, int*, int*, int*, int*);
static int __stdcall TapRead(void*, float* in, float* out, unsigned n, int ci, int co) {
    for (unsigned i = 0; i < n; i++) {
        const float* s = in + i * ci; size_t k = g_tapeN; float mid = ci > 2 ? s[2] * 0.7f : 0.f;
        if (g_tapWant == 2 && k + 2 <= g_tape.size()) { g_tape[k] = s[0] + mid + (ci > 4 ? s[4] * 0.7f : 0.f); g_tape[k + 1] = s[ci > 1] + mid + (ci > 5 ? s[5] * 0.7f : 0.f); g_tapeN = k + 2; }
        for (int c = 0; c < co; c++) out[i * co + c] = c < ci ? s[c] * g_loud : 0.f;
    }
    return 0;
}
static void Tap() {                                     // on the sound thread: 1 = start asked
    if (g_tapWant != 1) return;
    HMODULE ex = GetModuleHandleA("fmodex64.dll"); int out = 0;
    if (!g_tap) {
        DspDesc d; memset(&d, 0, sizeof d); strcpy_s(d.name, "horn test tap"); d.read = (void*)TapRead;
        int a = ((CreateDSP_t)GetProcAddress(ex, "FMOD_System_CreateDSP"))(g_sys, &d, &g_tap), b = a ? -1 : ((AddDSP_t)GetProcAddress(ex, "FMOD_System_AddDSP"))(g_sys, g_tap, nullptr);
        ((SoftwareFormat_t)GetProcAddress(ex, "FMOD_System_GetSoftwareFormat"))(g_sys, &g_tapeHz, nullptr, &out, nullptr, nullptr, nullptr); Print("horn: tap %d %d, mix %d Hz, %d channels", a, b, g_tapeHz, out);
    }
    g_tape.assign((size_t)(g_tapeHz ? g_tapeHz : 48000) * 2 * 60, 0.f); g_tapeN = 0; g_tapWant = 2;
}
static void TapeOut(const char* path) {
    g_tapWant = 0; Sleep(30); size_t n = g_tapeN; std::vector<int16_t> b(n); for (size_t i = 0; i < n; i++) b[i] = (int16_t)(fmaxf(-1.f, fminf(1.f, g_tape[i])) * 32767.f);
    FILE* f = nullptr; if (fopen_s(&f, path, "wb") || !f) return;
    uint32_t bytes = (uint32_t)n * 2, h[11] = { 0x46464952, 36 + bytes, 0x45564157, 0x20746D66, 16, 0x00020001, (uint32_t)g_tapeHz, (uint32_t)g_tapeHz * 4, 0x00100004, 0x61746164, bytes };
    fwrite(h, 1, sizeof h, f); fwrite(b.data(), 1, bytes, f); fclose(f); Print("horn: %.1f s of the game's sound in %s", n / 2.0 / g_tapeHz, path);
}
#endif
static H Start(H sound, const Horn& h) {
    H c = nullptr; if (FMOD_System_PlaySound(g_sys, -1, sound, 1, &c) || !c) return nullptr;
    if (g_group) FMOD_Channel_SetChannelGroup(c, g_group);
    FMOD_Channel_SetFrequency(c, h.hz * powf(2.f, (&h == &g_horn[2] ? g_truckSemitones : h.semitones) / 12.f)); FMOD_Channel_SetPriority(c, 16); FMOD_Channel_SetVolume(c, h.volume * g_volume); FMOD_Channel_SetPaused(c, 0); return c;
}
static void Tick(H es) {
    if (g_state < 0) return;
    if (!g_state) {
        if (!g_read) return;
        if (g_read < 0 || FMOD_EventSystem_GetSystemObject(es, &g_sys) || !g_sys) { g_state = -1; Print("horn: off (%s)", g_read < 0 ? "no banks" : "no sound system"); return; }
        H ev = nullptr, cat = nullptr; char* cn = nullptr; int r = FMOD_EventSystem_GetEvent(es, "vehicles/nme/scrotus/horn_scrotus_loop", INFOONLY, &ev);
        if (r) return;                                  // the vehicles' sound project is not loaded yet
        if (!FMOD_Event_GetCategory(ev, &cat) && cat) { FMOD_EventCategory_GetInfo(cat, nullptr, &cn); FMOD_EventCategory_GetChannelGroup(cat, &g_group); }
        g_state = Prepare() ? 1 : -1; Print("horn: %s, sound category %s, key %c", g_state > 0 ? "ready" : "off", cn ? cn : "none", g_key); return;
    }
#ifdef HORN_TEST
    Tap(); if (g_listenOnly) return;
#endif
    if (g_chOld) { FMOD_Channel_Stop(g_chOld); g_chOld = nullptr; }                             // silent since the last call
    static bool was; bool down = KeyDown() && !(g_frame && GetTickCount() - g_frame > 300); uint8_t* v = down || g_ch ? g_vehicle() : nullptr; float radius = 0; int wheels = 0;
    if (v && !g_about(v, radius, wheels)) v = nullptr;
    if (down && !was && !v) Print("horn: key, but he drives nothing");
    if (down && !was && v && !g_ch) {
        g_now = &g_horn[wheels > 4 || radius >= g_bigWheel ? 2 : wheels < 4 ? 1 : 0]; g_of = v; g_ch = Start(g_now->hold, *g_now); Print("horn: %s (%d wheels, radius %.2f)%s", g_now->title, wheels, radius, g_ch ? "" : ": not played");
    }
    if (g_ch) {
        int on = 0;
        if (FMOD_Channel_IsPlaying(g_ch, &on) || !on) { g_ch = nullptr; Print("horn: its channel was taken"); }
        else if (!down || v != g_of) { FMOD_Channel_SetVolume(g_ch, 0.f); g_chOld = g_ch; g_ch = nullptr; if (v) g_chTail = Start(g_now->tail, *g_now); }
    }
    was = down;
}
static int Update_hook(H es) {
    __try { Tick(es); } __except (EXCEPTION_EXECUTE_HANDLER) { if (g_state >= 0) Print("horn: fault, off"); g_state = -1; }
    return Update_orig(es);
}
static DWORD WINAPI ReadBanks(void*) {
    int n = 0; for (int i = 0; i < 4; i++) n += FromArchives(BANKS[i], g_bank[i]);
    Print("horn: %d of 4 sound banks read from the archives", n); InterlockedExchange(&g_read, n ? 1 : -1); return 0;
}
static bool Init(PrintFn print, uintptr_t playerVehicle) {
    Print = print; g_playerVehicle = playerVehicle; HMODULE ex = GetModuleHandleA("fmodex64.dll"), ev = GetModuleHandleA("fmod_event64.dll"); bool ok = ex && ev;
#define HORN_EX(n, a) ok = ok && (n = (n##_t)GetProcAddress(ex, #n)) != nullptr;
#define HORN_EV(n, a) ok = ok && (n = (n##_t)GetProcAddress(ev, #n)) != nullptr;
    HORN_FMOD(HORN_EX) HORN_EVENT(HORN_EV)
#undef HORN_EX
#undef HORN_EV
    void* up = ok ? (void*)GetProcAddress(ev, "?update@EventSystem@FMOD@@QEAA?AW4FMOD_RESULT@@XZ") : nullptr;
    MH_STATUS a = up ? MH_CreateHook(up, (LPVOID)Update_hook, (LPVOID*)&Update_orig) : MH_ERROR_FUNCTION_NOT_FOUND; if (a == MH_OK) a = MH_EnableHook(up);
    Print("horn: EventSystem::update hook %s", MH_StatusToString(a)); if (a != MH_OK) return false;
    CloseHandle(CreateThread(nullptr, 0, ReadBanks, nullptr, 0, nullptr)); return true;
}
}   // namespace horn
