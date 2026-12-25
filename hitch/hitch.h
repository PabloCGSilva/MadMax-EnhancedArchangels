// A trailer behind a truck. The game has no hitches, its physics has: Havok's ball-and-socket between two rigid bodies (the game links doors, gates and
// its scripted objects that way). A vehicle's chassis (CPhysicsVehicleChassis, vehicle +0x1648) holds its rigid body at +0x18, body space = the car's own
// axes and origin. Built into Enhanced Garage and into the test plugin tools/carbodies/probe.
#pragma once
#include <windows.h>
#include <cstdint>
#include <cmath>
#include <cstring>

namespace hitch {
typedef void (*SayFn)(const char*, ...);
static SayFn Say;

struct Addresses {
    uintptr_t Physics;                                   // CPhysicsSystem* (CAvaSingle::Instance): +0x38 the hkpWorld, +0xF8 set while the world is being stepped
    uintptr_t MemoryIndex;                               // Havok's memory router of each thread: its TLS index
    uintptr_t DataCtor;                                  // hkpBallAndSocketConstraintData, 0x70 bytes; the pivots in body space at +0x30, +0x40
    uintptr_t InstanceCtor;                              // hkpConstraintInstance(a, b, data, priority), 0x70 bytes; +0x10 its owner while it is in the world
    uintptr_t Add, Remove;                               // CPhysicsSystem::AddConstraintToWorld / RemoveConstraintFromWorld(instance): put off by themselves while the world is stepped
    uintptr_t RemoveReference;                           // hkReferencedObject
    uint64_t first[5];                                   // the first bytes of DataCtor..RemoveReference
};
static const Addresses GOG = { 0x1417116F8, 0x1418ED550, 0x140B94FE0, 0x140BBA4A0, 0x140850100, 0x140850190, 0x140A0B570,
    { 0x83485308244C8948ULL, 0x83485708244C8948ULL, 0xB98020EC83485340ULL, 0x83485710245C8948ULL, 0x836620EC83485340ULL } };
// analysis/steam/truck_match.py, one hit each; the memory index and the data's constructor from CBallAndSocketData::Connect (GOG 0x1404352A0)
static const Addresses STEAM = { 0x1417F4F08, 0x1419CECD0, 0x142B95A80, 0x142BC4CC0, 0x1425369B0, 0x142536A50, 0x1429E2150,
    { 0x83485308244C8948ULL, 0x83485708244C8948ULL, 0xF8B98020EC834853ULL, 0x83485710245C8948ULL, 0x79836620EC834853ULL } };
static const Addresses* A;

struct Link { uint8_t *truck, *trailer; uint8_t *truckChassis, *trailerChassis; float at[3], to[3]; void* instance; uint8_t* data; };
static Link g_links[2];                                 // the player's pair, the enemy convoy's
static Link& g_link = g_links[0];

static uint8_t* Chassis(uint8_t* car) { return car ? *(uint8_t**)(car + 0x1648) : nullptr; }
static uint8_t* Body(uint8_t* chassis) { return chassis ? *(uint8_t**)(chassis + 0x18) : nullptr; }

// where a point of the car is in the world
static void At(const uint8_t* car, const float* p, float* out) {
    const float* m = (const float*)(car + 0x208);
    for (int i = 0; i < 3; i++) out[i] = m[12 + i] + m[i] * p[0] + m[4 + i] * p[1] + m[8 + i] * p[2];
}
static float Apart(const Link& l) {
    float a[3], b[3]; At(l.truck, l.at, a); At(l.trailer, l.to, b);
    return sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}
// the turn between them seen from above, degrees; + = the trailer's nose points right of the truck's
static float Bend(const Link& l) {
    const float* a = (const float*)(l.truck + 0x208); const float* b = (const float*)(l.trailer + 0x208);
    return atan2f(a[8] * b[10] - a[10] * b[8], a[8] * b[8] + a[10] * b[10]) * 57.29578f;
}

static uint8_t* Allocate(int size) {                     // as the game's operator new of these classes
    void** heap = *(void***)((uint8_t*)TlsGetValue(*(const DWORD*)A->MemoryIndex) + 0x58);
    return ((uint8_t* (*)(void*, int))(*(void***)heap)[1])(heap, size);
}

static bool Unhitch(const char* why, Link& l = g_link) {
    if (!l.instance) return false;
    void* c = l.instance; l.instance = nullptr;
    __try {
        ((bool (*)(void*, void*))A->Remove)(*(void**)A->Physics, c);
        if (!*(void**)((uint8_t*)c + 0x10)) ((void (*)(void*))A->RemoveReference)(c);         // still in the world = its removal is put off: the few bytes stay
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("hitch: fault while letting go"); }
    Say("hitch: let go (%s)", why);
    l = {};
    return true;
}
// at, to: the point of each car that is held together, in its own axes (right, up, back)
static bool Hitch(uint8_t* truck, const float* at, uint8_t* trailer, const float* to, Link& l = g_link) {
    if (!A || !truck || !trailer) return false;
    Unhitch("another one", l);
    __try {
        uint8_t *ca = Chassis(truck), *cb = Chassis(trailer), *a = Body(ca), *b = Body(cb);
        if (!a || !b || !*(void**)(a + 0x10) || !*(void**)(b + 0x10)) { Say("hitch: a body is not in the world"); return false; }
        uint8_t* data = Allocate(0x70); if (!data) return false;
        ((void* (*)(void*))A->DataCtor)(data);
        for (int i = 0; i < 4; i++) { ((float*)(data + 0x30))[i] = i < 3 ? at[i] : 0.f; ((float*)(data + 0x40))[i] = i < 3 ? to[i] : 0.f; }
        void* c = Allocate(0x70); if (!c) return false;
        ((void* (*)(void*, void*, void*, void*, int))A->InstanceCtor)(c, a, b, data, 1);
        ((void (*)(void*))A->RemoveReference)(data);     // the instance keeps it
        ((void (*)(void*, void*))A->Add)(*(void**)A->Physics, c);
        l = { truck, trailer, ca, cb, { at[0], at[1], at[2] }, { to[0], to[1], to[2] }, c, data };
        Say("hitch: %p behind %p, points %.2f m apart", trailer, truck, Apart(l));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("hitch: fault"); l = {}; return false; }
}
// the truck's point moves, the trailer is drawn after it
static void Move(const float* at) {
    if (!g_link.instance) return;
    __try { for (int i = 0; i < 3; i++) g_link.at[i] = ((float*)(g_link.data + 0x30))[i] = at[i]; } __except (EXCEPTION_EXECUTE_HANDLER) { Say("hitch: fault while moving"); }
}
// a chassis is about to be destroyed
static void Gone(void* chassis) { for (Link& l : g_links) if (l.instance && chassis && (chassis == l.truckChassis || chassis == l.trailerChassis)) Unhitch("a car is gone", l); }
// before every physics step of a vehicle: nobody sits in the trailer, the game holds its brakes; it brakes with the truck instead
static void BeforeStep(uint8_t* chassis, const Link& l = g_link) {
    if (!l.instance || chassis != l.trailerChassis) return;
    __try {
        const uint8_t* t = l.truckChassis;
        *(float*)(chassis + 0x3F8) = 0.f;                // throttle
        *(float*)(chassis + 0x3FC) = *(const float*)(t + 0x3FC);
        *(float*)(chassis + 0x404) = *(const float*)(t + 0x404);
        *(float*)(chassis + 0x408) = 0.f;
        *(float*)(chassis + 0x410) = *(const float*)(t + 0x410);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static bool Init(SayFn say, const Addresses* a) {
    Say = say; A = a; if (!A) return false;
    const uintptr_t* at = &A->DataCtor;
    for (int i = 0; i < 5; i++) if (*(const uint64_t*)at[i] != A->first[i]) { Say("hitch: the game's code differs at %llX, off", (unsigned long long)at[i]); A = nullptr; return false; }
    return true;
}
}
