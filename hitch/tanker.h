// The War Rig's tanker (tools/carbodies/build_tanker.py, container a00_vehicle_empty_wartanker.ee), a vehicle of its own without a driver. One key in the
// War R.I.P.'s cab calls it, lets it go and hitches it again: the game's spawn system makes it, hitch.h holds its king pin to the truck. While it hangs there
// the chase camera stands farther back (added where the game cuts its distance to what is free) and looks through it (its ray filter, as for the player's car).
#pragma once
#include "hitch.h"
#ifndef TANKER_LOG
#define TANKER_LOG 0                                     // 1: how the pair does, once a second
#endif

namespace tanker {
using moto::Mat4;
typedef void (*SayFn)(const char*, ...);
static SayFn Say;

struct Addresses {
    uint32_t stamp; const hitch::Addresses* link;
    uintptr_t InfoCtor, InfoDtor;                        // SSpawnInstanceInfo: ids at +0, +4, distance squared at +8, resource type at +0x4C
    uintptr_t SetFile;                                   // SSpawnInstanceInfo: its container (path of the .ee)
    uintptr_t Spawn;                                     // SpawnSystemSpawn(info, matrix)
    uintptr_t NewId, Status, Despawn, Objects;           // SpawnSystemGetNewSpawnId, ..GetStatus (4 = there), ..Despawn, ..GetGameObjects(id, vector*)
    uintptr_t OnRayHit, ShouldIgnore;                    // CCCameraCollisionRaycastFilter: does the camera collide with this; is it that object or a part of it
    uintptr_t CastRay;                                   // CPhysicsSystem::CastRay
    uintptr_t Collide;                                   // CCameraCollisionModifier::ProcessCameraContext: the chase camera's distance now at +0x80
    uint64_t first[12];                                  // the first bytes of InfoCtor..Collide
    uintptr_t IsAI, WeaponOn, WeaponOff;                 // CVehicle::IsAIVehicle, ActivateBuiltinWeapon / DeactivateBuiltinWeapon(const CHashString*): every flame handler
                                                         // of the car registered as "flame_pipe" (flame_handler.xpy, register_as_vehicle_activated_weapon)
    uintptr_t Flame;                                     // CFlameObject's vtable; +0x310 = it burns
    uint64_t more[3];                                    // the first bytes of IsAI..WeaponOff
    uintptr_t Share; uint64_t share;                     // CVehicle::SetHealthPercentage(0..1): through the car's own health script, as damage in play; its first bytes
    uintptr_t Play;                                      // CEffectSpawner::Play; PLAY_IS = its first bytes, alike in both
    uintptr_t Places; uint64_t places;                   // CCarCombatMap::UpdatePointTransforms; its first bytes
    uintptr_t FlameOn, FlameOff; uint64_t flame;         // CFlameObject::Activate, Deactivate (its effect and what it burns); the first bytes of both
};
static const uint64_t PLAY_IS = 0x7481B60F28EC8348ULL;
static const Addresses BUILDS[] = {
    { 0x566520B2, &hitch::GOG, 0x1402E19D0, 0x1402E2320, 0x140548C60, 0x140562EB0, 0x1405099D0, 0x140530420, 0x140530400, 0x140530460, 0x14045C7B0, 0x14045C630, 0x140849180, 0x1400BE080,
      { 0x83485708244C8948ULL, 0x83485708244C8948ULL, 0x80EC814857565540ULL, 0x48C28B4C28EC8348ULL, 0xF0C28B00000001BAULL, 0xB24E0D8B48D18B48ULL, 0x48D18B4828EC8348ULL,
        0x8B011EB211058B4CULL, 0x83485518245C8948ULL, 0x80EC814857C48B48ULL, 0x4854415756555340ULL, 0x8D49565355DC8B4CULL },
      0x1405A8AE0, 0x14059F930, 0x14059F9A0, 0x1411D9328, { 0x8B4820EC83485340ULL, 0x74894810245C8948ULL, 0x74894810245C8948ULL },
      0x1405A8990, 0x000080EC81485340ULL, 0x1406AE630, 0x14009C9D0, 0x482048894CC48B48ULL, 0x14029BE60, 0x14029BED0, 0xB98020EC83485340ULL },
    { 0x5628A448, &hitch::STEAM, 0x141EB2410, 0x141EB2E10, 0x142171820, 0x14218D5B0, 0x14212B750, 0x1421570A0, 0x142157080, 0x1421570F0, 0x142066D10, 0x142066B80, 0x14252F170, 0x141C47CE0,
      { 0x83485708244C8948ULL, 0x83485708244C8948ULL, 0x0080EC8148575655ULL, 0x48D0894928EC8348ULL, 0xF0D08900000001BAULL, 0x7DCE0D8B48CA8948ULL, 0x48CA894828EC8348ULL,
        0x8BFF6A7D81058B4CULL, 0x83485518245C8948ULL, 0x80EC814857E08948ULL, 0x8148544157565553ULL, 0x8D49565355E38949ULL },
      0x1421DD2D0, 0x1421D3880, 0x1421D38F0, 0x14126CD08, { 0xCB894820EC834853ULL, 0x74894810245C8948ULL, 0x74894810245C8948ULL },
      0x1421DD170, 0x00000080EC814853ULL, 0x142304BC0, 0x141C23990, 0x482048894CE08948ULL, 0x141E664E0, 0x141E66550, 0x10B98020EC834853ULL },
};
static const Addresses* A;

static const char CONTAINER[] = "editor/entities/a00/exported/a00_vehicle_empty_wartanker.ee";
static const float PIN[3] = { 0.f, 1.50f, -7.825f };     // the king pin in the tanker's axes (right, up, back), build_tanker.py KING
static const float PLATE[3] = { 0.f, 1.50f, 5.10f };     // the fifth wheel in the truck's, KING_AT
static const float AXLES = 11.20f, RIDE = 0.13f;         // m: from the pin back to the middle of its axles; a vehicle's origin over the ground
static const float REACH = 4.f;                          // m from the fifth wheel to the pin: nearer = drawn onto it, farther = called
static const float DRAW = 1.2f;                          // m/s: how fast it is drawn
static const float HAUL = 0.6f, HAUL_UP = 1.6f, HAUL_TOP = 22.f;       // its own axles under power: m/s2 on the flat, times its weight uphill, m/s where it ends
static const float CAM_BACK = 11.f, CAM_UP = 1.2f, CAM_TIME = 1.2f;    // m farther back and up behind the pair, s to get there

static int g_key;
static uint32_t g_id;                                    // the spawned tanker
static uint8_t* g_car; static uint8_t* volatile g_chassis;
static uint8_t* volatile g_through;                      // the camera looks through it: the tanker while it is hitched
static uint8_t* volatile g_also;                         // and through this one: the wreck being replaced, then the new one until it is found (only compared, never read)
static bool g_wanted;                                    // hitch it as soon as it can be
static ULONGLONG g_auto;                                 // the truck was taken "with tanker" on the selection screen: until when it is tried, also while it drives
static bool (*g_ordered)();                              // was it? (archangels.cpp; true once)
static ULONGLONG g_asked, g_docked, g_drop;              // when it was asked for, put behind the truck; when to take it away
static float g_k;                                        // the camera: 0 the truck's own distance .. 1 the pair's
static uint32_t g_hRig, g_hHook;
static uint8_t* volatile g_made[64]; static volatile LONG g_madeN;
static uint8_t* volatile g_placed[16]; static volatile LONG g_placedN;      // leaders whose escorts' places were moved in time (h_Places)

static void MadeRig(uint8_t* vehicle);
static void Made(void* vehicle, void*) { g_made[(InterlockedIncrement(&g_madeN) - 1) & 63] = (uint8_t*)vehicle; if (g_id && !g_car) g_also = (uint8_t*)vehicle; for (auto& p : g_placed) if (p == vehicle) p = nullptr; MadeRig((uint8_t*)vehicle); }
static bool IsVehicle(const uint8_t* car) { for (auto& m : g_made) if (m == car) return true; return false; }

// the War R.I.P.: the joint of its third axle, and no crane hook
static bool IsTruck(uint8_t* car) {
    __try {
        void* ctrl = car ? ((void* (*)(void*))moto::A->AnimControl)(car + 0x6B0) : nullptr;
        if (!ctrl) return false;
        auto has = [&](const uint32_t* h) { return ((int (*)(void*, const uint32_t*))moto::A->FindBone)(ctrl, h) > 0; };
        return has(&g_hRig) && !has(&g_hHook);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static bool IsAI(uint8_t* car);
static float Speed(uint8_t* car) {
    __try { const float* v = (const float*)(*(uint8_t**)(hitch::Chassis(car) + 8) + 0xE0); return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0.f; }
}
static bool Dead(const uint8_t* car) { __try { return *(const float*)(car + 0x184) <= 0.f; } __except (EXCEPTION_EXECUTE_HANDLER) { return true; } }

// where it stands when its pin is on the plate: straight behind the truck, its axles on the ground there
// clear = m farther back than the plate: a tanker that appeared right on it threw the convoy's truck off at 40-90 m/s in 3 of 13 spawns (2026-12-26)
static bool Behind(const uint8_t* truck, Mat4& m, float* pin, float clear = 0.f) {
    const float* t = (const float*)(truck + 0x208);
    if (t[5] < 0.8f) { Say("tanker: the truck does not stand"); return false; }
    hitch::At(truck, PLATE, pin);
    float bx = t[8], bz = t[10]; const float l = sqrtf(bx * bx + bz * bz); bx /= l; bz /= l; pin[0] += bx * clear; pin[2] += bz * clear;
    const float ground = moto::GroundY(pin[0] + bx * AXLES, pin[1] + 3.f, pin[2] + bz * AXLES);
    float rise = ground + RIDE + PIN[1] - pin[1];
    if (rise < -4.f || rise > 4.f) { Say("tanker: no ground for it behind the truck (%.1f m)", rise); return false; }
    const float n = sqrtf(AXLES * AXLES + rise * rise);
    const float z[3] = { bx * AXLES / n, rise / n, bz * AXLES / n }, x[3] = { bz, 0.f, -bx };
    const float y[3] = { z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0] };
    for (int i = 0; i < 3; i++) { m.m[i] = x[i]; m.m[4 + i] = y[i]; m.m[8 + i] = z[i]; m.m[12 + i] = pin[i] - (x[i] * PIN[0] + y[i] * PIN[1] + z[i] * PIN[2]); }
    m.m[3] = m.m[7] = m.m[11] = 0.f; m.m[15] = 1.f;
    return true;
}
// nothing in the way there but the tanker itself
static bool Room(const Mat4& m, const float* pin, bool say = true) {
    __try {
        for (int i = 0; i < 6; i++) {
            const float side = (i % 3 - 1) * 1.2f, up = i < 3 ? 0.4f : 1.9f, from = 1.7f, len = AXLES + 2.8f - from;
            float ray[6];
            for (int k = 0; k < 3; k++) { ray[k] = pin[k] + m.m[k] * side + m.m[4 + k] * up + m.m[8 + k] * from; ray[3 + k] = m.m[8 + k]; }
            alignas(16) uint8_t hit[0x50] = {}; *(float*)(hit + 8) = *(float*)(hit + 0x14) = 1.f; memset(hit + 0x30, 0xFF, 0x20);
            if (!((bool (*)(void*, const char*, const float*, float, float, void*, bool, bool, int, int, void*, unsigned, unsigned*))A->CastRay)
                (*(void**)hitch::A->Physics, "tanker", ray, 0.f, len, hit, false, false, 0, 0, nullptr, 0, nullptr)) continue;
            const uint8_t* instance = *(uint8_t**)hit; const uint8_t* what = instance ? *(uint8_t**)(instance + 0x28) : nullptr;
            if (what && what == g_car) continue;
            if (say) Say("tanker: no room behind the truck (%.1f m)", from + *(float*)(hit + 0x14) * len);
            return false;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("tanker: fault in the ray cast"); }
    return true;
}

static void Remove(const char* why) {
    if (!g_id) return;
    if (hitch::g_link.instance && hitch::g_link.trailer == g_car) hitch::Unhitch(why);
    __try { ((int (*)(const uint32_t*))A->Despawn)(&g_id); } __except (EXCEPTION_EXECUTE_HANDLER) { Say("tanker: fault while taking it away"); }
    Say("tanker: taken away (%s)", why);
    g_id = 0; g_car = nullptr; g_chassis = nullptr; g_wanted = false; g_drop = 0;
}
static bool Order(const Mat4& m, uint32_t& id, float away) {        // the game makes one there; it takes it away itself when Max is that far from it
    alignas(16) uint8_t info[0x100] = {};
    __try {
        ((void (*)(void*))A->InfoCtor)(info);
        ((uint32_t* (*)(uint32_t*))A->NewId)(&id);
        *(uint32_t*)(info + 0) = *(uint32_t*)(info + 4) = id;
        *(float*)(info + 8) = away * away;
        info[0x4C] = 2;
        ((void (*)(void*, const char*))A->SetFile)(info, CONTAINER);
        const int r = ((int (*)(const void*, const float*))A->Spawn)(info, m.m);
        ((void (*)(void*))A->InfoDtor)(info);
        Say("tanker: called (%08X, result %d)", id, r);
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("tanker: fault while calling it"); id = 0; return false; }
    return true;
}
static bool Call(const Mat4& m) {
    if (!Order(m, g_id, 1000.f)) return false;
    g_car = nullptr; g_chassis = nullptr; g_drop = 0;
    return true;
}
struct Span { uint8_t **b, **e; };                       // of a vector<shared_ptr<CGameObject>>
static uint8_t* Find(uint32_t id) {                      // the spawned vehicle: the entity's own object or a child of it
    __try {
        if (((int (*)(const uint32_t*))A->Status)(&id) != 4) return nullptr;
        Span* objects = nullptr;
        if (!((bool (*)(const uint32_t*, Span**))A->Objects)(&id, &objects) || !objects) return nullptr;
        Span s = *objects;
        for (int depth = 0; depth < 2 && s.b && s.e - s.b <= 512; depth++) {
            Span next = {};
            for (uint8_t** p = s.b; p < s.e; p += 2) if (uint8_t* object = *p) {
                if (IsVehicle(object - 8)) return object - 8;
                if (!next.b) next = *(Span*)(object + 0x90);
            }
            s = next;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("tanker: fault while looking for it"); }
    return nullptr;
}
// its pin in the truck's axes, and is it near the plate with its nose towards it
static bool Near(const uint8_t* truck, float* pin) {
    const float *t = (const float*)(truck + 0x208), *c = (const float*)(g_car + 0x208); float at[3]; hitch::At(g_car, PIN, at);
    for (int k = 0; k < 3; k++) { pin[k] = 0.f; for (int i = 0; i < 3; i++) pin[k] += (at[i] - t[12 + i]) * t[4 * k + i]; }
    const float dx = pin[0] - PLATE[0], dy = pin[1] - PLATE[1], dz = pin[2] - PLATE[2];
    return dx * dx + dy * dy + dz * dz < REACH * REACH && dz > -1.f && t[8] * c[8] + t[9] * c[9] + t[10] * c[10] > 0.4f;
}
static void Put(uint8_t* truck) {                        // straight behind the truck, its pin on the plate, as fast as it
    static const float still[3] = {}; const float* v = Speed(truck) > 2.f ? (const float*)(*(uint8_t**)(hitch::Chassis(truck) + 8) + 0xE0) : still;
    Mat4 m; float pin[3]; if (!Behind(truck, m, pin)) { g_wanted = false; return; }
    moto::SetCar(m, v, still, g_car);
    g_docked = GetTickCount64();
}
static void Draw(float dt) {                             // from where it stood onto the plate: first up to its height, then along
    if (!hitch::g_link.instance || hitch::g_link.trailer != g_car) return;
    float at[3]; memcpy(at, hitch::g_link.at, 12);
    if (!memcmp(at, PLATE, 12)) return;
    const float up = PLATE[1] - at[1], step = DRAW * dt;
    if (fabsf(up) > step) at[1] += up > 0.f ? step : -step;
    else {
        at[1] = PLATE[1]; const float dx = PLATE[0] - at[0], dz = PLATE[2] - at[2], d = sqrtf(dx * dx + dz * dz);
        if (d > step) { at[0] += dx / d * step; at[2] += dz / d * step; } else { memcpy(at, PLATE, 12); Say("tanker: on the plate"); }
    }
    hitch::Move(at);
}
static void Key() {
    uint8_t* truck = moto::PlayersVehicle(); g_auto = 0;
    if (hitch::g_link.instance && hitch::g_link.trailer == g_car && hitch::g_link.truck == truck) { hitch::Unhitch("the driver"); return; }
    if (!IsTruck(truck) || g_wanted) return;             // (on its way)
    if (Speed(truck) > 2.f) { Say("tanker: the truck is moving"); return; }
    Mat4 m; float pin[3]; if (!Behind(truck, m, pin)) return;
    bool wreck = false;
    if (g_car) {
        float at[3]; const bool near_ = Near(truck, at);
        Say("tanker: its pin at %.2f %.2f %.2f of the truck, health %.0f", at[0], at[1], at[2], *(float*)(g_car + 0x184));
        if (Dead(g_car)) { g_also = g_car; Remove("destroyed"); wreck = true; }      // (the wreck stands there a moment longer: Follow looks for the room)
        else if (near_) { hitch::Hitch(truck, at, g_car, PIN); return; }
    }
    if (wreck || Room(m, pin)) { g_wanted = true; g_docked = 0; g_asked = GetTickCount64(); }
}
static void Follow(ULONGLONG now) {                      // what was asked for happens as soon as it can: the camera out of the way first
    static ULONGLONG spawned;
    if (g_id && !g_car) {
        if ((g_car = Find(g_id)) != nullptr) { g_chassis = hitch::Chassis(g_car); g_docked = 0; g_also = nullptr; Say("tanker: here after %.1f s (%p)", (now - spawned) / 1000.f, g_car); }
        else if (now - spawned > 30000) Remove("it did not come");
        return;
    }
    if (!g_wanted) return;
    uint8_t* truck = moto::PlayersVehicle();
    if (!IsTruck(truck) || now - g_asked > 60000) { g_wanted = false; return; }
    if (!g_auto && Speed(truck) > 2.f) { g_docked = 0; return; }
    if (g_k < 1.f && now - g_asked < 3000) return;
    if (!g_car) {
        Mat4 m; float pin[3]; const bool late = now - g_asked > 6000; if (!Behind(truck, m, pin)) { g_wanted = false; return; }
        if (!Room(m, pin, late)) { if (late) g_wanted = false; return; }
        spawned = now; if (!Call(m)) g_wanted = false;
        return;
    }
    if (!g_docked) { Put(truck); return; }
    if (now - g_docked < 60) return;
    if (hitch::Hitch(truck, PLATE, g_car, PIN)) g_wanted = false;
    else if (now - g_docked > 5000) { Say("tanker: it cannot be hitched"); g_wanted = false; }
}

// taken "with tanker" on the selection screen: it comes by itself as soon as there is room behind the truck (a stronghold's gate is close), and drives along
static void Bring(ULONGLONG now) {
    static uint8_t* had; static ULONGLONG since, next, look; static bool told;
    uint8_t* truck = moto::PlayersVehicle();
    if (!truck) return;                                  // (on foot for a moment: the order stands)
    if (truck != had) { had = truck; since = now; told = false; g_auto = 0; }
    // Not only in the first seconds after a change of vehicle: on Steam that never caught it (Pablo, 2026-12-25)
    if (g_ordered && now >= look) {
        look = now + 250; const bool is = IsTruck(truck), ai = IsAI(truck);
        if (!told && now - since > 3000) { static int n; told = true; if (++n < 30) Say("tanker: the player drives %p: a War R.I.P. %d, AI %d", truck, is, ai); }
        if (is && !ai && g_ordered()) { g_auto = now + 120000; next = now + 1500; Say("tanker: the truck was taken with it (%.1f s in it)", (now - since) / 1000.f); }
    }
    if (!g_auto) return;
    if (hitch::g_link.instance && hitch::g_link.truck == truck) { g_auto = 0; return; }
    if (now > g_auto) { Say("tanker: no room for it in two minutes"); g_auto = 0; return; }
    if (g_wanted || (g_id && !g_car) || now < next) return;
    next = now + 1000; Mat4 m; float pin[3];
    if (g_car && Dead(g_car)) { g_also = g_car; Remove("destroyed"); }
    if (Behind(truck, m, pin) && Room(m, pin, false)) { g_wanted = true; g_docked = 0; g_asked = now; }
}

// one truck's engine stalls with its six tonnes on the first dune: while the driver steps on it, the tanker's own axles take its weight uphill and a little more
static void Haul(float dt, const hitch::Link& l) {
    const uint8_t *t = l.truckChassis, *c = l.trailerChassis, *ws = *(const uint8_t* const*)(c + 0x3E8);
    const float throttle = *(const float*)(t + 0x3F8);
    if (throttle < 0.1f || *(const float*)(t + 0x3FC) > 0.1f || !ws || !(ws[0x74] || ws[0x1C0 + 0x74])) return;    // (+0x74: that wheel is on the ground)
    const float* m = (const float*)(l.trailer + 0x208); float* v = (float*)(*(uint8_t* const*)(c + 8) + 0xE0);
    const float ahead = -(v[0] * m[8] + v[1] * m[9] + v[2] * m[10]), rise = fminf(0.5f, fmaxf(0.f, -m[9]));
    if (ahead < -0.5f) return;
    const float dv = throttle * dt * (HAUL * fmaxf(0.f, 1.f - ahead / HAUL_TOP) + HAUL_UP * 9.81f * rise);
    for (int i = 0; i < 3; i++) v[i] -= m[8 + i] * dv;
}

// The game's wheels stand still under it, the rear ones always, the front ones now and then (Pablo, 2026-12-25): nobody drives it, and the game puts its
// brakes on again between hitch::BeforeStep and the physics step (the handbrake holds the rear axle). The pair's pull (Haul) was tuned with that drag, so it stays. Only what is seen is put right: the angle they are drawn at (+0x164; the step before added spin speed +0x168 * dt to it) goes on at the speed it rolls.
// The physics keeps its own spin, so the pair drives as before. The truck's handbrake stops them.
static void Roll(float dt, const hitch::Link& l) {
    uint8_t *c = l.trailerChassis, *w = *(uint8_t**)(c + 0x3E8); if (!w || *(const float*)(l.truckChassis + 0x404) > 0.1f) return;
    const float *m = (const float*)(l.trailer + 0x208), *v = (const float*)(*(uint8_t* const*)(c + 8) + 0xE0), ahead = -(v[0] * m[8] + v[1] * m[9] + v[2] * m[10]);
    for (int i = 0; i < c[0x481] && i < 8; i++, w += 0x1C0) {
        const float radius = *(const float*)(w + 0x150); if (w[0x19D] || radius < 0.1f) continue;
        *(float*)(w + 0x164) = fmodf(*(float*)(w + 0x164) + (ahead / radius - *(const float*)(w + 0x168)) * dt, 6.2831853f);
    }
}

// ---- the camera: farther back while the tanker hangs there (or comes, or stands behind the truck), and it looks through it
static float g_at[3], g_axis[2]; static bool g_ease;     // the truck: where, its level back axis; the camera is on its way back
static void Camera(float dt) {
    static float eased; static uint8_t* seen; bool on = false, through = false;
    uint8_t* truck = moto::PlayersVehicle();
    const bool hitched = hitch::g_link.instance && hitch::g_link.trailer == g_car;
    __try {
        if (hitched && truck == hitch::g_link.truck) on = through = true;
        else if (g_wanted && truck) on = through = true;
        else if (g_car && IsTruck(truck)) {              // it stands about there behind the truck: seen from above it, to back up to it or drive off
            float at[3]; Near(truck, at); const float dx = at[0] - PLATE[0], dz = at[2] - PLATE[2];
            on = through = at[2] > 0.f && sqrtf(dx * dx + dz * dz) < (g_through ? 12.f : 10.f);
        }
        if (truck) { const float* t = (const float*)(truck + 0x208); const float l = sqrtf(t[8] * t[8] + t[10] * t[10]); memcpy(g_at, t + 12, 12); g_axis[0] = l > 0.01f ? t[8] / l : 0.f; g_axis[1] = l > 0.01f ? t[10] / l : 1.f; }
        else g_k = 0.f;
    } __except (EXCEPTION_EXECUTE_HANDLER) { on = through = false; }
    g_through = through ? g_car : nullptr; if (!on) g_also = nullptr;
    if (g_through != seen) { seen = g_through; if (seen) eased = 0.f; }
    g_k = on ? fminf(1.f, g_k + dt / CAM_TIME) : fmaxf(0.f, g_k - dt / CAM_TIME);
    eased = on ? eased + dt : 0.f; g_ease = on && eased < CAM_TIME + 2.f;
}
// the last step of a chase camera: its distance cut to what is free. A game script lets that distance grow by 1 m/s and the camera of a parked car stays where
// it is, so the way back goes in here: out = its place, context: +0x30 what it looks at, +0x70 its offset (the length is the distance wanted), +0x18C s
typedef void (*CollideFn)(uint8_t* self, uint8_t* context, void* c, float* out);
static CollideFn o_Collide;
static void h_Collide(uint8_t* self, uint8_t* context, void* c, float* out) {
    float was[3]; float* offset = (float*)(context + 0x70); bool put = false; const float k = g_k;
    if (k > 0.f) __try {
        const float* base = (const float*)(context + 0x30); float* at = out + 12;
        const float d = sqrtf(offset[0] * offset[0] + offset[1] * offset[1] + offset[2] * offset[2]), ax = base[0] - g_at[0], ay = base[1] - g_at[1], az = base[2] - g_at[2];
        if (d > 3.f && ax * ax + ay * ay + az * az < 64.f) {      // a camera around the truck, not the one in the cab
            const float dx = at[0] - base[0], dz = at[2] - base[2], l = sqrtf(dx * dx + dz * dz), behind = l > 0.1f ? (dx * g_axis[0] + dz * g_axis[1]) / l : 1.f;
            const float s = k * k * (3.f - 2.f * k), want = d + s * CAM_BACK * (0.7f + 0.3f * behind), f = want / d;
            memcpy(was, offset, 12); put = true;
            for (int i = 0; i < 3; i++) { offset[i] *= f; at[i] = base[i] + (at[i] - base[i]) * f; }
            at[1] += s * CAM_UP;
            float& now = *(float*)(self + 0x80);
            if (g_ease && now < want) now = fminf(want, now + 14.f * *(const float*)(context + 0x18C));
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    o_Collide(self, context, c, out);
    if (put) memcpy(offset, was, 12);
}
typedef bool (*OnRayHitFn)(void* filter, uint8_t* instance);
static OnRayHitFn o_OnRayHit;
static bool h_OnRayHit(void* filter, uint8_t* instance) {
    if (!o_OnRayHit(filter, instance)) return false;
    uint8_t *one = g_through, *other = g_also; if (!(one || other) || !instance) return true;
    __try {
        uint8_t* what = *(uint8_t**)(instance + 0x28); if (!what) return true;
        auto part = [&](uint8_t* of) { return of && ((bool (*)(void*, void*, void*))A->ShouldIgnore)(filter, what, of); };
        return !part(one) && !part(other);
    } __except (EXCEPTION_EXECUTE_HANDLER) { return true; }
}
// the game takes one of the two somewhere else (a rescue, fast travel): never with the other on the pin
typedef void (*SetTransformFn)(uint8_t* object, const float* m);
static SetTransformFn o_SetTransform;
static void h_SetTransform(uint8_t* object, const float* m) {
    for (hitch::Link& l : hitch::g_links) if (l.instance && (object == l.truck + 8 || object == l.trailer + 8)) {
        const float* is = (const float*)(object + 0x200); const float dx = m[12] - is[12], dy = m[13] - is[13], dz = m[14] - is[14];
        if (dx * dx + dy * dy + dz * dz > 1.f) hitch::Unhitch("moved by the game", l);
    }
    o_SetTransform(object, m);
}

// ---- flames: a car's own flame handlers are switched as the game's AI does it; the tanker's burn while its truck's do
static bool g_ai;                                        // the addresses for this part are there and right
struct Fire { uint8_t* car; bool on; ULONGLONG until; uint8_t* flame[8]; int n; };
static Fire g_fires[4];                                  // the player's tanker, his truck (looked at only), the convoy's truck and tanker
static void Flames(Span s, Fire& f, int depth) {         // the car's flame objects, wherever they hang in it
    if (!s.b || s.e < s.b || s.e - s.b > 2048) return;
    for (uint8_t** p = s.b; p < s.e; p += 2) if (uint8_t* o = *p) {
        if (*(uintptr_t*)o == A->Flame) { if (f.n < 8) f.flame[f.n++] = o; }
        else if (depth < 5) Flames(*(Span*)(o + 0x90), f, depth + 1);
    }
}
static void Of(Fire& f, uint8_t* car) {                  // f is this car's from now on (null: nobody's)
    if (f.car == car) return;
    f = {}; f.car = car; if (!car || !g_ai) return;
    __try { Flames(*(Span*)(car + 8 + 0x90), f, 0); } __except (EXCEPTION_EXECUTE_HANDLER) { Say("tanker: fault while looking for flames"); f.n = 0; }
    Say("flames: %d on %p", f.n, car);
}
static bool Burns(const Fire& f) { for (int i = 0; i < f.n; i++) if (f.flame[i][0x310]) return true; return false; }
static uint32_t g_hFlame;
static void Switch(Fire& f, bool on) {
    if (!f.car || !f.n || f.on == on || !g_ai) return;
    f.on = on; ((void (*)(void*, const uint32_t*))(on ? A->WeaponOn : A->WeaponOff))(f.car, &g_hFlame);
#if TANKER_LOG
    static int n; if (++n < 200) Say("flames: %p %s", f.car, on ? "on" : "off");
#endif
}
// a car the game drives: a burst when Max (or what he drives) is beside it, in reach of its nozzles at z of its axes
static void Aim(Fire& f, float z, ULONGLONG now) {
    if (!f.car || !f.n) return;
    if (f.on) { if (now > f.until) { Switch(f, false); f.until = now + 1500; } return; }
    if (now < f.until || !moto::g_max || Dead(f.car)) return;
    const uint8_t* target = moto::PlayersVehicle(); const float* at = target ? (const float*)(target + 0x208) + 12 : (const float*)(moto::g_max + 0x208);
    const float* m = (const float*)(f.car + 0x208); float p[3] = {};
    for (int k = 0; k < 3; k++) for (int i = 0; i < 3; i++) p[k] += (at[i] - m[12 + i]) * m[4 * k + i];
    if (fabsf(p[0]) < 1.6f || fabsf(p[0]) > 7.f || fabsf(p[1]) > 4.f || fabsf(p[2] - z) > (target ? 4.f : 2.5f)) return;
    Switch(f, true); f.until = now + 2500;
}

// ---- the enemy convoy's leader with the War R.I.P.'s body (tools/carbodies/build_convoy_leader.py) comes with a tanker of its own
struct Rig { uint8_t* volatile car; volatile ULONGLONG seen; };
static Rig g_rigs[8];
static Rig g_trucks[8]; static int g_tries[8];           // our other trucks (Rustlung); how often its escorts' places were tried, 100 = done
static void SeenRig(uint8_t* car, Rig (&rigs)[8] = g_rigs) {      // from the axles' hook, any thread: this one is alive and near
    const ULONGLONG now = GetTickCount64();
    for (Rig& r : rigs) if (r.car == car) { r.seen = now; return; }
    for (Rig& r : rigs) { uint8_t* was = r.car; if ((!was || now - r.seen > 5000) && InterlockedCompareExchangePointer((PVOID volatile*)&r.car, car, was) == was) { r.seen = now; return; } }
}
static void SeenTruck(uint8_t* car) { SeenRig(car, g_trucks); }
#if TANKER_LOG
// how an enemy War R.I.P. comes into the world: where it is, how fast, and the vehicles around it in its own axes (right, up, back)
static uint8_t* g_traced; static int g_traceLeft;
static void Trace(const char* when, uint8_t* car) {
    char line[700]; int n = 0;
    __try {
        const float* m = (const float*)(car + 0x208); const uint8_t* b = *(uint8_t* const*)(hitch::Chassis(car) + 8); const float* v = b ? (const float*)(b + 0xE0) : nullptr;
        n = sprintf_s(line, "trace %s %p: at %.1f %.1f %.1f up %.2f v %.1f %.1f %.1f health %.0f |", when, car, m[12], m[13], m[14], m[5], v ? v[0] : 0.f, v ? v[1] : 0.f, v ? v[2] : 0.f, *(float*)(car + 0x184));
        for (uint8_t* o : g_made) if (o && o != car && n < 600) __try {
            const float* q = (const float*)(o + 0x208); float p[3] = {};
            for (int k = 0; k < 3; k++) for (int i = 0; i < 3; i++) p[k] += (q[12 + i] - m[12 + i]) * m[4 * k + i];
            if (fabsf(p[0]) < 25.f && fabsf(p[1]) < 15.f && fabsf(p[2]) < 30.f) n += sprintf_s(line + n, sizeof line - n, " %04X(%.1f %.1f %.1f)", (unsigned)((uintptr_t)o >> 4 & 0xFFFF), p[0], p[1], p[2]);
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
        Say("%s", line);
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("trace: fault"); }
}
static void TraceFrame() {
    if (g_traceLeft > 0 && g_traced) { const int k = 90 - g_traceLeft--; if (k < 20 || k % 10 == 0) Trace("frame", g_traced); }
}
#endif
struct Convoy { uint8_t *truck, *truckChassis; uint32_t id; uint8_t *car, *chassis; ULONGLONG asked, docked, next; bool done, spread, blown; unsigned burns; };
static Convoy g_convoy;
// The escorts' places (convoy_map in car_combat.blo) are made for a leader 6.6 m long: 10 and 18 m behind it, which the road's curve draws together to 4 and 11.
// The War R.I.P. is 11.4 m and tows 10 more: an escort appeared inside it and it was thrown off the map (tests leader3, leader5). Its own copy of the places
// is stretched before they come: they appear there (graph node VehicleGetCarCombatDirectorTransform) and drive there.
// CVehicle +0x2E8 = its CCarCombatDirector, +0x300 = the CCarCombatMap { points' begin, end; min +0x20, max +0x2C }, a point (0x60): id, place +0x28, in the world +0x1C
static const float SPREAD_BACK = 24.f, SPREAD_FRONT = 3.5f;
static bool Spread(uint8_t* car, const float back = SPREAD_BACK, const float front = SPREAD_FRONT) {
    __try {
        uint8_t* d = *(uint8_t**)(car + 0x2E8); if (!d) return false;
        uint8_t* map = d + 0x300; uint8_t *b = *(uint8_t**)map, *e = *(uint8_t**)(map + 8);
        if (!b || e <= b || (e - b) % 0x60 || e - b > 0x60 * 32) return false;
        char line[600]; int n = sprintf_s(line, "convoy: %d places of the escorts, to %.1f:", (int)((e - b) / 0x60), *(float*)(map + 0x34));
        for (uint8_t* p = b; p < e; p += 0x60) {
            float& z = *(float*)(p + 0x30); const float was = z; z += z > 0.f ? back : z < 0.f ? -front : 0.f;
            if (n < 540) n += sprintf_s(line + n, sizeof line - n, " (%.1f %.1f>%.1f)", *(float*)(p + 0x28), was, z);
        }
        *(float*)(map + 0x28) -= front; *(float*)(map + 0x34) += back;
        Say("%s", line);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("convoy: fault while moving the escorts' places"); return true; }
}
static bool Placed(const uint8_t* car) { for (auto& p : g_placed) if (p == car) return true; return false; }
static const float NOZZLE = 2.f, NOZZLE_TANK = -2.475f;  // z of the nozzles: build_warrig.py's burners, build_tanker.py BURNER_AT
static bool g_convoyOn = true;
static bool g_convoyTank = true;                         // [Tanker] Convoys=0: the War R.I.P. leads without its tanker
static const float SPREAD_BACK_ALONE = 10.f;             // the escorts behind it then: 11.4 m of truck, nothing towed
static bool IsAI(uint8_t* car) { __try { return g_ai && ((bool (*)(void*))A->IsAI)(car); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
// CCarCombatMap::UpdatePointTransforms(where, dt, ..), the map in CCarCombatDirector at +0x300, the vehicle it goes with at +0x220: works out where the places are in the world
// (UpdateMapPositions around it is never called: the compiler put it into UpdatePostSim, found 2026-12-26 when the first hook stayed silent). The convoy's graph asks for them as soon as the leader
// is there, before our own frame: once in some births an escort still appeared at an old place, inside the truck, which was thrown at 300 m/s (test spawns1, 2026-12-26). So they are
// moved here, before the game works them out for the first time
typedef void (*Places_t)(uint8_t*, const void*, float, void*); static Places_t o_Places;
static void h_Places(uint8_t* map, const void* where, float dt, void* more) {
    __try {
        uint8_t* director = map - 0x300;
        uint8_t* car = *(uint8_t**)(director + 0x220);
        if (car && g_convoyOn && !Placed(car) && *(uint8_t**)(car + 0x2E8) == director) if (const uint8_t* chassis = (const uint8_t*)hitch::Chassis(car)) if (chassis[0x481] != 6 || ((void* (*)(void*))moto::A->AnimControl)(car + 0x6B0)) {      // its joints tell which truck it is
            const bool six = chassis[0x481] == 6, rip = six && IsTruck(car);
            if (!six || Spread(car, !rip ? 4.f : g_convoyTank ? SPREAD_BACK : SPREAD_BACK_ALONE, rip ? SPREAD_FRONT : 0.5f)) {      // a car of the game's: looked at once
                g_placed[(InterlockedIncrement(&g_placedN) - 1) & 15] = car;
                if (six) Say("convoy: %p leads, its escorts' places moved before the game uses them", car);
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    o_Places(map, where, dt, more);
}
// Rustlung (8.5 m) or Skullbox (7.4 m) leading a convoy, nothing towed: the escorts' places move a little
static void TrucksFrame(ULONGLONG now) {
    static uint8_t* had[8];
    for (int i = 0; i < 8; i++) {
        uint8_t* car = g_trucks[i].car;
        if (car != had[i]) { had[i] = car; g_tries[i] = 0; }
        if (!car || g_tries[i] >= 30 || now - g_trucks[i].seen > 500 || Dead(car) || !IsAI(car)) continue;
        if (Placed(car) || Spread(car, 4.f, 0.5f)) { g_tries[i] = 100; Say("convoy: one of our trucks leads (%p)", car); } else g_tries[i]++;
    }
}
// The convoy's fuel is in the tanker (Pablo 2026-12-26: the War R.I.P. takes the fuel truck's place, but not with one shot): it bursts when little more than half of it is left and takes
// 60 % of the truck with it. Before, the truck drove on as if nothing had happened
static const float BURST = 55.f, BLAST = 60.f, CLEAR = 5.f;    // CLEAR: hitched, the tank's front is 0.21 m over the truck's rear wheels: a truck still bouncing after its birth touches it
static float Health(const uint8_t* car) { __try { return *(const float*)(car + 0x184); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0.f; } }      // of 100, the body's
static void Share(uint8_t* car, float left) { __try { ((void (*)(void*, float))A->Share)(car, left / 100.f); } __except (EXCEPTION_EXECUTE_HANDLER) { Say("convoy: fault in the health of %p", car); } }
static bool g_blasts, g_burns;
// Before that it burns (Pablo 2026-12-26: flames around the tank after some damage, before it explodes). The tanker's container has the fires of every car, which the game lights on a
// burning wheel or a dead car: each is put at its place on the tank and lit when no more than `below` percent of the tank is left
struct Flame { const char* name; float below, at[3]; uint32_t hash; };
static Flame g_flames[] = {
    { "effect.wheel.rear.right.burning", 85.f, { 1.45f, 2.6f, -5.6f } }, { "effect.damageystem.FireDamage", 85.f, { -1.3f, 2.6f, -2.2f } },
    { "effect.wheel.front.left.burning", 75.f, { -1.45f, 2.6f, 0.6f } }, { "effect.death.fire", 75.f, { 0.f, 4.2f, -3.4f } },
    { "effect.wheel.front.right.burning", 65.f, { 1.45f, 2.6f, -0.8f } }, { "effect.wheel.rear.left.burning", 65.f, { -1.45f, 2.6f, -6.8f } },
};
static uint8_t* Child(uint8_t* object, uint32_t name, int deep = 0) {      // CGameObject: its name's hash at +0x20, its children { object, count } at +0x90..+0x98
    uint8_t **c = *(uint8_t***)(object + 0x90), **end = *(uint8_t***)(object + 0x98);
    if (!c || end < c || end - c > 2 * 4096) return nullptr;
    for (; c < end; c += 2) if (*c) { if (*(const uint32_t*)(*c + 0x20) == name) return *c; if (deep < 3) if (uint8_t* f = Child(*c, name, deep + 1)) return f; }
    return nullptr;
}
static void Burn(Convoy& c) {
    const float tank = Health(c.car); if (!g_burns || tank <= 0.f) return;
    for (int i = 0; i < (int)_countof(g_flames); i++) if (!(c.burns & 1u << i) && tank <= g_flames[i].below) __try {
        c.burns |= 1u << i; uint8_t* f = Child(c.car + 8, g_flames[i].hash); if (!f) { Say("convoy: the tanker has no %s", g_flames[i].name); continue; }
        float* m = (float*)(f + 0xE0); memset(m, 0, 64); m[0] = m[5] = m[10] = m[15] = 1.f; memcpy(m + 12, g_flames[i].at, 12);
        ((void (*)(void*))A->Play)(f); Say("convoy: the tanker burns at %.0f (%s)", tank, g_flames[i].name);
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_burns = false; Say("convoy: fault in the tanker's fire, none from now on"); }
}
// The fuel truck's big jet hangs on the truck itself, 3 m behind its cab, and the game lights it under a quarter of the truck's health. With a tanker behind it comes out of the hatch in the
// tanker's rear end (Pablo 2026-12-27: "the flames need to come from the rear end of the tanker, not of the war rig") and sooner: in bursts once the truck or the tank has lost some of its
// health, without a stop under JET_ALL. Without the tanker it is the game's again, and once the tanker has blown up there is no fuel left to burn
static const float JET_TRUCK = 70.f, JET_TANK = 85.f, JET_ALL = 40.f; static const ULONGLONG JET_ON = 3500, JET_OFF = 2500;
static const float HATCH[16] = { 0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.f, -1.f, 0.f, 0.f, 0.f, 0.f, 2.9f, 2.45f, 1.f };      // in the tanker's axes; the effect shoots along its own x
static bool g_jets; static uint32_t g_hJet[2];           // effect.flamethrower, .splutter: children of the truck itself (its side burners' hang deeper)
struct Jet { uint8_t *truck, *effect[2], *flame; float was[2][16]; bool moved, lit; ULONGLONG next; };
static Jet g_jet;
static void FindJet(uint8_t* truck) {
    g_jet = {}; g_jet.truck = truck;
    uint8_t **c = *(uint8_t***)(truck + 8 + 0x90), **end = *(uint8_t***)(truck + 8 + 0x98);
    if (!c || end < c || end - c > 2 * 4096) return;
    for (; c < end; c += 2) for (int i = 0; i < 2; i++) if (*c && *(const uint32_t*)(*c + 0x20) == g_hJet[i]) { g_jet.effect[i] = *c; memcpy(g_jet.was[i], *c + 0xE0, 64); }
    if (g_jet.effect[0]) for (uint8_t **k = *(uint8_t***)(g_jet.effect[0] + 0x90), **e = *(uint8_t***)(g_jet.effect[0] + 0x98); k && k < e; k += 2) if (*k && *(uintptr_t*)*k == A->Flame) g_jet.flame = *k;
    Say("convoy: the truck's jet of fire: %s", g_jet.flame ? "found" : "NOT FOUND");
}
static void LightJet(bool on) {
    if (!g_jet.flame || (g_jet.flame[0x310] != 0) == on) return;
    ((void (*)(void*))(on ? A->FlameOn : A->FlameOff))(g_jet.flame);
    static LONG n; if (InterlockedIncrement(&n) <= 40) Say("convoy: the jet of fire %s", on ? "on" : "off");
}
static void MoveJet(Convoy& c, bool hitched, ULONGLONG now) {
    if (!g_jets) return;
    __try {
        if (g_jet.truck != c.truck) FindJet(c.truck);
        if (!g_jet.flame) return;
        if (!hitched) {
            if (g_jet.moved) for (int i = 0; i < 2; i++) if (g_jet.effect[i]) memcpy(g_jet.effect[i] + 0xE0, g_jet.was[i], 64);
            if (g_jet.moved || c.blown) LightJet(false);
            g_jet.moved = false; return;
        }
        const float *t = (const float*)(c.car + 0x208), *p = (const float*)(c.truck + 0x208); float w[16] = {}, m[16] = {};
        for (int r = 0; r < 4; r++) for (int k = 0; k < 3; k++) { for (int i = 0; i < 3; i++) w[4 * r + k] += HATCH[4 * r + i] * t[4 * i + k]; if (r == 3) w[12 + k] += t[12 + k] - p[12 + k]; }
        for (int r = 0; r < 4; r++) for (int k = 0; k < 3; k++) for (int i = 0; i < 3; i++) m[4 * r + k] += w[4 * r + i] * p[4 * k + i];      // into the truck's axes: its children's places are in them
        m[15] = 1.f;
        for (int i = 0; i < 2; i++) if (g_jet.effect[i]) memcpy(g_jet.effect[i] + 0xE0, m, 64);
        g_jet.moved = true;
        const float truck = Health(c.truck), tank = Health(c.car);
        if (truck <= 0.f || (truck > JET_TRUCK && tank > JET_TANK)) return;
        if (truck <= JET_ALL) { LightJet(true); return; }
        if (now > g_jet.next) { g_jet.lit = !g_jet.lit; g_jet.next = now + (g_jet.lit ? JET_ON : JET_OFF); LightJet(g_jet.lit); }
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_jets = false; Say("convoy: fault in the jet of fire, the game's own from now on"); }
}
static void Blow(Convoy& c, hitch::Link& l) {
    const float truck = Health(c.truck), tank = Health(c.car); c.blown = true;
    hitch::Unhitch("the tanker blows up", l);
    if (tank > 0.f) Share(c.car, 0.f);
    Share(c.truck, fmaxf(truck - BLAST, 0.f));
    Say("convoy: the tanker blew up at %.0f, the truck %.0f -> %.0f", tank, truck, Health(c.truck));
}
static void ConvoyFrame(ULONGLONG now, float dt) {
#if TANKER_LOG
    TraceFrame();
#endif
    Convoy& c = g_convoy; hitch::Link& l = hitch::g_links[1];
    if (!g_ai) return;
    if (!c.truck) for (Rig& r : g_rigs) if (uint8_t* car = r.car) if (now - r.seen < 500 && IsTruck(car) && !Dead(car) && IsAI(car)) {
        if (c.id) {                                      // another leader: the tanker of the last one goes
            __try { ((int (*)(const uint32_t*))A->Despawn)(&c.id); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
        c = {}; c.truck = car; c.truckChassis = hitch::Chassis(car); c.next = now + 500; Of(g_fires[2], car); Of(g_fires[3], nullptr); Say("convoy: a War R.I.P. leads (%p)", car); break;
    }
    if (!c.truck) return;
    const bool led = !Dead(c.truck) && IsAI(c.truck);
    if (g_convoyOn && !c.spread) c.spread = Placed(c.truck) || Spread(c.truck, g_convoyTank ? SPREAD_BACK : SPREAD_BACK_ALONE);
    if (g_convoyOn && g_convoyTank && led && !c.id && !c.done && now > c.next) {
        Mat4 m; float pin[3]; c.next = now + 1000;
        if (Behind(c.truck, m, pin, CLEAR) && Order(m, c.id, 700.f)) c.asked = now;
    }
    if (c.id && !c.car) {
        if ((c.car = Find(c.id)) != nullptr) { c.chassis = hitch::Chassis(c.car); Of(g_fires[3], c.car); Say("convoy: its tanker is here after %.1f s (%p)", (now - c.asked) / 1000.f, c.car); }
        else if (now - c.asked > 20000) { ((int (*)(const uint32_t*))A->Despawn)(&c.id); c.id = 0; c.done = true; Say("convoy: its tanker did not come"); }
        return;
    }
    if (c.car && !c.done) {                              // put behind the moving truck at its speed, then onto the pin
        if (!led) c.done = true;
        else if (!c.docked) {
            Mat4 m; float pin[3]; static const float still[3] = {};
            if (now > c.next) { c.next = now + 500; if (Behind(c.truck, m, pin)) { moto::SetCar(m, (const float*)(*(uint8_t**)(c.truckChassis + 8) + 0xE0), still, c.car); c.docked = now;
#if TANKER_LOG
                Trace("docked", c.truck); g_traced = c.truck; g_traceLeft = 90;
#endif
            } }
        } else if (now - c.docked >= 40) {
            if (hitch::Hitch(c.truck, PLATE, c.car, PIN, l)) c.done = true; else if (now - c.docked > 500) c.docked = 0;
        }
    }
    if (l.instance) {
        const float apart = hitch::Apart(l);
        if (apart > 1.5f) { Say("convoy: %.1f m apart", apart); hitch::Unhitch("torn off", l); }
        else if (g_blasts && led && !c.blown && Health(c.car) < BURST) Blow(c, l);
        else if (Dead(c.car)) hitch::Unhitch("the tanker is destroyed", l);
        else { if (led) Burn(c); Haul(dt, l); Roll(dt, l); hitch::BeforeStep(l.trailerChassis, l); }
    }
    if (led && c.car) MoveJet(c, l.instance != 0, now);
    if (led) { Aim(g_fires[2], NOZZLE, now); if (c.car && l.instance) Aim(g_fires[3], NOZZLE_TANK, now); else Switch(g_fires[3], false); }
    else { Switch(g_fires[2], false); Switch(g_fires[3], false); }
#if TANKER_LOG
    static float t; if (l.instance && (t += dt) > 1.f) { t = 0.f; const float* tm = (const float*)(c.truck + 0x208); Say("convoy pair: %.3f m apart, bend %.0f, %.1f m/s, tanker %.1f m/s up %.2f, health %.0f and %.0f, at %.0f %.0f", hitch::Apart(l),
        hitch::Bend(l), Speed(c.truck), Speed(c.car), *(float*)(c.car + 0x208 + 20), *(float*)(c.truck + 0x184), *(float*)(c.car + 0x184), tm[12], tm[14]); }
#endif
}
static void ConvoyGone(void* chassis) {
#if TANKER_LOG
    __try { if (g_traced && hitch::Chassis(g_traced) == chassis) { g_traced = nullptr; g_traceLeft = 0; } } __except (EXCEPTION_EXECUTE_HANDLER) { g_traced = nullptr; }
#endif
    Convoy& c = g_convoy;
    if (chassis == c.truckChassis) { Say("convoy: the truck is gone"); c.truck = c.truckChassis = nullptr; Of(g_fires[2], nullptr); g_fires[3].on = false; }
    if (chassis == c.chassis) { Say("convoy: the tanker is gone"); c.car = c.chassis = nullptr; c.id = 0; c.done = true; Of(g_fires[3], nullptr); }
}
static void MadeRig(uint8_t* car) {
#if TANKER_LOG
    if (g_ai && IsTruck(car)) { Trace("made", car); g_traced = car; g_traceLeft = 90; }
#endif
}
static void (*g_blades)(uint8_t* car);                   // the blades on a tanker's wheels hurt as the truck's (archangels.cpp)

// a chassis is about to be destroyed
static void Gone(void* chassis) {
    if (!A || !chassis) return;
    const bool truck = hitch::g_link.instance && chassis == hitch::g_link.truckChassis;
    if (truck) Of(g_fires[1], nullptr);
    hitch::Gone(chassis); ConvoyGone(chassis);
    for (Rig& r : g_rigs) if (r.car) __try { if (hitch::Chassis(r.car) == chassis) r.car = nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) { r.car = nullptr; }
    for (Rig& r : g_trucks) if (r.car) __try { if (hitch::Chassis(r.car) == chassis) r.car = nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) { r.car = nullptr; }
    if (chassis == g_chassis) { Of(g_fires[0], nullptr); Say("tanker: gone"); g_through = nullptr; g_car = nullptr; g_chassis = nullptr; g_id = 0; g_wanted = false; g_drop = 0; }
    else if (truck) g_drop = GetTickCount64() + 3000;    // its truck went with it on the pin: it goes too
}
static bool Pressed(float gap) {                         // gap: s since the last look; a tap between two looks counts too
    static bool was; DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    const SHORT s = GetAsyncKeyState(g_key); const bool down = (s & 0x8000) != 0, tap = (s & 1) && !down && !was && gap < 0.3f, hit = (down && !was) || tap;
    was = down; return hit && pid == GetCurrentProcessId();
}
static void Frame() {                                    // once a frame, game thread
    static ULONGLONG last; const ULONGLONG now = GetTickCount64(); const float gap = last ? (now - last) / 1000.f : 0.f, dt = fminf(gap, 0.1f); last = now;
    if (!A) return;
    __try {
        if (Pressed(gap)) Key();
        Bring(now); Follow(now);
        if (g_drop && now > g_drop) Remove("its truck is gone");
        if (hitch::g_link.instance) {
            const float apart = hitch::Apart(hitch::g_link);
            if (apart > 1.5f) { Say("tanker: %.1f m apart", apart); hitch::Unhitch("torn off"); } else { Draw(dt); Roll(dt, hitch::g_link); Haul(dt, hitch::g_link); hitch::BeforeStep(hitch::g_link.trailerChassis); }
        }
        Of(g_fires[1], hitch::g_link.instance ? hitch::g_link.truck : nullptr); Of(g_fires[0], g_car);
        Switch(g_fires[0], hitch::g_link.instance && Burns(g_fires[1]));
        ConvoyFrame(now, dt); TrucksFrame(now);
        if (g_blades) for (uint8_t* car : { g_car, g_convoy.car }) if (car) g_blades(car);
    } __except (EXCEPTION_EXECUTE_HANDLER) { static int n; Say("tanker: fault"); if (++n > 5) { g_key = 0; A = nullptr; g_through = nullptr; } }
#if TANKER_LOG
    static int g_burst; static float tw; if (hitch::g_link.instance && ((tw += dt) > 0.5f || g_burst > 0)) { g_burst = tw > 0.5f ? 3 : g_burst - 1; tw = 0.f; __try {      // (drawn: the angle now) do its wheels turn as fast as it rolls? speed / radius against their spin
        const uint8_t *c = hitch::Chassis(g_car), *w = *(const uint8_t* const*)(c + 0x3E8); char line[400]; int n = 0; const float v = Speed(g_car);
        for (int i = 0; i < c[0x481] && i < 6; i++, w += 0x1C0) n += _snprintf_s(line + n, sizeof line - n, _TRUNCATE, " | %s %.1f of %.1f angle %.2f%s", w[0x74] ? "ground" : "air", *(const float*)(w + 0x168), v / *(const float*)(w + 0x150), *(const float*)(w + 0x164), w[0x19D] ? " off" : "");
        Say("tanker wheels: dt %.4f %.1f m/s gear %d of %d brake %.2f %.2f %.2f%s", dt, v, (int)(int8_t)c[0xE0], (int)(int8_t)hitch::Chassis(hitch::g_link.truck)[0xE0], *(const float*)(c + 0x3FC), *(const float*)(c + 0x404), *(const float*)(c + 0x410), line);
    } __except (EXCEPTION_EXECUTE_HANDLER) {} }
    static float t; if (hitch::g_link.instance && (t += dt) > 1.f) { t = 0.f; __try { Say("pair: %.3f m apart, bend %.0f, %.1f m/s, tanker %.1f m/s up %.2f health %.0f", hitch::Apart(hitch::g_link), hitch::Bend(hitch::g_link),
        Speed(hitch::g_link.truck), Speed(g_car), *(float*)(g_car + 0x208 + 20), *(float*)(g_car + 0x184)); } __except (EXCEPTION_EXECUTE_HANDLER) {} }
#endif
    Camera(dt);
}

static void Init(SayFn say, uint32_t (*hash)(const char*), int key, const char* container) {
    Say = say; if (!moto::A) { Say("tanker: unknown game version, off"); return; }
    if (key <= 0) { Say("tanker: no key in EnhancedArchangels.ini, off"); return; }
    if (GetFileAttributesA(container) == INVALID_FILE_ATTRIBUTES) { Say("tanker: its container is not installed, off"); return; }
    for (auto& b : BUILDS) if (b.stamp == moto::A->stamp) A = &b;
    const uintptr_t* at = A ? &A->InfoCtor : nullptr;
    for (int i = 0; A && i < 12; i++) if (*(const uint64_t*)at[i] != A->first[i]) { Say("tanker: the game's code differs at %llX, off", (unsigned long long)at[i]); A = nullptr; }
    if (!A || !hitch::Init(say, A->link)) { A = nullptr; return; }
    g_ai = A->IsAI != 0;
    for (int i = 0; g_ai && i < 3; i++) if (*(const uint64_t*)(&A->IsAI)[i] != A->more[i]) { Say("tanker: the game's code differs at %llX: no flames, no convoy", (unsigned long long)(&A->IsAI)[i]); g_ai = false; }
    g_blasts = *(const uint64_t*)A->Share == A->share; if (!g_blasts) Say("tanker: the game's code differs at %llX: a convoy's tanker does not hurt its truck", (unsigned long long)A->Share);
    g_burns = *(const uint64_t*)A->Play == PLAY_IS; if (!g_burns) Say("tanker: the game's code differs at %llX: a convoy's tanker does not burn before it bursts", (unsigned long long)A->Play);
    g_jets = *(const uint64_t*)A->FlameOn == A->flame && *(const uint64_t*)A->FlameOff == A->flame; if (!g_jets) Say("tanker: the game's code differs at %llX: the jet of fire stays on the truck", (unsigned long long)A->FlameOn);
    g_hJet[0] = hash("effect.flamethrower"); g_hJet[1] = hash("effect.flamethrower.splutter");
    for (Flame& f : g_flames) f.hash = hash(f.name);
    g_hFlame = hash("flame_pipe"); g_hRig = hash("jnt_rig_axle_2"); g_hHook = hash("jnt_rl_hook"); g_key = key;
    auto hook = [](uintptr_t f, void* to, void** orig) { MH_STATUS s = MH_CreateHook((LPVOID)f, to, orig); return s == MH_OK ? MH_EnableHook((LPVOID)f) : s; };
    const MH_STATUS c = hook(A->OnRayHit, (void*)h_OnRayHit, (void**)&o_OnRayHit), t = hook(moto::A->SetTransform, (void*)h_SetTransform, (void**)&o_SetTransform),
        d = hook(A->Collide, (void*)h_Collide, (void**)&o_Collide);
    const MH_STATUS p = !A->Places ? MH_ERROR_NOT_EXECUTABLE : *(const uint64_t*)A->Places != A->places ? MH_ERROR_UNSUPPORTED_FUNCTION : hook(A->Places, (void*)h_Places, (void**)&o_Places);
    if (p != MH_OK) Say("convoy: the escorts' places are moved a little late: %s", MH_StatusToString(p));
    Say("tanker: ready, key %02X (camera %s %s, transform %s)", key, MH_StatusToString(c), MH_StatusToString(d), MH_StatusToString(t));
}
}
