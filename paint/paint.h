// paint.h: the trucks' colours (Pablo, 2026-12-25: the factions' cars change colour with the territory; the same feeling for our trucks, and a way to choose).
//
// How the game does it: one mesh (.rbs), and for every paint a model (.rbn / .lod) that names other textures or another half of the same one (CarPaintMM's UV offset:
// the convoys' _db cars); a territory's spawn list then asks for that model. The Magnum Opus' paints are the same thing sold as body upgrades. Our containers hold their
// painted models as <name>_c1, _c2, _c3 (black, prime, steel: tools/carbodies/build_canal.py, rustlung_paint.py). Here every part of a truck whose model's name has such an
// ending gets the model of the wanted colour with CVehiclePart::SetModelInstance, what the game itself calls when a part gets damaged or an upgrade is fitted.
//
//   the player's   the colour chosen on the vehicle selection screen (paint/select.h: the mouse over the car, key P; scripts\EnhancedArchangels.ini, [Paint] <truck>=1..3;
//                  none: the usual one). It is put on when the car appears; a car on the road keeps its colour (Pablo, 2026-12-25: this saves memory)
//   the others     drawn by the place's territory and the hour when the truck appears
//
// Scrotus' and Stank Gum's cars of the collection have a second paint of the game's own (Pablo, 2026-12-25): the other half of their texture, half a texture up (V + 0.5, what
// the game's *_db models have: Scrotus white, Stank Gum bare rust). No container of theirs holds it, so its models are made here from the bytes of the ones the game loads,
// with that one number changed: no file, about 1 KB a part.
//
// The host calls paint::Init once, paint::Seen(vehicle) from the vehicles' update for every truck of ours and paint::Car(vehicle) for every vehicle, paint::Gone(chassis),
// paint::Frame() once a frame, and paint::Hold / paint::Keep from its hook on CModel::CreateResource.
#pragma once

