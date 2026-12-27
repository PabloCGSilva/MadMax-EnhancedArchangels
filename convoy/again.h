// Our own convoys come back, as Enhanced Convoys brings the game's 14 back: a destroyed one's container keeps the flag "wrecked" (saved with the game). The game's graph
// then waits for Max to take the hood ornament, crosses the route out on the map and ends in state 4; ours have no ornament, so theirs waits in state 2 for good (test
// again1, 2026-12-26), and the route stayed open on the map (Pablo, 2026-12-26): crossed out here as soon as the truck is destroyed.
// Once Max is away: the flag cleared, the graph to state 0 (the game lets go of the old one and builds it anew: CGraphScriptGameObject::UpdatePostSim), back into the
// update queue, the route on the map no longer crossed out.
// GOG and Steam (fixed addresses, checked first): in any other version a destroyed convoy stays destroyed, as in the game.
#pragma once
namespace again {
typedef void (*SayFn)(const char*, ...);
struct Convoy { const char* name; uint64_t container, graph, mover, cache; unsigned route; int state; bool found, wrecked, armed; int idle; float left; int trace, why; };
// tools/carbodies/convoy/build_convoy.py makes these ids out of the convoy's name; field 30E81847 of the graph = the route
static Convoy g_convoys[] = {
    { "The Heights", 0x07FFBFF4, 0x2A509E51, 0xB24F68EB, 0x72153503, 0x488EC1E5, -1 },      // worldrepop_convoy2w
    { "Knit Sack", 0x4C8C1C04, 0x85C26B9F, 0x6F4F8020, 0x89A60CD2, 0x3AC0E654, -1 },        // worldrepop_convoy3
    { "Rot 'n' Rusties", 0x71D317C1, 0x9547297A, 0x027D6937, 0xA03CF86D, 0xBBA26BD1, -1 },  // worldrepop_convoy4
    { "The Dunes", 0xA3081DC1, 0xE6AE2444, 0xFB8A933E, 0xA630A4EB, 0x6544C23C, -1 },        // worldrepop_convoy5
};
struct Addresses {
    uint32_t stamp; uintptr_t FIND, UNCROSS, STATE;                     // CGameObject::FindOptional(id, shared_ptr&), GameGuiSetConvoyRouteWrecked(route, bool), CGraphScriptGameObject::SetState
    uint64_t FIND_IS, UNCROSS_IS, STATE_IS;                             // their first bytes
    uintptr_t ROUTES;                                                   // the map's list of routes (begin, end; 0x30 bytes each: name, bit 1 of +0x28 = crossed out)
    uintptr_t PLACE;                                                    // CRoadMover: where it is (tests)
};
static const Addresses BUILDS[] = {
    { 0x566520B2, 0x1406B8900, 0x14022FA10, 0x14027F240, 0x70EC834857C48B48ULL, 0x4C014E5929058B4CULL, 0x83485708245C8948ULL, 0x141715338, 0x14033CD00 },
    { 0x5628A448, 0x142310240, 0x141DEF3C0, 0x141E43D00, 0x70EC834857E08948ULL, 0x4CFFA09779058B4CULL, 0x83485708245C8948ULL, 0x1417F8B38, 0x141F1C670 },
};
static const Addresses* A;                                              // of the running game
static const unsigned CHOREOGRAPHER = 2496881151u;                      // graphs/convoys/convoy_choreographer.gsrc
static const float AWAY = 2000.f, SOONEST = 180.f, LATEST = 480.f;      // m and s, Enhanced Convoys' own
static SayFn Say; static bool g_on; static int g_after = -1;            // [Tests] ConvoyAgain=<s>: a fixed wait, 700 m are enough

static uint8_t* Object(uint64_t id) {
    void* p[2] = {}; if (!((bool (*)(uint64_t, void**))A->FIND)(id, p)) return nullptr;
    if (p[1]) InterlockedDecrement((volatile long*)((uint8_t*)p[1] + 8));      // the world keeps its own reference
    return (uint8_t*)p[0];
}
static void Cross(const Convoy& c, bool on) {                             // the convoy's route on the map: crossed out or not
    if (*(const uint64_t*)A->UNCROSS != A->UNCROSS_IS) return;
    ((void (*)(const unsigned*, bool))A->UNCROSS)(&c.route, on);
    const uint8_t *r = *(const uint8_t* const*)A->ROUTES, *e = *(const uint8_t* const*)(A->ROUTES + 8); while (r < e && *(const unsigned*)r != c.route) r += 0x30;
    Say("our convoy %s: its route is %s", c.name, r >= e ? "not on the map" : (r[0x28] & 2) ? "crossed out on the map" : "open on the map");
}
static void Update(uint8_t* object) { ((void (*)(void*))(*(void***)object)[0x138 / 8])(object); }      // CGameObject::AddToUpdate
static void Trace(Convoy& c, const uint8_t* graph, const float* max) {            // tests: where the convoy is while it is not spawned (CRoadMover) and which nodes of its graph run
    if (++c.trace % 10) return;
    uint8_t* m = Object(c.mover); alignas(16) float world[16] = {}; char nodes[160] = ""; int k = 0;
    if (const uint8_t* p = *(const uint8_t* const*)(graph + 0xF0)) for (const uint16_t *a = *(const uint16_t* const*)(p + 0x40), *e = *(const uint16_t* const*)(p + 0x48); a < e && k < 140; a++) k += snprintf(nodes + k, sizeof nodes - k, " %u", *a);
    if (!m) { Say("our convoy %s: no mover, nodes%s", c.name, nodes); return; }
    ((bool (*)(void*, float*))A->PLACE)(m, world); const float* at = world + 12; const float dx = at[0] - max[0], dz = at[2] - max[2];
    Say("our convoy %s: at %.0f %.0f, %.0f m from Max, edge %u, state %d, graph %p, nodes%s", c.name, at[0], at[2], sqrtf(dx * dx + dz * dz), *(const uint16_t*)(m + 0x1A8), *(const int*)(graph + 0xE0), graph, nodes);
}
#if TANKER_LOG                                                             // tests: why the game refuses a vehicle, and the stretch of the route the mover is on
typedef bool (*PossibleFn)(void*, const uint8_t*, const float*, uint8_t*); static PossibleFn Possible_orig;      // CSpawnedEntityHandler::IsSpawnPossible(info, where, results)
static bool Possible_hook(void* handler, const uint8_t* info, const float* where, uint8_t* r) {
    const bool ok = Possible_orig(handler, info, where, r); static volatile LONG n;
    if (!ok && InterlockedIncrement(&n) < 400) __try {
        const float* me = (const float*)((const uint8_t*)handler + 0x150); const float dx = me[0] - where[0], dy = me[1] - where[1], dz = me[2] - where[2];
        Say("spawn refused: reasons %02X (1 resources, 2 loading, 4 too far, 0 people or vehicles), at %.0f %.0f %.0f, %.0f m of %.0f, priority %u, people %u, vehicles %u, room %u %u, sets %02X %02X %02X %02X",
            r[0], where[0], where[1], where[2], sqrtf(dx * dx + dy * dy + dz * dz), sqrtf(*(const float*)(info + 8)), info[0x4C], info[0x54], info[0x55], r[8], r[9], info[0x58], info[0x59], info[0x5A], info[0x5B]);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return ok;
}
typedef bool (*InsideFn)(const uint8_t*, const float*, uint64_t, const float*); static InsideFn Inside_orig;      // CRoadPathCache::InsideRequestExtents(where, leg, margin)
static bool Inside_hook(const uint8_t* cache, const float* at, uint64_t leg, const float* margin) {
    const bool in = Inside_orig(cache, at, leg, margin); static bool was; static uint64_t old = ~0ull; static ULONGLONG told; const ULONGLONG now = GetTickCount64();
    if (cache == Object(g_convoys[0].cache) && (in != was || leg != old || now - told > 5000)) __try {
        const float* b = (const float*)((*(const uint8_t* const* const*)(cache + 0xD0))[leg] + 0x78); const uint8_t* m = Object(g_convoys[0].mover);
        Say("route check: %s, leg %llu of %llu, edge %u t %.2f way %.0f, asked for %.0f %.0f %.0f margin %.0f %.0f %.0f, box %.0f %.0f %.0f to %.0f %.0f %.0f", in ? "in" : "OUT", leg, *(const uint64_t*)(cache + 0xD8),
            m ? *(const uint16_t*)(m + 0x1A8) : 0, m ? *(const float*)(m + 0x198) : 0.f, m ? *(const float*)(m + 0x19C) : 0.f, at[0], at[1], at[2], margin[0], margin[1], margin[2], b[0], b[1], b[2], b[3], b[4], b[5]);
        was = in; old = leg; told = now;
    } __except (EXCEPTION_EXECUTE_HANDLER) { static int n; if (n++ < 5) Say("route check: leg %llu cannot be read", leg); }
    return in;
}
static void Why(Convoy& c, const float* max) {
    if (++c.why % 5) return;
    uint8_t *m = Object(c.mover), *k = Object(c.cache); if (!m || !k) return;
    const uint64_t leg = *(const uint64_t*)(m + 0x1A0); if (leg > 64) { Say("our convoy %s: leg %llu", c.name, leg); return; }
    const float* b = (const float*)((*(const uint8_t* const* const*)(k + 0xD0))[leg] + 0x78);
    Say("our convoy %s: leg %llu, box %.0f %.0f %.0f to %.0f %.0f %.0f, Max at %.0f %.0f %.0f", c.name, leg, b[0], b[1], b[2], b[3], b[4], b[5], max[0], max[1], max[2]);
}
#endif
static void Look(Convoy& c, float dt, const float* max) {
    uint8_t *box = Object(c.container), *graph = Object(c.graph);
    if (!box || !graph || *(unsigned*)(graph + 0xF8) != CHOREOGRAPHER || (box[0x118] & ~3)) { c.armed = false; return; }
    const bool wrecked = box[0x118] & 1; int& state = *(int*)(graph + 0xE0); const float* at = (const float*)(box + 0xD8) + 12;
    if (!c.found || wrecked != c.wrecked || state != c.state) Say("our convoy %s: %s, graph state %d, last wreck at %.0f %.0f", c.name, wrecked ? "destroyed" : "alive", state, at[0], at[2]);
    if (wrecked && !(c.found && c.wrecked)) Cross(c, true);                 // the game does it only after the hood ornament is taken
    c.found = true; c.wrecked = wrecked; c.state = state; if (g_after >= 0) Trace(c, graph, max);
#if TANKER_LOG
    if (g_after >= 0) Why(c, max);
#endif
    if (!wrecked) {
        c.armed = false;
        c.idle = !state && !*(void**)(graph + 0xF0) ? c.idle + 1 : 0;
        if (c.idle >= 2) { c.idle = 0; Update(graph); Say("our convoy %s: its graph stood still, back into the queue", c.name); }
        return;
    }
    if (state != 4 && state != 2) { c.armed = false; return; }
    if (!c.armed) { c.armed = true; c.left = g_after >= 0 ? (float)g_after : SOONEST + (LATEST - SOONEST) * rand() / RAND_MAX; Say("our convoy %s: comes back in %.0f s", c.name, c.left); }
    c.left -= dt; const float dx = max[0] - at[0], dz = max[2] - at[2];
    if (c.left > 0.f || ((at[0] || at[2]) && dx * dx + dz * dz < (g_after < 0 ? AWAY * AWAY : 700.f * 700.f))) return;
    box[0x118] &= ~1; ((void (*)(void*, int))A->STATE)(graph, 0); Update(graph); c.armed = false;
    Cross(c, false);
    Say("our convoy %s: back, Max %.0f m from the wreck", c.name, sqrtf(dx * dx + dz * dz));
}
static void Init(SayFn say, uint32_t stamp, int after) {
    for (const Addresses& b : BUILDS) if (b.stamp == stamp) A = &b;
    Say = say; g_after = after; srand(GetTickCount());
    __try { g_on = A && *(const uint64_t*)A->FIND == A->FIND_IS && *(const uint64_t*)A->STATE == A->STATE_IS; } __except (EXCEPTION_EXECUTE_HANDLER) { g_on = false; }
#if TANKER_LOG
    if (g_on && g_after >= 0 && stamp == 0x566520B2 && *(const uint64_t*)0x14054EE00 == 0x74894810245C8948ULL) { MH_STATUS h = MH_CreateHook((LPVOID)0x14054EE00, (LPVOID)Possible_hook, (LPVOID*)&Possible_orig); if (h == MH_OK) h = MH_EnableHook((LPVOID)0x14054EE00); Say("tests: refused spawns are told: %s", MH_StatusToString(h));
        h = MH_CreateHook((LPVOID)0x14008E360, (LPVOID)Inside_hook, (LPVOID*)&Inside_orig); if (h == MH_OK) h = MH_EnableHook((LPVOID)0x14008E360); Say("tests: route checks are told: %s", MH_StatusToString(h)); }
#endif
    if (!g_on) Say("our convoys: unknown game code, a destroyed one stays destroyed");
}
static void Frame(const uint8_t* max) {                                 // once a second of play, from the game's own thread; max = his CCharacter, whose place is at +0x208
    static ULONGLONG last; static float t; const ULONGLONG now = GetTickCount64(); const float dt = last ? (now - last) / 1000.f : 0.f; last = now;
    if (!g_on || !max || (t += dt < 0.5f ? dt : 0.f) < 1.f) return;
    __try { for (Convoy& c : g_convoys) Look(c, t, (const float*)(max + 0x208)); } __except (EXCEPTION_EXECUTE_HANDLER) { g_on = false; Say("our convoys: fault, left alone from now on"); }
    t = 0.f;
}
}