namespace paint {
typedef void (*SayFn)(const char*, ...);
static SayFn Say;
static int g_key;
static char g_ini[MAX_PATH];
static const int COLOURS = 3;
static const char* const NAMES[COLOURS + 1] = { "-", "Black Tar", "Racing Paint", "Raw Steel" };      // the game's own names of the Magnum Opus body colours nearest to ours

struct Addresses {
    uint32_t stamp;
    uintptr_t SetModel, SetName;                         // CVehiclePart::SetModelInstance, ::ReplaceUndamagedModelName(const char*)
    uintptr_t Region;                                    // RegionInfoGetNamesForPosition(const CVector3f&, uint32_t (&names)[2]: region, territory)
    uintptr_t IsAI;                                      // CVehicle::IsAIVehicle
    uint64_t first[4];
    uintptr_t Cars;                                      // CVehicleManager's instance: every live CVehicle*, an hkArray at +0x2A0 (AddVehicle / RemoveVehicle keep it)
    uintptr_t Clock;                                     // CWorldTime's instance: the hour, a float at +0x28
};
static const Addresses BUILDS[] = {
    { 0x566520B2, 0x1405EC5F0, 0x1405ED470, 0x1404CA060, 0x1405A8AE0, { 0x4154415755C48B48ULL, 0x74D2854828EC8348ULL, 0xC74850EC83485740ULL, 0x8B4820EC83485340ULL }, 0x141711B48, 0x141711BB0 },
    { 0x5628A448, 0x142225310, 0x142226220, 0x1420E2D80, 0x1421DD2D0, { 0x4154415755E08948ULL, 0x74D2854828EC8348ULL, 0x44C74850EC834857ULL, 0xCB894820EC834853ULL }, 0x1417F5348, 0x1417F53B0 },
};
static const Addresses* A;
// A car seen in its update can be gone by the next frame (a save being loaded: enemy2, 2026-12-25, a fault in IsAIVehicle), so none is asked anything before the
// game's own list has it. Game thread
static bool Alive(const uint8_t* v) {
    const uint8_t* m = *(const uint8_t* const*)A->Cars; if (!m) return false;
    uint8_t* const* list = *(uint8_t* const* const*)(m + 0x2A0); const int n = *(const int*)(m + 0x2A8);
    for (int i = 0; list && i < n && i < 1024; i++) if (list[i] == v) return true;
    return false;
}

// what the selection screen offers (Pablo, 2026-12-25: no "by territory" for the player's). The enemies' cars: 1 = as the game has them, 2 = their other paint
struct Choice { const char* trophy; const char* family; bool enemy; const char* names[COLOURS + 1]; uint32_t id, name, shown[COLOURS + 1]; volatile LONG colour; };
#define SCROTUS(trophy, family) { trophy, family, true, { nullptr, "Black", "White", nullptr } }
#define STANKGUM(trophy, family) { trophy, family, true, { nullptr, "Sprayed", "Rust", nullptr } }
#define ROADKILL(trophy, family) { trophy, family, true, { nullptr, "Dark Red", "Bright Red", nullptr } }
static Choice g_choices[] = {      // an armoured car has the plain one's tag too: the most particular first
    { "wreck_truck", "wrecktruck", false, { nullptr, "Black Tar", "Racing Paint", "Raw Steel" } },
    { "canal_truck", "canaltruck", false, { nullptr, "Black Tar", "Racing Paint", "Raw Steel" } },
    { "motorcycle", "mc001", false, { nullptr, "Black Tar", "War Boy", "Base Rust" } },
    { "war_rig", "warrig", false, { nullptr, "Truck Only", "With Tanker", nullptr } },      // no colours: hitch/tanker.h brings the tanker (Pablo, 2026-12-25)
    SCROTUS("scrotus_metal_grinder", "scrotus001medium"), SCROTUS("scrotus_rammerhead", "scrotus001medium"),
    SCROTUS("scrotus_spotter_armored", "scrotus001light"), SCROTUS("scrotus_spotter_armored_heavy", "scrotus001light"), SCROTUS("scrotus_spotter", "scrotus001light"), SCROTUS("scrotus_fire_raider", "scrotus002light"),
    SCROTUS("scrotus_boarder_patrol", "scrotus002heavy"),
    STANKGUM("gastown_medium", "gastown001medium"), STANKGUM("gastown_killcart", "gastown002medium"), STANKGUM("gastown_heavy", "gastown001heavy"),
    STANKGUM("gastown_processor", "gastown002heavy"),
    ROADKILL("roadkill_metal_grinder", "roadkill001medium"), ROADKILL("roadkill_rammerhead", "roadkill002medium"), ROADKILL("roadkill_boom_bug", "roadkill001boomer"),
    ROADKILL("roadkill_spotter_armored", "roadkill002light"), ROADKILL("roadkill_spotter_armored_heavy", "roadkill002light"), ROADKILL("roadkill_spotter", "roadkill002light"),
    ROADKILL("roadkill_fire_raider", "roadkill001light"),
    ROADKILL("roadkill_crusher_armored", "roadkill002heavy"), ROADKILL("roadkill_crusher_armored_heavy", "roadkill002heavy"), ROADKILL("roadkill_crusher", "roadkill002heavy"),
};
static uint32_t g_last; static volatile ULONGLONG g_lastAt;         // the car the selection screen last showed: NOT always the one taken. After OK the grid is back for a moment, with the mouse on another car (Pablo, 2026-12-25)
static bool WithTanker() {                               // the player just got into a War R.I.P. (the caller looked): from the selection screen, with its tanker? true once for every time
    static ULONGLONG used, told; const ULONGLONG at = g_lastAt, ago = GetTickCount64() - at; if (!at || at == used || ago < 1000) return false;      // (the screen is still there)
    int colour = 0; for (const Choice& c : g_choices) if (!strcmp(c.trophy, "war_rig")) colour = c.colour;
    const bool yes = ago < 90000 && colour == 2; if (yes) used = at;
    if (!yes && told != at) { told = at; Say("tanker: not asked for (choice %d, the selection screen was there %.0f s ago)", colour, ago / 1000.f); }
    return yes;
}

struct Truck { uint8_t* volatile v; volatile ULONGLONG seen; void* chassis; ULONGLONG since; char family[24]; int colour; bool ai; };
static Truck g_trucks[16];

// a truck of ours is being updated (any thread)
static void Seen(uint8_t* v) {
    if (!A) return;
    const ULONGLONG now = GetTickCount64();
    for (Truck& t : g_trucks) if (t.v == v) { t.seen = now; return; }
    for (Truck& t : g_trucks) if (!t.v && !InterlockedCompareExchangePointer((PVOID volatile*)&t.v, v, nullptr)) { t.seen = now; return; }
}
static void Forget(Truck& t) { t.since = 0; t.chassis = nullptr; t.family[0] = 0; t.colour = 0; t.ai = false; t.v = nullptr; }
static void Room(ULONGLONG now) { int free = 0; Truck* old = &g_trucks[0]; for (Truck& t : g_trucks) { free += !t.v; if (t.seen < old->seen) old = &t; } if (!free && now - old->seen > 5000) Forget(*old); }
static void GoneTruck(void* chassis) { for (Truck& t : g_trucks) if (t.v && t.chassis == chassis) Forget(t); }

static const char* Text(const uint8_t* s) { return *(const uint64_t*)(s + 0x18) >= 0x10 ? *(const char* const*)s : (const char*)s; }      // std::string
static const char* Digit(const char* name) {             // the colour's digit in ..._c2.model_xml
    const char* dot = name ? strrchr(name, '.') : nullptr;
    return dot && dot - name > 3 && dot[-3] == '_' && dot[-2] == 'c' && dot[-1] >= '1' && dot[-1] <= '0' + COLOURS ? dot - 1 : nullptr;
}
template <class F> static void EachPart(uint8_t* parts, int count, F& f, int depth = 0) {      // CVehiclePart: 0x250 bytes, children +0x1B0 (count +0x22C)
    for (int i = 0; parts && i < count; i++) {
        uint8_t* p = parts + i * 0x250; f(p);
        if (depth < 4) EachPart(*(uint8_t**)(p + 0x1B0), p[0x22C], f, depth + 1);
    }
}
// The models of the colours a truck does not wear: the game lets go of a container's models once the car is made, all but those in use, and a part given
// a model that is gone shows nothing (paint1, 2026-12-25). So every model of ours is held from its creation (CModel::CreateResource, any thread) for HOLD_MS, and
// after that only the colours the trucks around wear.
struct Held { char name[96]; char family[24]; void* count; ULONGLONG at; int colour; };      // count: boost's sp_counted_base (uses +8, weak +0xC)
static const ULONGLONG HOLD_MS = 30000;
static Held g_held[128]; static SRWLOCK g_heldLock = SRWLOCK_INIT;
static bool Ours(const char* path, char (&name)[96], char (&family)[24], int& which) {      // models/.../a00_vh_canaltruck_cab_c1.lod, ..._cab_c1_lod1.rbn
    const char* file = path ? strstr(path, "a00_vh_") : nullptr; const char* end = file ? strchr(file + 7, '_') : nullptr; if (!end || end - file - 7 >= (int)sizeof family || strlen(file) >= sizeof name) return false;
    bool colour = false; for (const char* c = end; (c = strstr(c, "_c")) != nullptr; c += 2) if (c[2] >= '1' && c[2] <= '0' + COLOURS && (c[3] == '.' || c[3] == '_')) { colour = true; which = c[2] - '0'; }
    if (!colour) return false;
    strcpy_s(name, file); memcpy(family, file + 7, end - file - 7); family[end - file - 7] = 0; return true;
}
static void LetGo(void* count) {                         // boost::shared_ptr's release
    if (InterlockedDecrement((volatile LONG*)((uint8_t*)count + 8))) return;
    (*(void (***)(void*))count)[1](count);
    if (!InterlockedDecrement((volatile LONG*)((uint8_t*)count + 0xC))) (*(void (***)(void*))count)[2](count);
}
static bool Store(Held& h) {                             // takes over one use of h.count
    void* old = nullptr; Held* room = nullptr; h.at = GetTickCount64(); AcquireSRWLockExclusive(&g_heldLock);
    for (Held& x : g_held) { if (!x.count) { if (!room) room = &x; } else if (!strcmp(x.name, h.name)) { old = x.count; room = &x; break; } }      // the newest of each name: the game's cache knows only that one (MadMaxMP, proto23c)
    if (room) *room = h; else old = h.count;
    ReleaseSRWLockExclusive(&g_heldLock); if (old) LetGo(old); return room != nullptr;
}
static void Hold(void** out, const uint8_t* name) {      // from the host's hook on CModel::CreateResource (the Chariot's mines have it too): the shared_ptr made, its path
    __try {
        Held h = {};
        if (out && out[0] && out[1] && Ours(Text(name), h.name, h.family, h.colour)) {
            h.count = out[1]; InterlockedIncrement((volatile LONG*)((uint8_t*)h.count + 8)); Store(h);
            static volatile LONG n; const LONG k = InterlockedIncrement(&n); if (Say && (k == 1 || k % 50 == 0)) Say("paint: %ld models of the colours held (%s)", k, h.name);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static bool Have(const char* model) {                    // ..._cab_c2.model_xml: is ..._cab_c2.lod held?
    const char* file = strstr(model, "a00_vh_"); const char* dot = file ? strrchr(file, '.') : nullptr; if (!dot) return false;
    bool have = false; AcquireSRWLockShared(&g_heldLock);
    for (const Held& x : g_held) if (x.count && !strncmp(x.name, file, dot - file) && !strcmp(x.name + (dot - file), ".lod")) { have = true; break; }
    ReleaseSRWLockShared(&g_heldLock); return have;
}

// ---- the enemies' second paint
typedef void** (*CreateFn)(void** ret, const void* name, int a, void* data, unsigned size, unsigned b);
static CreateFn Create;                                  // CModel::CreateResource, past the host's hook (the host sets it)
struct Raw { char name[128]; uint8_t* data; unsigned size; int a; unsigned b; };
static Raw g_raw[640]; static volatile LONG g_raws; static SRWLOCK g_rawLock = SRWLOCK_INIT;
static const char* const PAINTS[] = { "a00_vh_scrotuslight_dif.ddsc", "a00_vh_scrotusmedium_dif.ddsc", "a00_vh_scrotusheavy_dif.ddsc", "a00_vh_gastownmedium_dif.ddsc", "a00_vh_gastownheavy_dif.ddsc",
    "a00_vh_roadkilllight_dif.ddsc", "a00_vh_roadkill_medium_dif.ddsc", "a00_vh_roadkillheavy_dif.ddsc" };
static bool Faction(const char* family) { return !strncmp(family, "scrotus00", 9) || !strncmp(family, "gastown00", 9) || !strncmp(family, "roadkill00", 10); }
static uint8_t* Find(uint8_t* at, uint8_t* end, const char* what) { const size_t n = strlen(what); for (; at + n <= end; at++) if (*at == (uint8_t)*what && !memcmp(at, what, n)) return at; return nullptr; }

// from the host's hook on CModel::CreateResource: the bytes of the enemies' bodywork, once a session
static void Keep(const uint8_t* path, int a, const void* data, unsigned size, unsigned b) {
    __try {
        const char* n = Text(path); const char* f = n ? strstr(n, "a00_vh_") : nullptr;
        if (!A || !f || !data || size < 16 || size > 65536 || strlen(n) >= sizeof g_raw[0].name) return;
        if (!Faction(f + 7) || strstr(f, "_db") || strstr(f, "_c2") || strstr(f, "barrels")) return;
        const char* dot = strrchr(f, '.'); if (!dot || (strcmp(dot, ".lod") && strcmp(dot, ".rbn"))) return;
        AcquireSRWLockExclusive(&g_rawLock); bool known = g_raws >= (LONG)_countof(g_raw); for (LONG i = 0; i < g_raws && !known; i++) known = !strcmp(g_raw[i].name, n);
        if (!known) if (uint8_t* copy = (uint8_t*)HeapAlloc(GetProcessHeap(), 0, size)) {
            memcpy(copy, data, size); Raw& r = g_raw[g_raws]; strcpy_s(r.name, n); r.data = copy; r.size = size; r.a = a; r.b = b; InterlockedIncrement(&g_raws);
        }
        ReleaseSRWLockExclusive(&g_rawLock);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
struct Name { const char* text; uint64_t pad, size, room; };      // a std::string on the heap, to read
static bool Make(const Raw& r, const char* name, uint8_t* data, unsigned size) {
    void* made[2] = {}; Name n = { name, 0, strlen(name), strlen(name) | 15 }; Held h = {};
    Create(made, &n, r.a, data, size, r.b);
    if (!made[0] || !made[1] || !Ours(name, h.name, h.family, h.colour)) return false;
    h.count = made[1]; return Store(h);                  // the use CreateResource gave
}
// base = models/.../a00_vh_scrotus001light_v001: its models again as <base>_c2, painted with the other half of the texture. Game thread
static bool Second(const char* base) {
    if (!Create) return false;
    const size_t bn = strlen(base); int painted = 0; const Raw* lod = nullptr; const LONG n = g_raws; char name[160];
    for (LONG i = 0; i < n; i++) {
        const Raw& r = g_raw[i]; if (strncmp(r.name, base, bn)) continue;
        if (!strcmp(r.name + bn, ".lod")) { lod = &r; continue; }
        if (strncmp(r.name + bn, "_lod", 4) || strcmp(strrchr(r.name, '.'), ".rbn")) continue;
        static uint8_t copy[65536]; memcpy(copy, r.data, r.size);
        for (const char* p : PAINTS) for (uint8_t* at = copy; (at = Find(at, copy + r.size, p)) != nullptr; at++) {      // ... U V <count> <length> "textures/.../<p>"
            uint8_t* s = at; while (s > copy + 12 && s[-1] >= ' ' && s[-1] < 0x7F) s--;
            float* v = (float*)(s - 12); if (s <= copy + 16 || *(uint32_t*)(s - 4) < strlen(p) || *(uint32_t*)(s - 4) > 200 || *v != 0.f) continue;
            *v = 0.5f; painted++;
        }
        sprintf_s(name, "%s_c2%s", base, r.name + bn); if (!Make(r, name, copy, r.size)) return false;
    }
    if (!lod || !painted) return false;                  // not a painted part, or its bytes were never seen
    static char text[8192]; unsigned out = 0;            // the .lod is a list of the .rbn's names
    for (const char *c = (const char*)lod->data, *e = c + lod->size; c < e && out < sizeof text - 8;) {
        if (c + bn + 4 < e && !strncmp(c, base, bn) && !strncmp(c + bn, "_lod", 4)) { out += sprintf_s(text + out, sizeof text - out, "%s_c2", base); c += bn; } else text[out++] = *c++;
    }
    sprintf_s(name, "%s_c2.lod", base); return Make(*lod, name, (uint8_t*)text, out);
}

struct Enemy { uint8_t* volatile v; volatile ULONGLONG seen; void* chassis; ULONGLONG since; char family[24]; int state; const uint32_t* tags; };      // 0 new, 1 left as it is, 2 painted
static Enemy g_enemies[48]; static volatile LONG g_anyChosen;
static void AnyChosen() { LONG n = 0; for (const Choice& c : g_choices) n += c.enemy && c.colour == 2; g_anyChosen = n; }
static void Car(uint8_t* v) {                            // every vehicle, from its update (any thread)
    if (!A || !g_anyChosen) return;
    const ULONGLONG now = GetTickCount64();
    for (Enemy& e : g_enemies) if (e.v == v) {
        // not updated for a while: a pause, or another car at the same address (even its chassis' address comes back)
        if (now - e.seen > 700 && e.since && (*(const uint32_t* const*)(v + 0x10) != e.tags || g_lastAt > e.since)) { e.state = 0; e.since = 0; }
        e.seen = now; return;
    }
    for (Enemy& e : g_enemies) if (!e.v && !InterlockedCompareExchangePointer((PVOID volatile*)&e.v, v, nullptr)) { e.seen = now; return; }
}
static void Forget(Enemy& e) { e.since = 0; e.chassis = nullptr; e.family[0] = 0; e.state = 0; e.v = nullptr; }

static void Tidy(ULONGLONG now) {                        // once a frame, game thread: at most one model is let go
    void* gone = nullptr; static char name[96]; int left = 0; AcquireSRWLockExclusive(&g_heldLock);
    for (Held& x : g_held) {
        if (!x.count) continue; left++;
        if (gone || now - x.at < HOLD_MS) continue;
        bool worn = false; for (const Truck& t : g_trucks) worn = worn || (t.v && t.colour == x.colour && !strcmp(t.family, x.family));
        for (const Enemy& e : g_enemies) worn = worn || (e.v && e.state == 2 && x.colour == 2 && !strcmp(e.family, x.family));
        if (!worn) { gone = x.count; strcpy_s(name, x.name); x.count = nullptr; left--; }
    }
    ReleaseSRWLockExclusive(&g_heldLock);
    static int n; if (gone) { LetGo(gone); n++; } else if (n) { Say("paint: %d models nobody wears let go (the last %s), %d held", n, name, left); n = 0; }
}
static int Put(uint8_t* v, int colour) {                 // -> how many parts changed
    int n = 0, bad = 0;
    auto one = [&](uint8_t* p) {
        char name[260]; const char* now = Text(p + 0x40); const char* d = Digit(now);
        if (!d || *d == '0' + colour || strcpy_s(name, now)) return;
        char* at = name + (d - now); *at = (char)('0' + colour);
        const bool damaged = (p[0x22F] & 4) != 0;        // it shows its damaged model: only the name for when it is mended
        if (!Have(name)) { bad++; return; }              // it keeps what it wears rather than vanish
        if (!damaged) ((void (*)(void*, const char*))A->SetModel)(p, name);
        ((void (*)(void*, const char*))A->SetName)(p, name); n++;
    };
    EachPart(*(uint8_t**)(v + 0x640), v[0x648], one);
    if (bad) Say("paint: %d parts keep their colour, the other model is not there", bad);
    return n;
}
static void Family(uint8_t* v, char (&out)[24]) {        // "canaltruck" of .../a00_vh_canaltruck_cab_c1.model_xml
    out[0] = 0;
    auto one = [&](uint8_t* p) {
        const char* name = Text(p + 0x40); const char* a = out[0] || !Digit(name) ? nullptr : strstr(name, "a00_vh_"); const char* b = a ? strchr(a + 7, '_') : nullptr;
        if (b && b - a - 7 < (int)sizeof out) { memcpy(out, a + 7, b - a - 7); out[b - a - 7] = 0; }
    };
    EachPart(*(uint8_t**)(v + 0x640), v[0x648], one);
}

static float Hour() { const uint8_t* c = *(const uint8_t* const*)A->Clock; const float h = c ? *(const float*)(c + 0x28) : 12.f; return h >= 0.f && h <= 24.f ? h : 12.f; }
static uint32_t Territory(const float* at, uint32_t* region = nullptr) {
    uint32_t names[2] = {}; const float p[4] = { at[0], at[1], at[2], 0.f };
    const bool in = ((bool (*)(const float*, uint32_t*))A->Region)(p, names); if (region) *region = in ? names[0] : 0; return in ? names[1] : 0;
}
// chances of black, prime and steel: every territory has a colour of its own (HOUSES), black comes out at night
struct House { uint32_t territory; int colour; };
static const House HOUSES[] = {
    { 0x83809F70, 3 }, { 0xE2A5A1E5, 3 },                // the south's middle, the east: Raw Steel
    { 0xDFCAC94E, 2 }, { 0x581B5C42, 2 },                // the south-west, the far south: Racing Paint
    { 0xCDCE7091, 1 }, { 0x7498D8F1, 1 },                // the west and the north, towards Gas Town: Black Tar
};
static unsigned Dice() { static unsigned s; if (!s) { LARGE_INTEGER q; QueryPerformanceCounter(&q); s = (unsigned)q.QuadPart | 1; } s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
static int ByPlace(uint8_t* v) {
    const float* m = (const float*)(v + 0x208); uint32_t region; const uint32_t where = Territory(m + 12, &region); const float hour = Hour();
    int w[COLOURS + 1] = { 0, 2, 2, 2 };
    for (const House& h : HOUSES) if (h.territory == where) w[h.colour] += 5;
    if (hour < 5.5f || hour > 19.f) w[1] += 4;
    int r = Dice() % (w[1] + w[2] + w[3]), c = 1; while (r >= w[c]) r -= w[c++];
    Say("paint: at %.0f %.0f, region %08X, territory %08X, %.1f h -> %s", m[12], m[14], region, where, hour, NAMES[c]); return c;
}

static int (*g_enemys)(const char* family);              // from the host: the paint drawn for a convoy's leader that has just appeared (convoy/road.h), 0 = none
static int Mine(const char* family) { for (const Choice& c : g_choices) if (!c.enemy && !strcmp(c.family, family)) return c.colour; return 0; }
static void Show(Truck& t, int colour, const char* why) {
    const char* called = NAMES[colour]; for (const Choice& c : g_choices) if (!c.enemy && !strcmp(c.family, t.family)) called = c.names[colour];
    const int n = Put(t.v, colour); t.colour = colour; Say("paint: %s %p %s (%s), %d parts changed", t.family, t.v, called, why, n);
}
static void ShowEnemys(Truck& t, const char* why) { const int drawn = g_enemys ? g_enemys(t.family) : 0; Show(t, drawn ? drawn : ByPlace(t.v), drawn ? "drawn with its convoy" : why); }
static void Gone(void* chassis) { GoneTruck(chassis); for (Enemy& e : g_enemies) if (e.v && e.chassis == chassis) Forget(e); }

// The collection's car: nobody drives it when it appears, and it has the car's tag (tags u32* +0x10, count +0x18: archangels.cpp, GetRaceTrophyId). The three Spotters share a body
static const Choice* Which(const uint8_t* v, const char* family) {
    const uint32_t* tags = *(const uint32_t* const*)(v + 0x10); const int n = v[0x18]; const Choice* one = nullptr; int same = 0;
    for (const Choice& c : g_choices) if (c.enemy) for (int i = 0; tags && i < n; i++) if (tags[i] == c.id) return &c;      // whatever its bodywork: a Metal Grinder comes as 001medium or 002medium (enemy2)
    for (const Choice& c : g_choices) if (c.enemy && !strcmp(c.family, family)) { same++; one = &c; }
    if (same > 1) for (const Choice& c : g_choices) if (c.enemy && c.id == g_last && !strcmp(c.family, family)) return &c;
    return same == 1 ? one : nullptr;
}
static void Dress(Enemy& e, const char* why) {
    char body[64] = {}; int n = 0, not_ = 0;
    auto family = [&](uint8_t* p) {
        const char* a = body[0] ? nullptr : strstr(Text(p + 0x40), "a00_vh_"); if (!a || !Faction(a + 7)) return;
        const char* b = strchr(a + 7, '_'); if (b && b - a - 7 < (int)sizeof e.family) { memcpy(body, a + 7, b - a - 7); body[b - a - 7] = 0; }
    };
    EachPart(*(uint8_t**)(e.v + 0x640), e.v[0x648], family); e.state = 1; if (!body[0]) return;
    const Choice* c = Which(e.v, body); if (!c || c->colour != 2) { static int k; if (++k < 60) Say("paint: a car of %s %p (%s): %s", body, e.v, why, c ? "its first colour" : "none of ours"); return; }
    auto one = [&](uint8_t* p) {
        const char* now = Text(p + 0x40); const char* dot = strrchr(now, '.'); const char* a = strstr(now, "a00_vh_"); const size_t bn = strlen(body);      // the folder has the family's name too
        if (!a || !dot || strncmp(a + 7, body, bn) || a[7 + bn] != '_') return;
        if (Digit(now)) { n++; return; }                 // painted before
        char base[200], name[260]; if (dot - now >= (int)sizeof base) return; memcpy(base, now, dot - now); base[dot - now] = 0;
        sprintf_s(name, "%s_c2%s", base, dot); if (!Have(name) && !Second(base)) { not_++; return; }
        const bool damaged = (p[0x22F] & 4) != 0; if (!damaged) ((void (*)(void*, const char*))A->SetModel)(p, name);
        ((void (*)(void*, const char*))A->SetName)(p, name); n++;
    };
    EachPart(*(uint8_t**)(e.v + 0x640), e.v[0x648], one);
    if (n) { strcpy_s(e.family, body); e.state = 2; }
    Say("paint: %s %p %s (%s), %d parts painted, %d others", c->trophy, e.v, c->names[2], why, n, not_);
}
static void Enemies(ULONGLONG now) {
    Enemy* old = nullptr; int room = 0;
    for (Enemy& e : g_enemies) {
        if (!e.v) { room++; continue; }
        if (!old || e.seen < old->seen) old = &e;
        __try {
            if (!Alive(e.v)) { if (now - e.seen > 1000) Forget(e); continue; }
            void* chassis = *(void**)(e.v + 0x1648); if (e.since && chassis != e.chassis) { uint8_t* v = e.v; Forget(e); Car(v); continue; }
            if (!e.since) { e.since = now; e.chassis = chassis; e.tags = *(const uint32_t* const*)(e.v + 0x10); }
            if (e.state || now - e.seen > 500 || now - e.since < 200) continue;      // (its driver may still be on the way)
            if (((bool (*)(void*))A->IsAI)(e.v)) { e.state = 1; continue; }
            const bool asked = g_lastAt && now - g_lastAt < 90000;      // it comes from the selection screen: painted at once
            if (asked || now - e.since > 2500) Dress(e, asked ? "just chosen" : "nobody in it");
        } __except (EXCEPTION_EXECUTE_HANDLER) { static int n; Say("paint: fault at a car"); e.state = 1; if (++n > 5) g_anyChosen = 0; }
    }
    if (!room && old && now - old->seen > 3000) Forget(*old);
}
static void Frame() {                                    // once a frame, game thread
    if (!A) return;
    const ULONGLONG now = GetTickCount64(); Room(now); Enemies(now); Tidy(now);
    for (Truck& t : g_trucks) {
        if (!t.v) continue;
        __try {
            if (!Alive(t.v)) { if (now - t.seen > 1000) Forget(t); continue; }
            if (now - t.seen > 500) continue;            // not updated now: far away, or paused; it keeps its colour
            void* chassis = *(void**)(t.v + 0x1648);
            if (t.since && chassis != t.chassis) { uint8_t* v = t.v; Forget(t); Seen(v); continue; }
            if (!t.since) {
                Family(t.v, t.family); t.since = now; t.chassis = chassis; t.ai = ((bool (*)(void*))A->IsAI)(t.v);
                if (!t.family[0]) continue;              // a container without colours
                if (t.ai) { ShowEnemys(t, "the place's"); continue; }
                const int mine = Mine(t.family); Show(t, mine ? mine : ByPlace(t.v), mine ? "the player's" : "the place's");
            } else if (t.family[0] && !t.ai && now - t.since < 3000 && ((bool (*)(void*))A->IsAI)(t.v)) {      // its driver came after it
                t.ai = true; ShowEnemys(t, "the place's, an enemy's");
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) { static int n; Say("paint: fault"); Forget(t); if (++n > 5) A = nullptr; }
        if (!A) return;
    }
}

static void Init(SayFn say, uint32_t (*hash)(const char*), uint32_t stamp, int key, const char* ini) {
    Say = say; g_key = key; strcpy_s(g_ini, ini);
    for (auto& b : BUILDS) if (b.stamp == stamp) A = &b;
    if (!A) { Say("paint: unknown game version, off"); return; }
    for (int i = 0; i < 4; i++) if (*(const uint64_t*)(&A->SetModel)[i] != A->first[i]) { Say("paint: the game's code differs at %llX, off", (unsigned long long)(&A->SetModel)[i]); A = nullptr; return; }
    for (Choice& c : g_choices) {
        char t[80]; sprintf_s(t, "%s_name", c.trophy); c.id = hash(c.trophy); c.name = hash(t);
        for (int i = 0; i <= COLOURS; i++) if (c.names[i]) { sprintf_s(t, "%s_name_colour%d", c.trophy, i); c.shown[i] = hash(t); }
        const int usual = c.enemy || !strcmp(c.trophy, "canal_truck") || !strcmp(c.trophy, "war_rig") ? 1 : 3;      // as their pictures: the cars as the game has them, the Rustlung in steel, the motorcycle in rust
        const int k = (int)GetPrivateProfileIntA("Paint", c.trophy, usual, g_ini); c.colour = k >= 0 && k <= COLOURS && c.names[k] ? k : usual;
    }
    AnyChosen(); Say("paint: ready, key %02X", key);
}
#if PAINT_LOG
static void Map() {                                      // the territories over the map, once (test builds)
    static bool done; if (!A || done) return; done = true;
    __try { for (int z = -9000; z <= 9000; z += 1500) { char line[400]; int n = 0; for (int x = -9000; x <= 9000; x += 1500) { const float p[3] = { (float)x, 400.f, (float)z }; n += sprintf_s(line + n, sizeof line - n, "%08X ", Territory(p)); } Say("paint map z %5d: %s", z, line); } }
    __except (EXCEPTION_EXECUTE_HANDLER) { Say("paint map: fault"); }
}
#endif
}
