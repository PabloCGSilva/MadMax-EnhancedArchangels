// The motorcycle (tools/carbodies/build_moto.py: the game's unused debug-spawn bike, model mc001, as a car of its own). The game drives it as a car with two wheels
// and seats Max as in one; here is what it lacks: the rider's pose (rider_pose.h), getting on and off, picking it up (mount_pose.h, lift_pose.h), its side stand,
// balance in the air, falls, pushing it back with the feet, the first person view, the bag and the weapon in the saddle.
//
// Built into Enhanced Garage (archangels.cpp) and into the test plugin tools/carbodies/probe (MOTO_LAB 1: everything is off until its script asks for it, and
// the script says which car it is). Every function is found by its address in the two known executables, its first bytes checked.
#pragma once
#include <windows.h>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "MinHook.h"
#include "mount_pose.h"
#include "jump_pose.h"
#ifndef MOTO_LAB
#define MOTO_LAB 0
#endif

namespace moto {
static void (*Say)(const char* format, ...);             // the host's log

struct Addresses {
    uint32_t stamp; const char* name; uintptr_t characterVtable;
    uintptr_t UpdateController;    // CPlayer::UpdateController(player, dt): once a frame, game thread
    uintptr_t GroundHeight;        // height of the ground under a point
    uintptr_t SetTransform;        // CVehicle::SetTransform (vehicle + 8, matrix)
    uintptr_t SetVelocity;         // CLandVehicle::SetVelocity
    uintptr_t SetAngVel;           // CLandVehicle::SetAngularVelocity
    uintptr_t UpdateCom;           // CPhysicsVehicleChassis::UpdateCombinedCenterOfMass
    uintptr_t SetHandbrake;        // CVehicle::SetHandbrakeInput
    uintptr_t FirstPersonOn;       // is the first person view shown
    uintptr_t SetReverse;          // CPhysicsVehicleChassis::SetReverseInput
    uintptr_t UpdateIK;            // CCharacter::UpdateIK
    uintptr_t SyncModel;           // hkaPose::syncModelSpace
    uintptr_t SyncLocal;           // hkaPose::syncLocalSpace
    uintptr_t FirstPerson;         // GetPlayerVehicleFirstPersonTransform (character, offset, out)
    uintptr_t FirstPersonOffset;   // CVehicle::GetFirstPersonOffset
    uintptr_t PushPost;            // CCameraControlManager::PushPostEffects
    uintptr_t AnimEvent;           // CAnimatedModel::HandleEvent
    uintptr_t ModelVisible;        // CAnimatedModel::SetModelVisible
    uintptr_t ForceNeutral;        // CCharacter::ForceNeutralState: AbortDriving + leaves the interaction graph
    uintptr_t StateByIndex;        // CCharacter::GetStateByIndex
    uintptr_t DoSyncRagdoll;       // CCharacter::DoSyncRagdollState
    uintptr_t SetState;            // CAnimationRuleSystem: go to a state
    uintptr_t SetHealth;           // CDamageable::SetHealth
    uintptr_t AddEntry;            // CInteractionUserProxy::ValidationAddEntry
    uintptr_t SetEngagedUser;      // CInteractionGraphEntry::SetEngagedUser
    uintptr_t WheelFx;             // HandleWheelEffectParameters
    uintptr_t CharSetTransform;    // CCharacter::SetTransform (character + 8, matrix)
    uintptr_t PlayerVehicle;       // GetPlayerVehicle: null on foot
    uintptr_t AnimControl;         // CAnimatedModel: its animation control
    uintptr_t FindBone;            // a joint by the hash of its name
};
static const Addresses BUILDS[] = {
    { 0x566520B2, "GOG", 0x1411BDBD8,
      0x1404C6670, 0x14057FD40, 0x140575300, 0x140580890, 0x140580850, 0x140857990, 0x1405838D0, 0x14031FC10, 0x1408377D0, 0x1400F0370, 0x140D31700, 0x140D31EE0, 0x1400A1D40, 0x14059FA10, 0x1405FB900, 0x14068B5C0, 0x14067F2F0, 0x140139A20, 0x1400ED1A0, 0x140130D00, 0x140649870, 0x1401BE6C0, 0x140407410, 0x1403EEED0, 0x1405E1AC0, 0x1400CD5F0, 0x1405734B0, 0x14067F2E0, 0x140608AA0 },
    { 0x5628A448, "Steam", 0x141251188,
      0x1420DEAC0, 0x1421AF8A0, 0x1421A1610, 0x1421B04D0, 0x1421B0490, 0x14253E8A0, 0x1421B3B70, 0x141EFB9B0, 0x14251AF30, 0x141C844E0, 0x142D56370, 0x142D56B70, 0x141C28F50, 0x1421D3960, 0x1422384D0, 0x1422DD360, 0x1422CE000, 0x141CD69B0, 0x141C81120, 0x141CCD7A0, 0x142292B40, 0x141D6A0D0, 0x142006D10, 0x141FEC560, 0x142219A40, 0x141C58B60, 0x14219F090, 0x141EEBCE0, 0x142246AB0 },
};
static const uint64_t FIRST_BYTES[][sizeof(Addresses) / 8 - 3] = {
    { 0xEC81485441C48B48ULL, 0x28A88D4855C48B48ULL, 0x74894808245C8948ULL, 0x4800003420898B48ULL, 0x8B48028B38EC8348ULL, 0x8D49575355DC8B4CULL, 0x4800001648918B48ULL, 0x5D0D8B4828EC8348ULL, 0xB98030EC83485340ULL, 0x0158EC8148575340ULL, 0x0038798018EC8348ULL, 0xEC81485441DC8B4CULL, 0x81485708245C8948ULL, 0x83485708245C8948ULL, 0x688D485355C48B48ULL, 0x6C894808245C8948ULL, 0x0A84C61C74C08445ULL, 0x74894808245C8948ULL, 0x8B4820EC83485340ULL, 0x4854415756DC8B4CULL, 0x83485708245C8948ULL, 0x83485708245C8948ULL, 0x74894808245C8948ULL, 0x83485708245C8948ULL, 0x4808588948C48B48ULL, 0x8B4820EC83485340ULL, 0x7D0D8B4828EC8348ULL, 0xC300000110818B48ULL, 0x83485710245C8948ULL },
    { 0xEC81485441E08948ULL, 0x28A88D4855E08948ULL, 0x74894808245C8948ULL, 0x4800003420898B48ULL, 0x8B48028B38EC8348ULL, 0x8D49575355E38949ULL, 0x4800001648918B48ULL, 0xBD0D8B4828EC8348ULL, 0x00B98030EC834853ULL, 0x000158EC81485753ULL, 0x0038798018EC8348ULL, 0xEC81485441E38949ULL, 0x81485708245C8948ULL, 0x83485708245C8948ULL, 0x688D485355E08948ULL, 0x6C894808245C8948ULL, 0x0A84C62474C08445ULL, 0x74894808245C8948ULL, 0xCB894820EC834853ULL, 0x4854415756E38949ULL, 0x83485708245C8948ULL, 0x83485708245C8948ULL, 0x74894808245C8948ULL, 0x83485708245C8948ULL, 0x4808588948E08948ULL, 0xCB894820EC834853ULL, 0x9D0D8B4828EC8348ULL, 0xC300000110818B48ULL, 0x83485710245C8948ULL },
};
static const Addresses* A;                               // of the running game

struct alignas(16) Mat4 { float m[16]; };
static float g_playerPos[3];
static uint8_t* g_max;                                   // the player's CCharacter
static uint8_t* g_player;                                // CPlayer, whose character he is
static uint8_t* g_car;                                   // the motorcycle at hand: Max on it or near it
static uint8_t* volatile g_trackedChassis;               // its CPhysicsVehicleChassis (+0x1648)
static float g_track;                                    // tests: > 0 = telemetry in the log
static bool g_rider = !MOTO_LAB;                         // balance in the air and on the ground, pushing it back
static float g_mountRate = 1.f;                          // tests: getting on and off slower, for pictures
static float g_afterT;                                   // tests: > 0 = how he moves after a throw is logged
static const uint32_t FALL_STATE = 0x8EAD845C;
static bool AnotherCars();
static bool CarGone();                                   // is g_car no longer a car? then it is forgotten
static float BackKey();
static volatile bool g_rideOn;
#if MOTO_LAB
static void SeatTrace();
#endif
// something the game's memory did not have: said, and true when the feature is to be switched off
static bool Fault(const char* what) {
    static int n; Say("%s: fault", what);
    return MOTO_LAB || ++n > 20;
}
static void GunKeep();

static float GroundY(float x, float fromY, float z) {
    alignas(16) float p[4] = { x, fromY, z, 0 };
    __try { return ((float (*)(const float*))A->GroundHeight)(p); } __except (EXCEPTION_EXECUTE_HANDLER) { return -1e9f; }
}

static void SetCar(const Mat4& m, const float* vel, const float* ang, uint8_t* car = g_car) {
    alignas(16) float v[4] = { vel[0], vel[1], vel[2], 0 }, w[4] = { ang[0], ang[1], ang[2], 0 };
    __try {
        ((void (*)(void*, const float*))A->SetTransform)(car + 8, m.m);
        if (*(uint8_t**)(car + 0x3420)) {
            ((void (*)(void*, const float*))A->SetVelocity)(car, v);
            ((void (*)(void*, const float*))A->SetAngVel)(car, w);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("set transform faulted"); }
}

// the chassis moves its centre of mass by the wheelie input before each physics step; scaled here for the tracked car only
// CPhysicsVehicleChassis::UpdateCombinedCenterOfMass (chassis)
static float g_leanFwd = MOTO_LAB ? 1.f : 0.f, g_leanBack = MOTO_LAB ? 1.f : 0.3f;
typedef void (*UpdateCom_t)(uint8_t*);
static UpdateCom_t o_UpdateCom;
static void h_UpdateCom(uint8_t* ch) {
    if (ch && ch == g_trackedChassis) {
        if (BackKey() > 0.1f) *(float*)(ch + 0x410) = 0.f;           // the auto brake (SetAutoBrake): on whenever there is no throttle, it would hold the wheels he rolls
        float* in = (float*)(ch + 0x40C);
        float keep = *in;
        *in = keep * (keep > 0.f ? g_leanFwd : g_leanBack);
        o_UpdateCom(ch);
        *in = keep;
        return;
    }
    o_UpdateCom(ch);
}

// a vehicle whose 4th wheel is off (the motorcycle) has no handbrake of its own: CVehicle::SetHandbrakeInput writes its value
// into the BRAKE input (+0x3FC) every frame, so a released handbrake wipes out the brake / reverse key just read. Tracked car only:
// a released handbrake leaves the brake alone, the value goes to the handbrake input (+0x404), which GetBrakingTorque
// 0x140843670 reads by itself (x MaxHandbrakeTorque of each wheel: rear only), so the handbrake locks the rear wheel alone.
// CVehicle::SetHandbrakeInput (vehicle, float)
typedef void (*SetHandbrake_t)(uint8_t*, float);
static SetHandbrake_t o_SetHandbrake;
static void h_SetHandbrake(uint8_t* v, float x) {
    uint8_t* ch = v ? *(uint8_t**)(v + 0x1648) : nullptr;
    if (ch && ch == g_trackedChassis) {
        uint8_t* wheels = *(uint8_t**)(ch + 0x3E8);
        if (wheels && wheels[0x6DD]) { *(float*)(ch + 0x404) = fmaxf(0.f, x); return; }
    }
    o_SetHandbrake(v, x);
}

// first person on the motorcycle. The game's camera hangs from the seat (firstPersonDrivingOffset of the entity), but this rider moves: his eyes
// go 20 cm forward at speed, 13 cm aside in a turn, and it ended up inside his head. Here it goes with his head, a little behind the eyes and looking a
// little down, so that the bars, the hands and the mirrors are in the picture; it turns a little into the curve and leans half as much as the bike.
// His head is put back out of the picture meanwhile (it still throws its shadow)
static const float EYE_BACK = 0.13f, EYE_DOWN = 0.21f, EYE_LEVEL = 0.5f, EYE_TURN = 0.30f, EYE_ASIDE = 0.6f;     // m, rad, share of the lean taken away, of his head's turn, of its way aside
static bool g_first; static float g_firstT;                                 // the game shows its first person view, for how long
static float g_eyeCam[3], g_eyeYaw;                                         // where that camera is in the bike's frame, rad to the right
static bool g_eyes = true;
static volatile bool g_eyeOn; static float g_eye[3], g_look[3];             // his eyes and where his face points, in the bike's frame; made with the pose
static bool FirstPersonOn() { __try { return ((bool (*)())A->FirstPersonOn)(); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }

// Max's full-body state machine (CAnimatedModel ch+0x1B20: rule systems at ch+0x1B50, 16 bytes each) and his ragdoll
// (parameter set id ch+0x3128, instance ch+0x3130), and the game's own way to take him out of a seat at once
// CCharacter::ForceNeutralState: AbortDriving + leaves the interaction graph
static uint8_t* RuleSystem(int i) {
    uint8_t** b = *(uint8_t***)(g_max + 0x1B50); uint8_t** e = *(uint8_t***)(g_max + 0x1B58);
    return b && b + 2 * i < e ? b[2 * i] : nullptr;
}
static uint32_t StateId(int i) {                         // CCharacter::GetStateByIndex -> CHashString const&
    if (!RuleSystem(i)) return 0;
    const uint32_t* id = ((const uint32_t* (*)(uint8_t*, unsigned))A->StateByIndex)(g_max, (unsigned)i);
    return (uintptr_t)id < 0x10000 ? 0 : *id;
}
static bool RagdollOn() {
    uint8_t* r = *(uint8_t**)(g_max + 0x3130);
    return r && *(int*)(r + 0xA0) == 1;
}
static float g_throwV[3], g_throwT;                      // > 0 = waiting for the ragdoll to be made, it starts at this velocity

// CCharacter::DoSyncRagdollState makes the ragdoll and starts it at the character's own velocity (ch+0x378, InitRagdollVelocity), which is
// 0 after ForceNeutralState (Max dropped on the spot): the throw's velocity is put there first
typedef void (*DoSync_t)(uint8_t*, float);
static DoSync_t o_DoSync;
static void h_DoSync(uint8_t* ch, float dt) {
    bool ours = g_throwT > 0.f && ch == g_max && !*(void**)(ch + 0x3130) && *(uint32_t*)(ch + 0x3128);
    if (ours) memcpy(ch + 0x378, g_throwV, 12);
    o_DoSync(ch, dt);
    if (ours && *(void**)(ch + 0x3130)) {
        g_throwT = 0.f;
        Say("throw: ragdoll %08X made, starts at %.1f %.1f %.1f", *(uint32_t*)(ch + 0x3128), g_throwV[0], g_throwV[1], g_throwV[2]);
    }
}

// the rider. In the air the bike is turned to a whole attitude (nose along the flight path, wheels to the slope it will land on, upright), the
// shortest way round, also out of a somersault. The player's keys move that aim: forward / back tip it (a key held since the
// take-off is throttle or brake, it counts when pressed anew), left / right turn and lean it and bend the flight path a little.
// On the ground: nose-over / loop-over stopped (one wheel down), spinning out damped (not with the handbrake), a fallen bike stood up.
static const float DEG = 57.29578f;
static float Clamp(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
static float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void Cross(const float* a, const float* b, float* o) { o[0] = a[1] * b[2] - a[2] * b[1]; o[1] = a[2] * b[0] - a[0] * b[2]; o[2] = a[0] * b[1] - a[1] * b[0]; }
// angular velocity w pulled towards the turn from the car's axes m (rows right, up, back) to heading (fx, fz), pitch (nose up), roll (right side up)
static float TurnTo(float* w, const float* m, float fx, float fz, float pitch, float roll, float gain, float top, float step) {
    float b[3] = { -fx * cosf(pitch), -sinf(pitch), -fz * cosf(pitch) }, y[3] = { 0, 1, 0 }, r0[3], u0[3], d[9];
    Cross(y, b, r0);
    float n = sqrtf(Dot(r0, r0));
    if (n < 1e-3f) return 0.f;
    for (float& x : r0) x /= n;
    Cross(b, r0, u0);
    for (int i = 0; i < 3; i++) { d[i] = r0[i] * cosf(roll) + u0[i] * sinf(roll); d[6 + i] = b[i]; }
    Cross(b, d, d + 3);
    float ax[3] = {}, tr = 0;
    for (int k = 0; k < 3; k++) { float c[3]; Cross(m + 4 * k, d + 3 * k, c); for (int i = 0; i < 3; i++) ax[i] += c[i]; tr += Dot(m + 4 * k, d + 3 * k); }
    float angle = acosf(Clamp((tr - 1.f) * 0.5f, -1.f, 1.f)), len = sqrtf(Dot(ax, ax));
    if (len < 0.05f) { if (angle < 1.f) len = 1.f; else { memcpy(ax, m + 8, 12); len = 1.f; } }      // half a turn: any axis does, roll over
    float speed = fminf(top, gain * angle), dw[3], l = 0;
    for (int i = 0; i < 3; i++) { dw[i] = ax[i] / len * speed - w[i]; l += dw[i] * dw[i]; }
    l = sqrtf(l);
    float k = l > step ? step / l : 1.f;
    for (int i = 0; i < 3; i++) w[i] += dw[i] * k;
    return angle * DEG;
}
static volatile bool g_mounting; static volatile int g_mountLift;       // getting on or off; getting on a lying one: 1 it lies towards him, 2 away
static inline bool Lifting() { return g_mounting && g_mountLift; }       // the game may have him seated before it is up: no fall
static void ThrowMax(float up, uint32_t state);
static void FallDamage(float speed);
static bool g_stand = !MOTO_LAB, g_parked;
static bool g_stands = true, g_known;                    // the one just taken up: does it stand; ours has been ridden or stood still on its stand
static volatile float g_dustFront = MOTO_LAB ? 0.f : 4.5f, g_dust = MOTO_LAB ? -1.f : 9.f;                     // < 0 = the game's
// a motorcycle has no reverse gear: he pushes it back with his feet. The reverse key (the game writes it to the throttle, +0x3F8, once
// the gear is -1) goes to him instead, so the engine turns nothing: no torque, no wheelspin, no load for its sound and the exhaust.
// Meanwhile the engine is silent: its sound module (CSMod_EngineController, CVehicleSounds +0x10; car +0x598) is switched off with the message
// CVehicleSounds::SetEnabled sends (0xE02A6D7B, 0 / 1; the module's flag is +0x171). Neither CVehicle::StopEngine nor CVehicleSounds::StopEngine:
// after them the game drops every driving input, gear 0, until the engine is started again
// CPhysicsVehicleChassis::SetReverseInput (chassis, float)
typedef void (*SetReverse_t)(uint8_t*, float);
static SetReverse_t o_SetReverse;
static volatile float g_stride;                          // rider::State.stride
static float g_backKey; static DWORD g_backKeyAt;
static uint8_t* g_quiet;                                 // the car whose engine is silent
static void h_SetReverse(uint8_t* ch, float x) {
    o_SetReverse(ch, x);
    if (!g_rider || !ch || ch != g_trackedChassis) return;
    uint8_t* ws = *(uint8_t**)(ch + 0x3E8);
    if (!ws || !ws[0x6DD]) return;                       // its 4th wheel is on: not the motorcycle
    int8_t& gear = *(int8_t*)(ch + 0xE0);
    // without throttle the game's transmission goes to 0 by itself, and there the key is the brake: held at -1 while the key is
    const bool held = gear == 0 && x > 0.1f && g_backKey > 0.1f && GetTickCount() - g_backKeyAt < 150 && *(float*)(ch + 0x3F8) <= 0.f;
    if (held) { gear = -1; *(float*)(ch + 0x3FC) = 0.f; }
    const bool back = gear < 0;
    g_backKey = back ? Clamp(x, 0.f, 1.f) : 0.f; g_backKeyAt = GetTickCount();
    if (back) *(float*)(ch + 0x3F8) = 0.f;
}
static float BackKey() { return GetTickCount() - g_backKeyAt < 150 ? g_backKey : 0.f; }
// while he pushes the bar turns as far as it takes for 33 deg/s at the speed it goes (Pablo; it was half the lock, 18 deg/s). The limit is
// the chassis' own (MaxSteeringAngle, the keys only turn the bar towards it: a smaller input would just turn it slower)
static const uintptr_t MAX_STEER = 0x418;                // CPhysicsVehicleChassis::SetMaxSteeringAngle, rad
static const float BACK_TURN = 33.f / 57.2958f, WHEELS = 1.71f;                       // rad/s; m between the axles as it turns
static float g_pace, g_astern;                           // how fast he wants to push it now, m/s: goes up with his legs, not at once; how fast it goes back
static void PushSteer(uint8_t* ch, float dt, bool pushing) {
    static uint8_t* of; static float full, slow;
    float& top = *(float*)(ch + MAX_STEER);
    if (of == ch && !pushing) { top = full; of = nullptr; }
    else if (of != ch && pushing && top > 0.f) { of = ch; full = top; slow = rider::BACK_PACE; Say("bar: at most %.2f instead of %.2f while he pushes", atanf(BACK_TURN * WHEELS / slow), full); }
    if (of == ch) { slow += (g_astern - slow) * (1.f - expf(-3.f * dt)); top = fminf(full, Clamp(atanf(BACK_TURN * WHEELS / fmaxf(slow, 0.9f)), 0.35f, 0.8f)); }
}
static uint8_t* EngineSound(uint8_t* car) {
    uint8_t* snd = *(uint8_t**)(car + 0x598); uint8_t* mod = snd ? *(uint8_t**)(snd + 0x10) : nullptr;
    return mod && *(int*)(mod + 8) ? mod : nullptr;
}
static void EngineHeard(uint8_t* mod, bool on) {
    int value[4] = { on, 0, 0, 0 };
    (*(void (***)(uint8_t*, uint32_t, const int*, void*, int))mod)[1](mod, 0xE02A6D7B, value, nullptr, 0);
}
static void PushEngine(float dt, bool pushing, bool riding, bool forward) {
    static float t;
    uint8_t* mod = EngineSound(g_car);
    if (!mod) { g_quiet = nullptr; return; }
    if (g_quiet != g_car) {
        g_quiet = nullptr; t = pushing && mod[0x171] ? t + dt : 0.f;
        if (t > 0.12f) { g_quiet = g_car; t = 0.f; EngineHeard(mod, false); Say("engine: silent, he pushes"); }
        return;
    }
    t = pushing ? 0.f : t + dt;
    if (forward || !riding || t > 1.5f) { EngineHeard(mod, true); g_quiet = nullptr; t = 0.f; Say("engine: heard again (%s)", forward ? "he rides off" : !riding ? "he got off" : "he waits"); }
}
static void Rider(float dt) {
    static float air, held, down, yawT;
    static bool said, saidSpin, saidNose;
    if (!g_car || !g_trackedChassis || !g_max || CarGone() || Lifting()) { air = down = 0.f; return; }
    __try {
        uint8_t* ch = *(uint8_t**)(g_car + 0x1648);
        uint8_t* ws = ch == g_trackedChassis ? *(uint8_t**)(ch + 0x3E8) : nullptr;
        if (!ws || StateId(1) != 0x57984508) { air = down = 0.f; return; }
        float m[16]; memcpy(m, g_car + 0x208, 64);
        float d[3] = { g_playerPos[0] - m[12], g_playerPos[1] - m[13], g_playerPos[2] - m[14] };
        if (Dot(d, d) > 2.25f) { air = down = 0.f; return; }                          // nobody in the saddle
        float* w = (float*)(*(uint8_t**)(ch + 8) + 0xF0);
        float* v = w - 4;
        bool front = ws[0x74] != 0, rear = ws[2 * 0x1C0 + 0x74] != 0;
        float in = *(float*)(ch + 0x40C), left = -*(float*)(ch + 0x408), hand = *(float*)(ch + 0x404);
        float h = sqrtf(v[0] * v[0] + v[2] * v[2]);
        float nose[2] = { -m[8], -m[10] }, nl = sqrtf(nose[0] * nose[0] + nose[1] * nose[1]);
        if (nl > 1e-3f) { nose[0] /= nl; nose[1] /= nl; }
        float pitch = asinf(Clamp(-m[9], -1.f, 1.f)), roll = asinf(Clamp(m[1], -1.f, 1.f));
        float high = m[13] - GroundY(m[12], m[13] + 1.f, m[14]);

        // lying on its side at walking pace; past 65 deg at once: the game's own balance rights it within 0.1 s
        bool lying = h < 4.f && m[5] < 0.62f && high < 1.5f && high > -1.f;
        down = lying ? (m[5] < 0.42f && high < 0.5f ? 1.f : down + dt) : (down > 0.4f && m[5] < 0.9f && h < 5.f ? down : 0.f);
        if (down > 0.4f) {                                                             // it stays down, he comes off
            Say("rider: fell over at %.1f m/s (roll %.0f, up %.2f)", h, roll * DEG, m[5]);
            down = air = 0.f; g_parked = false;
            ThrowMax(1.f, FALL_STATE); FallDamage(h);
            return;
        }
        if (front || rear) {
            air = 0.f; said = false; held = in;
            const float astern = Dot(v, m + 8), key = BackKey();
            static DWORD told;
            if (g_track > 0.f && (key > 0.f || g_quiet) && GetTickCount() - told > 200) {
                told = GetTickCount(); uint8_t* mod = EngineSound(g_car);
                Say("back: key %.1f gear %d, %.2f m/s, turns %.0f deg/s, bar %.0f deg, roll %.1f, throttle %.2f brake %.2f auto %.2f hand %.2f, rear wheel %.1f rad/s, step %.2f, engine %d heard %d", key, *(int8_t*)(ch + 0xE0), astern, w[1] * DEG, *(float*)(ws + 0x15C) * DEG, roll * DEG,
                    *(float*)(ch + 0x3F8), *(float*)(ch + 0x3FC), *(float*)(ch + 0x410), hand, *(float*)(ws + 2 * 0x1C0 + 0x168), g_stride, g_car[0x3D5], mod ? mod[0x171] : -1);
            }
            if (key > 0.1f) *(float*)(ch + 0x410) = 0.f;
            g_astern = astern;
            if (key <= 0.1f) g_pace = Clamp(astern, 0.f, rider::BACK_PACE);
            if (*(int8_t*)(ch + 0xE0) < 0) {                                           // his legs: what they push with (the ground takes some of it, hence the 1.12), and brake with when the key is let go
                if (key > 0.1f) g_pace = Clamp(Clamp(rider::BACK_PACE * key, g_pace - 8.f * dt, g_pace + 5.f * dt), 0.f, fmaxf(astern, 0.f) + 0.7f);
                const float dv = key > 0.1f ? Clamp(1.12f * g_pace * rider::BackPulse(g_stride) - astern, -25.f * dt, 20.f * dt) : astern > 0.f ? fmaxf(-astern, -5.f * dt) : 0.f;
                for (int i = 0; i < 3; i++) v[i] += m[8 + i] * dv;
                if (key > 0.1f && astern > 0.2f) {                                     // the bike rocks to the foot that pushes, about 1 degree
                    const float f = 6.2831853f * astern / rider::STRIDE, a = 0.020f * f * f * cosf((g_stride - 0.30f) * 6.2831853f) * dt;
                    for (int i = 0; i < 3; i++) w[i] -= m[8 + i] * a;
                }
            }
            if (front && rear) {
                saidNose = false;
                float side = 0.f;                                                      // the angle from the nose to where it is going, > 0 = going left of it
                if (h > 8.f && nose[0] * v[0] + nose[1] * v[2] > 0.f) side = asinf(Clamp((nose[1] * v[0] - nose[0] * v[2]) / h, -1.f, 1.f));
                yawT = fabsf(side) > 0.2f && hand < 0.1f && m[5] > 0.6f ? yawT + dt : 0.f;
                if (yawT > 0.f) {
                    float want = Clamp(4.f * (side - (side > 0 ? 0.15f : -0.15f)), -2.5f, 2.5f);
                    if (want * w[1] < 0.f || fabsf(w[1]) < fabsf(want)) w[1] += Clamp(want - w[1], -8.f * dt, 8.f * dt);
                    if (!saidSpin && fabsf(side) > 0.35f) { saidSpin = true; Say("rider: spin caught (going %.0f deg off the nose, turn rate %.1f, %.0f m/s)", side * DEG, w[1], h); }
                } else saidSpin = false;
            } else if (m[5] > 0.f) {                                                   // one wheel down: tipping past 20 deg nose down / 40 up of the ground is stopped
                float t = 0.7f, slope = atanf((GroundY(m[12] + nose[0] * t, m[13] + 1.5f, m[14] + nose[1] * t) - GroundY(m[12] - nose[0] * t, m[13] + 1.5f, m[14] - nose[1] * t)) / (2 * t));
                float off = pitch - Clamp(slope, -0.8f, 0.8f), rate = Dot(w, m), want = rate;
                if (!rear && off < -0.35f) want = fmaxf(rate, 1.5f);
                if (!front && off > 0.70f) want = fminf(rate, -1.5f);
                if (want != rate) {
                    float now = rate + Clamp(want - rate, -45.f * dt, 45.f * dt);
                    for (int i = 0; i < 3; i++) w[i] += m[i] * (now - rate);
                    if (!saidNose) { saidNose = true; Say("rider: %s stopped (%.0f deg off the ground, rate %.1f)", rear ? "loop-over" : "nose-over", off * DEG, rate); }
                }
            }
            return;
        }
        if (m[5] < 0.7f && h < 5.f && high < 0.45f && fabsf(v[1]) < 2.f) { air = 0.f; return; }     // no wheel down, but on its side on the ground: not a jump, it stays there
        air += dt;
        if (air < 0.03f) return;
        if (in * held <= 0.01f) held = 0.f;
        float push = held != 0.f ? 0.f : in;
        float fx = nose[0], fz = nose[1];
        if (h > 4.f && (m[5] < 0.3f || nose[0] * v[0] + nose[1] * v[2] > 0.3f * h)) { fx = v[0] / h; fz = v[2] / h; }
        // where the flight ends (it falls at 1.9 g there) and how that ground slopes along it
        float aim = 0.f, hit = 1.3f;
        if (h > 4.f) {
            for (float t = 0.1f; t <= 1.25f; t += 0.1f) {
                float x = m[12] + v[0] * t, z = m[14] + v[2] * t, y = m[13] + v[1] * t - 0.5f * 18.6f * t * t;
                if (y - GroundY(x, m[13] + 2.f, z) < 0.05f) {
                    aim = atanf((GroundY(x + fx * 0.8f, m[13] + 3.f, z + fz * 0.8f) - GroundY(x - fx * 0.8f, m[13] + 3.f, z - fz * 0.8f)) / 1.6f);
                    hit = t; break;
                }
            }
            if (hit > 1.2f) aim = 0.5f * atanf(v[1] / h);
        }
        aim = Clamp(aim, -0.6f, 0.6f) - push * (push > 0.f ? 0.44f : 0.60f);
        float yaw = 0.30f * left, tx = fx * cosf(yaw) + fz * sinf(yaw), tz = fz * cosf(yaw) - fx * sinf(yaw);          // > 0 = to the left
        if (h > 4.f && fabsf(left) > 0.05f) {                                          // the path bends 5 m/s2, to choose where to land
            float a = left * fminf(0.6f, 5.f / h) * dt, x = v[0] * cosf(a) + v[2] * sinf(a), z = v[2] * cosf(a) - v[0] * sinf(a);
            v[0] = x; v[2] = z;
        }
        float off = TurnTo(w, m, tx, tz, aim, 0.30f * left, 6.f, 4.5f, 30.f * dt);
        if (!said) { said = true; Say("rider: air, %.0f deg to turn, nose aim %.0f, lands in %.1f s, keys %.1f held %.1f left %.1f", off, aim * DEG, hit, in, held, left); }
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("rider: fault, this car is dropped"); g_car = nullptr; g_trackedChassis = nullptr; air = down = 0.f; }
}

static void Ride(float dt) {
    Rider(dt);
    __try {
        uint8_t* ch = g_car ? *(uint8_t**)(g_car + 0x1648) : nullptr;
        const bool ours = ch && ch == g_trackedChassis && !CarGone(), back = ours && *(int8_t*)(ch + 0xE0) < 0;
        if (ours) PushSteer(ch, dt, g_rideOn && BackKey() > 0.1f);
        if (!ours) g_quiet = nullptr;
        else PushEngine(dt, g_rideOn && back && BackKey() > 0.1f, g_rideOn, ours && !back && *(float*)(ch + 0x3F8) > 0.1f);
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_quiet = nullptr; Say("engine: fault"); }
}

// the rider's pose. CCharacter::UpdateIK runs after the animation and the game's own IK, before the skinning reads the pose.
// hkaPose (CPoseProducerImpl +0x38): skeleton +0, local transforms +8, model space +0x18 (hkQsTransform: pos, quat, scale, 0x30 bytes);
// hkaSkeleton: parents (short) +0x18, bones (name, 0x10 bytes) +0x28, count +0x30, reference pose +0x38. Character matrix ch +0x258
typedef void (*CharUpdateIK_t)(uint8_t*, float);
static CharUpdateIK_t o_CharUpdateIK;

// what rider_pose.h needs to know, collected on the game thread (RiderInput: the ground is a query), used when Max's pose is made
static bool g_ridePose = !MOTO_LAB;
static rider::In g_rideIn;
static volatile float g_mountLean;      // getting on or off: the lean the bike should have
static volatile bool g_mountOff; static rider::Mount g_mountNow; static float g_mountReal;         // getting off: Max is put where his body is (the game has him on the right)
static const float LEAN_STAND = 0.13f;                   // rad, to its left, on its side stand
static void RiderInput(float dt) {
    static float vel[3], acc[2];
    static uint8_t* of;
    bool on = false;
    if (g_ridePose && g_car && g_trackedChassis && g_max && dt > 0.f) __try {
        uint8_t* ch = *(uint8_t**)(g_car + 0x1648);
        uint8_t* ws = ch == g_trackedChassis ? *(uint8_t**)(ch + 0x3E8) : nullptr;
        uint32_t s0 = StateId(0);                            // sitting in the vehicle, on the ground or in the air; not getting on, off, thrown
        bool ride = StateId(1) == 0x57984508, seat = s0 == 0xBE0E9DBB || s0 == 0x82C82050 || s0 == 0x12C2BDA5;       // seat: just sat down, still getting on
        if (ws && (ride || seat)) {
            // any other state in the saddle is a weapon's (drawn BDC37570 0.13 s, aim C6F0C364, fire 39D165D7 DCF1ED39 2176BCDE, away D26B4990 1.2 s)
            const bool gun = ride && !(s0 == 0xBCB67CD6 || s0 == 0x0FD8571B || s0 == 0x753A4B6C || s0 == 0xA1DD6995 || s0 == 0xEA7DC0B2 || s0 == 0xCF5CF9B6);     // CF5CF9B6 = backwards
            float m[16]; memcpy(m, g_car + 0x208, 64);
            float d[3] = { g_playerPos[0] - m[12], g_playerPos[1] - m[13], g_playerPos[2] - m[14] };
            const float* v = (float*)(*(uint8_t**)(ch + 8) + 0xE0);
            float sx = Dot(d, m), sy = Dot(d, m + 4) - 0.863f, sz = Dot(d, m + 8) - 0.422f;
            if (sx * sx + sy * sy + sz * sz < (ride ? 0.25f : 0.0025f)) {
                if (of != g_car) { memcpy(vel, v, 12); acc[0] = acc[1] = 0; of = g_car; }
                float a[3] = { (v[0] - vel[0]) / dt, (v[1] - vel[1]) / dt, (v[2] - vel[2]) / dt }, k = 1.f - expf(-15.f * dt);
                memcpy(vel, v, 12);
                acc[0] += (Clamp(-Dot(a, m + 8), -40.f, 40.f) - acc[0]) * k; acc[1] += (Clamp(Dot(a, m + 4), -60.f, 60.f) - acc[1]) * k;
                rider::In in; in.away = gun && s0 == 0xD26B4990; in.aim = gun && !in.away; in.fire = in.aim && s0 != 0xBDC37570 && s0 != 0xC6F0C364;
                in.speed = -Dot(v, m + 8); in.steer = *(float*)(ws + 0x15C); in.turn = Clamp(*(float*)(ch + 0x408), -1.f, 1.f);
                in.gas = Clamp(*(float*)(ch + 0x3F8), 0.f, 1.f); in.brake = Clamp(*(float*)(ch + 0x3FC), 0.f, 1.f);
                in.weight = Clamp(*(float*)(ch + 0x40C), -1.f, 1.f); in.roll = -asinf(Clamp(m[1], -1.f, 1.f));
                in.accel = acc[0]; in.rise = acc[1]; in.air = !ws[0x74] && !ws[2 * 0x1C0 + 0x74];
                in.up[0] = m[1]; in.up[1] = m[5]; in.up[2] = m[9]; in.back = *(int8_t*)(ch + 0xE0) < 0 ? BackKey() : 0.f; in.spin = v[5];
                for (int f = 0; f < 2; f++) {
                    float x = f ? -0.36f : 0.36f, y = -0.05f, z = 0.05f, w[3];
                    for (int i = 0; i < 3; i++) w[i] = m[12 + i] + x * m[i] + y * m[4 + i] + z * m[8 + i];
                    float g = GroundY(w[0], w[1] + 1.f, w[2]) - w[1];                    // how far the ground is over that point, along the world's up
                    in.ground[f] = m[5] > 0.3f && fabsf(g) < 1.f ? y + g * m[5] - 0.863f : -0.863f;
                }
                g_rideIn = in; on = true;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { on = false; }
    if (!on) of = nullptr;
    g_rideOn = on;
}

// room to get off on the left, where the stand is: ground at about the bike's height (a wall is higher ground, a cliff lower)
static bool LeftFree(const float* c) {
    float l = sqrtf(c[8] * c[8] + c[10] * c[10]); if (l < 0.3f) return true;
    const float bx = c[8] / l, bz = c[10] / l;                                  // back, along the ground; right = (bz, -bx)
    static const float P[4][2] = { { -0.6f, 0.3f }, { -0.9f, 0.4f }, { -1.1f, 0.4f }, { -0.8f, 0.75f } };
    for (auto& p : P) if (fabsf(GroundY(c[12] + bz * p[0] + bx * p[1], c[13] + 1.8f, c[14] - bx * p[0] + bz * p[1]) - c[13]) > 0.45f) return false;
    return true;
}

// the weapon in the saddle: the game hangs it on the hand the moment he aims; it stays in the holster until our hand is there
static const uint32_t HAND_BONE = 0xD563CE1E, HOLSTER_BONE = 0x1C1ED73D, HOLSTER2_BONE = 0x27856FCA;       // AttachHandRight, sm_RightLegGunHolster_v2, _size2
static float g_gunRaise; static uint8_t* g_gunItem; static uint32_t g_gunHangs = HOLSTER_BONE; static bool g_gunKept, g_gunKeep, g_gunBack;      // back: he has put it away himself, a little before the game does
static uint32_t* GunBone() { return (uint32_t*)(g_gunItem + 0x144); }                              // CItemObject::GetAttachBone
static void GunLook(rider::In& in) {                       // before the pose: is it in the hand
    uint8_t* held = *(uint8_t**)(g_max + 0x440);
    if (held != g_gunItem) { g_gunItem = held; g_gunKept = false; }
    in.inhand = held && (g_gunKept || *GunBone() == HAND_BONE);
    if (held && !g_gunKept && (*GunBone() == HOLSTER_BONE || *GunBone() == HOLSTER2_BONE)) g_gunHangs = *GunBone();
    in.holster = g_gunHangs == HOLSTER2_BONE ? 154 : 153;
}
static void GunKeep() {                                    // every frame, after the pose (or without one: then it goes where the game has it)
    if (g_gunItem && *(uint8_t**)(g_max + 0x440) == g_gunItem) {
        if (g_gunKeep && *GunBone() == HAND_BONE) {              // (the game hangs it on the hand again when the drawing state ends)
            if (!g_gunKept) Say("gun: kept in the holster");
            *GunBone() = g_gunHangs; g_gunKept = true;
        }
        else if (!g_gunKeep && g_gunKept) { if (!g_gunBack && *GunBone() == g_gunHangs) *GunBone() = HAND_BONE; g_gunKept = false; Say("gun: %s", g_gunBack ? "put away" : "in the hand"); }
    } else { g_gunItem = nullptr; g_gunKept = false; }
    g_gunKeep = false;
}
static void RiderApply() {
#if MOTO_LAB
    SeatTrace();
#endif
    static rider::State st;
    static float weight;
    static LARGE_INTEGER last, freq;
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    if (!freq.QuadPart) { QueryPerformanceFrequency(&freq); last = now; }
    float dt = fminf((float)((double)(now.QuadPart - last.QuadPart) / freq.QuadPart), 0.1f);
    last = now;
    // getting on and off (mount_pose.h). The game's own car door animation is covered; ours takes longer, the bike is held meanwhile (Stand)
    static rider::Mount mo; static bool mount; static float mw, quit; static uint32_t was;
    static rider::Out shown, snap; static bool snapOn;        // broken into by another one: blended from where he is
    uint32_t s0 = StateId(0);
    const float* c = (float*)(g_car + 0x208); const float* mm = (float*)(g_max + 0x1D8);
    if (s0 != was) {
        bool on = s0 == 0x4C215C7B || s0 == 0x99C561EF, off = s0 == 0x2F27287F && (weight > 0.5f || mount) && fabsf(g_rideIn.speed) < 3.f;
        const bool lies = g_car && c[5] < 0.75f;                 // (no bike yet: c is not to be read) lifted and got on in one movement
        if (g_car && (on || (off && !lies))) {
            float d[3] = { mm[12] - c[12], mm[13] - c[13], mm[14] - c[14] };
            if (Dot(d, d) < 6.25f && !(on && AnotherCars())) {
                const float lean = atan2f(c[1], c[5]); float gx[3];                      // G, the bike's heading but upright
                for (int i = 0; i < 3; i++) gx[i] = c[i] * cosf(lean) - c[4 + i] * sinf(lean);
                const float x = Dot(d, gx), z = Dot(d, c + 8), top = lean > 0 ? -1.f : 1.f;
                snapOn = mount && mw > 0.5f; if (snapOn) snap = shown;
                mo = rider::Mount(); mo.off = off; mo.s = off ? (LeftFree(c) ? -1.f : 1.f) : x > 0.f ? 1.f : -1.f;
                if (on && lies) { mo.lift = x * top > 0.45f ? 1 : 2; mo.s = mo.lift == 1 ? top : -top; mo.lean0 = lean; }
                if (on) rider::MountStart(mo, x, z, atan2f(-Dot(mm + 8, gx), Dot(mm + 8, c + 8)));
                mount = true; mw = off || snapOn ? 1.f : 0.f; quit = 0.f; g_mountReal = 0.f;
                Say("mount: getting %s, %s side%s; from %.2f %.2f, %d steps, starts at %.2f", off ? "off" : "on", mo.s > 0 ? "right" : "left",
                    mo.lift == 1 ? ", lifting it (it lies towards him)" : mo.lift == 2 ? ", lifting it (it lies away from him)" : "", x, z, mo.steps, mo.t);
            }
        }
        was = s0;
    }
    if (!g_car) mount = false;                                // it is gone: c is not to be read below
    if (mount) {
        const rider::Seq& K = rider::MountSeq(mo);
        const bool riding = StateId(1) == 0x57984508;
        bool good = g_car && (mo.off ? mo.t < K.seat ? !RagdollOn() : s0 == 0x2F27287F || s0 == 0xFB75C3AC || s0 == 0x8CDEDC4B
                                     : s0 == 0x4C215C7B || s0 == 0x99C561EF || s0 == 0xB7C2C26A || s0 == 0xBE0E9DBB || s0 == 0x82C82050 || s0 == 0x12C2BDA5 || riding);
        mo.t += dt * g_mountRate * rider::MOUNT_PACE; g_mountReal += dt;
        if (s0 == FALL_STATE) mw = 0.f;
        else if (!good) mw -= dt / 0.25f;
        else if (mo.off) mw = fminf(1.f, (K.T - mo.t) / 0.4f);
        else {
            mw = fminf(1.f, mw + dt / 0.15f);
            // done, or he sits and the player rides off
            if (quit > 0.f || (riding && (mo.t > K.T - 0.3f || (mo.t > K.seat && (g_rideIn.gas > 0.1f || g_rideIn.brake > 0.1f))))) quit += dt / 0.3f;
        }
        if (mw <= 0.f || quit >= 1.f) { weight = quit >= 1.f && mw > 0.f && g_rideOn ? 1.f : 0.f; mount = false; }
    }
    g_mountLean = mount ? rider::MountLean(mo) : 0.f; g_mountNow = mo; g_mountOff = mount && mo.off && mw > 0.05f; g_mounting = mount && quit <= 0.f; g_mountLift = g_mounting ? mo.lift : 0;
    if (weight <= 0.f && g_rideOn && !mount) st = rider::State();
    if (StateId(1) != 0x57984508 && StateId(0) == FALL_STATE) weight = 0.f;                // thrown: the ragdoll has him
    weight = Clamp(weight + (g_rideOn ? dt / 0.4f : -dt / 0.25f), 0.f, 1.f);
    if (weight <= 0.f && !mount) return;
    uint8_t* prod = *(uint8_t**)(*(uint8_t**)(g_max + 0x1C30) + 0x88);
    uint8_t** pose = *(uint8_t***)(prod + 0x38);
    uint8_t* sk = pose[0];
    if (*(int*)(sk + 0x30) != rider::BONES) return;
    ((void (*)(void*))A->SyncModel)(pose);                    // syncModelSpace
    ((void (*)(void*))A->SyncLocal)(pose);                    // syncLocalSpace
    float* local = (float*)pose[1];
    static rider::Q q[rider::BONES]; static rider::V p[rider::BONES]; static rider::Out o;
    for (int i = 0; i < rider::BONES; i++) { memcpy(&p[i], local + 12 * i, 12); memcpy(&q[i], local + 12 * i + 4, 16); }
    float w;
    static rider::Q model[rider::BONES];
    for (int i = 0; i < rider::BONES; i++) memcpy(&model[i], (float*)pose[3] + 12 * i + 4, 16);
    rider::In in = g_rideIn; in.dt = fmaxf(dt, 0.001f); in.first = g_first && g_eyes;
    if (!g_rideOn || mount) in.aim = in.fire = in.away = false;
    GunLook(in); in.model = model;
    static float lastCar[16]; static uint8_t* lastOf;
    if (lastOf == g_car && g_rideOn) {
        const float d[3] = { c[12] - lastCar[12], c[13] - lastCar[13], c[14] - lastCar[14] };
        in.moved = Dot(d, d) < 1.f; in.step[0] = Dot(d, c); in.step[1] = Dot(d, c + 8); in.turned = atan2f(Dot(lastCar + 8, c), Dot(lastCar + 8, c + 8)) * -1.f;
    }
    lastOf = g_car; if (g_car) memcpy(lastCar, c, 64);
    rider::Pose(in, st, q, p, o);
    g_gunKeep = o.keep && in.inhand; g_gunBack = !o.drawn && !in.aim && in.inhand; g_gunRaise = st.reach + st.raise;
    g_stride = st.stride;
    w = rider::smooth(weight);
    if (mount) {
        static rider::Out om;
        // the bike's heading but upright (frame G), and how far the bike leans in it
        const float lean = atan2f(c[1], c[5]);
        float gx[3], gy[3]; const float* gz = c + 8;
        for (int i = 0; i < 3; i++) { gx[i] = c[i] * cosf(lean) - c[4 + i] * sinf(lean); gy[i] = c[4 + i] * cosf(lean) + c[i] * sinf(lean); }
        float ground[2];
        for (int f = 0; f < 2; f++) {
            rider::V a = rider::MountFoot(mo, f, lean); float at[3];
            for (int i = 0; i < 3; i++) at[i] = c[12 + i] + a.x * gx[i] + a.z * gz[i];
            float g = GroundY(at[0], at[1] + 1.f, at[2]) - at[1];
            ground[f] = fabsf(g) < 1.f ? rider::clampf(g * gy[1], -0.45f, 0.45f) : 0.f;
        }
        rider::MountPose(mo, lean, ground, q, p, om);
        float d[3] = { mm[12] - c[12], mm[13] - c[13], mm[14] - c[14] };
        auto in3 = [&](const float* a) { return rider::V{ Dot(a, gx), Dot(a, gy), Dot(a, gz) }; };
        rider::MountTo(om, rider::frame(in3(mm), in3(mm + 4), in3(mm + 8)), in3(d));
        // from the riding pose or another getting on / off, and into the riding pose
        auto blend = [](rider::Out& to, const rider::Out& from, float x) {       // x 1 = all of `to`
            for (int i = 0; i < rider::BONES; i++) if (to.set[i] && from.set[i]) to.q[i] = rider::slerp(from.q[i], to.q[i], x);
            to.hips = rider::mix(from.hips, to.hips, x);
            for (int i = 0; i < 2; i++) to.seat[i] = rider::mix(from.seat[i], to.seat[i], x);
        };
        if ((snapOn || mo.off) && mo.t < 0.3f) blend(om, snapOn ? snap : o, rider::smooth(mo.t / 0.3f));
        if (!mo.off) {
            if (quit <= 0.f) { st = rider::State(); const int f = rider::MountMirror(mo) ? 1 : 0; st.last = f; st.foot[f] = st.want[f] = 1.f; }         // he stays with that foot on the ground
            else blend(om, o, 1.f - rider::smooth(quit));
        }
        o = om; shown = om;
        w = rider::smooth(mw);
    }
    for (int i = 0; i < rider::BONES; i++) if (o.set[i]) {
        rider::Q r = w >= 1.f ? o.q[i] : rider::slerp(q[i], o.q[i], w);
        if (!(r.w * r.w <= 1.001f)) { st = rider::State(); return; }                    // not a number
        memcpy(local + 12 * i + 4, &r, 16);
    }
    for (int i = 0; i < 2; i++) if (int b = rider::LEG[i].seat) { rider::V t = rider::mix(p[b], o.seat[i], w); memcpy(local + 12 * b, &t, 12); }
    rider::V h = rider::mix(p[rider::HIPS], o.hips, w); memcpy(local + 12 * rider::HIPS, &h, 12);
    rider::Q hq = rider::slerp(q[rider::HIPS], { 0, 0, 0, 1 }, w); memcpy(local + 12 * rider::HIPS + 4, &hq, 16);
    uint32_t* flags = (uint32_t*)pose[5];
    for (int i = 0; i < rider::BONES; i++) flags[i] |= 2;     // model space to be made again from the local one
    ((uint8_t*)pose)[0x38] = 0;
    ((void (*)(void*))A->SyncModel)(pose);
    if (g_rideOn && g_car) {
        const float* md = (float*)pose[3]; const float* er = md + 12 * 19; const float* el = md + 12 * 22; const float* hq7 = md + 12 * 7 + 4;       // fRightEye, fLeftEye, Head
        const rider::V e{ (er[0] + el[0]) / 2, (er[1] + el[1]) / 2, (er[2] + el[2]) / 2 }, f = rider::rot({ hq7[0], hq7[1], hq7[2], hq7[3] }, { 0, 0, -1 });
        float ew[3], fw[3];
        for (int i = 0; i < 3; i++) { ew[i] = mm[12 + i] + e.x * mm[i] + e.y * mm[4 + i] + e.z * mm[8 + i] - c[12 + i]; fw[i] = f.x * mm[i] + f.y * mm[4 + i] + f.z * mm[8 + i]; }
        const float was[3] = { g_eye[0], g_eye[1], g_eye[2] }; const float k = g_eyeOn ? 1.f - expf(-9.f * dt) : 1.f;
        for (int r = 0; r < 3; r++) { g_eye[r] = Dot(ew, c + 4 * r); g_look[r] = Dot(fw, c + 4 * r); }
        const float at[3] = { g_eye[0], g_eye[1], g_eye[2] };
        for (int r = 0; r < 3; r++) g_eye[r] = was[r] + (at[r] - was[r]) * k;                     // softly: his body takes the bumps, the picture less
        g_eyeYaw += (Clamp(EYE_TURN * atan2f(g_look[0], -g_look[2]), -0.25f, 0.25f) - g_eyeYaw) * k;
        g_eyeCam[0] = g_eye[0] * EYE_ASIDE; g_eyeCam[1] = g_eye[1]; g_eyeCam[2] = g_eye[2] + EYE_BACK;
        g_eyeOn = true;
        static float away; away = Clamp(away + (g_first && g_eyes && g_firstT > 0.3f ? dt / 0.15f : -dt / 0.08f), 0.f, 1.f);
        if (away > 0.f) {                                     // the middle of his skull 9 cm behind the camera: nothing of it reaches the 10 cm where the picture begins
            const float to[3] = { g_eyeCam[0], g_eyeCam[1] - 0.01f, g_eyeCam[2] + 0.09f }; float d[3], wd[3];
            for (int r = 0; r < 3; r++) d[r] = (to[r] - (at[r] - 0.085f * g_look[r])) * away;
            for (int i = 0; i < 3; i++) wd[i] = d[0] * c[i] + d[1] * c[4 + i] + d[2] * c[8 + i];
            const int up = (*(int16_t**)(sk + 0x18))[rider::HEAD]; const float* nq = md + 12 * up + 4;
            const rider::V off = rider::rot(rider::conj({ nq[0], nq[1], nq[2], nq[3] }), { Dot(wd, mm), Dot(wd, mm + 4), Dot(wd, mm + 8) });
            float* t = local + 12 * rider::HEAD; t[0] += off.x; t[1] += off.y; t[2] += off.z;
            for (int i = 0; i < rider::BONES; i++) flags[i] |= 2;
            ((uint8_t*)pose)[0x38] = 0;
            ((void (*)(void*))A->SyncModel)(pose);
        }
    } else g_eyeOn = false;
}
// ---- an enemy on a motorcycle (part 2): the same pose. His skeleton (skel011, 159 bones) has Max's measures and names under other numbers (tools\carbodies\skel011.py)
static int FoeBone(int i) {                              // Max's bone -> the enemy's, -1 = he has none
    return i >= 1 && i <= 7 ? i : i >= 69 && i <= 96 ? i - 5 : i >= 100 && i <= 127 ? i - 8 : i >= 142 && i <= 148 ? i - 16 : i == 151 || i == 152 ? i - 18 : i >= 156 && i <= 163 ? i - 20 : -1;
}
static const int FOE_BONES = 159;
struct Sat { rider::State st; float weight; LARGE_INTEGER last; };                       // one body's way into the pose and out of it
struct Leap { float t, want; bool left, goes, air; };                // the one behind, on his way to a car (jump_pose.h): t = where in it, want = how long he still waits for his chance
struct FoeMove { rider::Mount m; volatile bool on; uint8_t* volatile who; volatile float w, wait, quit; float real, ground[2]; uint32_t state; volatile ULONGLONG seen; rider::State st; Sat clock;  volatile bool free, placed; float at[16], put[3], slip, wait0; bool forced; };      // he gets off or on (foe_mount.h)
struct Foe {
    uint8_t* volatile who; uint8_t* car; rider::In in; Sat sat; float vel[3], acc[2]; bool on, fresh; float gone; uint8_t* volatile second; Sat pillion; Leap leap; volatile ULONGLONG drawn;
    FoeMove mv[2]; bool holds, set, lifted, pulled; float pullT; float keep[3], back[2], stay, leans, held, low, up0, lean0;            // [0] the rider, [1] the one behind; the bike held meanwhile
    bool Busy() const { return mv[0].on || mv[1].on || holds; }
};      // second: the one behind him, at the same place for the game
static Foe g_foes[8];                                    // the game thread fills them (FoeInput), h_CharUpdateIK of that character uses his
static uint8_t* (*g_driver)(uint8_t* car);               // set by the host: who sits at the wheel; null = no pose for enemies
// in the seat's frame: not getting off, not jumping, not thrown, the bike (m) not on its side
static bool FoeSeated(const uint8_t* who, const float* m) {
    const float* q = (const float*)(who + 0x1D8); const float d[3] = { q[12] - m[12], q[13] - m[13], q[14] - m[14] }, x = Dot(d, m), y = Dot(d, m + 4) - 0.863f, z = Dot(d, m + 8) - 0.422f;
    return x * x + y * y + z * z < 0.01f && Dot(q + 8, m + 8) > 0.95f && Dot(q + 4, m + 4) > 0.95f && m[5] > 0.3f;
}
static void FoeInput(uint8_t* car, uint8_t* chassis, float dt) {
    uint8_t* who = g_driver ? g_driver(car) : nullptr; if (!who || who == g_max) return;
    Foe* f = nullptr;
    for (auto& x : g_foes) if (x.who == who) { f = &x; break; } else if (!x.who && !x.Busy() && !f) f = &x;
    if (!f) return;
    if (f->who != who || f->car != car) { f->who = nullptr; f->car = car; f->sat = {}; f->second = nullptr; f->pillion = {}; f->leap = {}; f->on = false; f->acc[0] = f->acc[1] = 0.f; f->vel[0] = 1e9f; }
    f->fresh = true;
    uint8_t* ws = *(uint8_t**)(chassis + 0x3E8); if (*(uint8_t**)(car + 0x1648) != chassis || !ws) { f->on = false; f->who = who; return; }
    float m[16]; memcpy(m, car + 0x208, 64);
    const bool seated = FoeSeated(who, m);
    if (seated) {
        const float* v = (const float*)(*(uint8_t**)(chassis + 8) + 0xE0);
        if (f->vel[0] > 1e8f) memcpy(f->vel, v, 12);
        const float a[3] = { (v[0] - f->vel[0]) / dt, (v[1] - f->vel[1]) / dt, (v[2] - f->vel[2]) / dt }, k = 1.f - expf(-15.f * dt);
        memcpy(f->vel, v, 12);
        f->acc[0] += (Clamp(-Dot(a, m + 8), -40.f, 40.f) - f->acc[0]) * k; f->acc[1] += (Clamp(Dot(a, m + 4), -60.f, 60.f) - f->acc[1]) * k;
        rider::In in; in.speed = -Dot(v, m + 8); in.steer = Clamp(*(float*)(ws + 0x15C), -0.8f, 0.8f); in.turn = Clamp(*(float*)(chassis + 0x408), -1.f, 1.f);
        in.gas = Clamp(*(float*)(chassis + 0x3F8), 0.f, 1.f); in.brake = Clamp(*(float*)(chassis + 0x3FC), 0.f, 1.f); in.roll = -asinf(Clamp(m[1], -1.f, 1.f));
        in.accel = f->acc[0]; in.rise = f->acc[1]; in.air = !ws[0x74] && !ws[2 * 0x1C0 + 0x74]; in.up[0] = m[1]; in.up[1] = m[5]; in.up[2] = m[9]; in.spin = v[5]; in.first = true;      // first: he does not turn round when he goes back
        for (int s = 0; s < 2; s++) {
            const float x = s ? -0.36f : 0.36f, y = -0.05f, z = 0.05f; float w[3];
            for (int i = 0; i < 3; i++) w[i] = m[12 + i] + x * m[i] + y * m[4 + i] + z * m[8 + i];
            const float g = GroundY(w[0], w[1] + 1.f, w[2]) - w[1]; in.ground[s] = fabsf(g) < 1.f ? y + g * m[5] - 0.863f : -0.863f;
        }
        f->in = in;
    }
    f->on = seated; f->who = who;
}
static float SatStep(Sat& f) {                             // seconds since his last pose
    LARGE_INTEGER now, freq; QueryPerformanceCounter(&now); QueryPerformanceFrequency(&freq);
    const float dt = f.last.QuadPart ? fminf((float)((double)(now.QuadPart - f.last.QuadPart) / freq.QuadPart), 0.1f) : 0.f; f.last = now; return dt;
}
static float* FoeRead(uint8_t* who, uint8_t**& pose, rider::Q* q, rider::V* p) {          // several characters at once, maybe on several threads: nothing static
    uint8_t* prod = *(uint8_t**)(*(uint8_t**)(who + 0x1C30) + 0x88); pose = prod ? *(uint8_t***)(prod + 0x38) : nullptr;
    if (!pose || *(int*)(pose[0] + 0x30) != FOE_BONES) return nullptr;
    ((void (*)(void*))A->SyncModel)(pose); ((void (*)(void*))A->SyncLocal)(pose);
    float* local = (float*)pose[1];
    for (int i = 0; i < rider::BONES; i++) { const int b = FoeBone(i); q[i].w = 1.f; if (b >= 0) { memcpy(&p[i], local + 12 * b, 12); memcpy(&q[i], local + 12 * b + 4, 16); } }
    return local;
}
static bool FoeWrite(uint8_t** pose, float* local, const rider::Q* q, const rider::V* p, const rider::Out& o, float w) {
    for (int i = 0; i < rider::BONES; i++) if (o.set[i] && !(dot(rider::V{ o.q[i].x, o.q[i].y, o.q[i].z }, rider::V{ o.q[i].x, o.q[i].y, o.q[i].z }) + o.q[i].w * o.q[i].w < 1.01f)) return false;       // not a number
    for (int i = 0; i < rider::BONES; i++) if (o.set[i]) { const int b = FoeBone(i); if (b < 0) continue; const rider::Q r = rider::slerp(q[i], o.q[i], w); memcpy(local + 12 * b + 4, &r, 16); }
    for (int i = 0; i < 2; i++) { const int s = rider::LEG[i].seat; const rider::V t = rider::mix(p[s], o.seat[i], w); memcpy(local + 12 * FoeBone(s), &t, 12); }
    const rider::V h = rider::mix(p[rider::HIPS], o.hips, w); memcpy(local + 12 * rider::HIPS, &h, 12);
    const rider::Q hq = rider::slerp(q[rider::HIPS], { 0, 0, 0, 1 }, w); memcpy(local + 12 * rider::HIPS + 4, &hq, 16);
    uint32_t* flags = (uint32_t*)pose[5]; for (int i = 0; i < FOE_BONES; i++) flags[i] |= 2;
    ((uint8_t*)pose)[0x38] = 0; ((void (*)(void*))A->SyncModel)(pose); return true;
}
static void FoeApply(uint8_t* who, Sat& f, const rider::In& now_, bool on) {
    const float dt = SatStep(f);
    if (f.weight <= 0.f) f.st = rider::State();
    f.weight = Clamp(f.weight + (on ? dt / 0.4f : -dt / 0.2f), 0.f, 1.f); if (f.weight <= 0.f) return;
    uint8_t** pose; rider::Q q[rider::BONES] = {}; rider::V p[rider::BONES] = {}; rider::Out o; float* local = FoeRead(who, pose, q, p); if (!local) return;
    rider::In in = now_; in.dt = fmaxf(dt, 0.001f);
    rider::Pose(in, f.st, q, p, o);
    if (!FoeWrite(pose, local, q, p, o, rider::smooth(f.weight))) f.st = rider::State();
}
// the one behind the rider. The game's states for him are a car's: he hangs out of the window to the right or left, beside and behind the seat, and leaps from there. Here he stays
// on the bike, whatever place the game gives him meanwhile, gets ready on that side and keeps ready for a while; when the game lets him leap, the push-off leads into its own movement
static const uint32_t SITS = 0x504F9E25, HANGS_RIGHT = 0x18CF19BA, HANGS_LEFT = 0x77F1B08F, LEAPS = 0x6A75F24A;
static const uint32_t LEAVES = 0x2ECC54F4, FLIES = 0x1A79D539;                    // or straight from the seat, no hanging out first (leap1, 2026-12-26): 0.3 s still in the seat, then in the air
static uint8_t* PlayersVehicle();
static bool g_nearLog;                                   // tests: which characters are on or beside a motorcycle, and where in its frame, once a second
static uint32_t StateOf(uint8_t* ch, int i) {
    uint8_t** rs = *(uint8_t***)(ch + 0x1B50); uint8_t** re = *(uint8_t***)(ch + 0x1B58); if (!rs || rs + 2 * i >= re || !rs[2 * i]) return 0;
    const uint32_t* id = ((const uint32_t* (*)(uint8_t*, unsigned))A->StateByIndex)(ch, (unsigned)i); return (uintptr_t)id >= 0x10000 ? *id : 0;
}
static bool PillionApply(uint8_t* who, Foe& f, uint32_t state, bool there) {          // false: he is none any more
    Sat& s = f.pillion; Leap& l = f.leap; const float dt = SatStep(s); const float* m = (const float*)(f.car + 0x208); const float* c = (const float*)(who + 0x1D8);
    const bool hangs = state == HANGS_RIGHT || state == HANGS_LEFT;
    if (s.weight <= 0.f) { s.st = rider::State(); l = {}; }
    if (state == LEAVES && !l.goes && !l.air && s.weight > 0.f) {                             // up at once, on the side Max's car is on
        l.goes = true; uint8_t* to = PlayersVehicle();
        if (l.t <= 0.f && to) { const float* o = (const float*)(to + 0x208); const float a[3] = { o[12] - m[12], o[13] - m[13], o[14] - m[14] }; l.left = Dot(a, m) < 0.f; }
        Say("motorcycle: enemy %p gets up from %p to the %s", who, f.car, l.left ? "left" : "right");
    } else if (state == SITS || hangs) l.goes = false;
    if ((state == LEAPS || state == FLIES) && !l.air && s.weight > 0.f) { l.air = true; Say("motorcycle: enemy %p leaps from %p to the %s, %.2f s ready", who, f.car, l.left ? "left" : "right", l.t); l.t = fmaxf(l.t, l.t > 0.5f * rider::JUMP_READY ? rider::JUMP_READY : 0.f); }
    if (l.air) { if (l.t > 0.f) l.t = fminf(l.t + dt, rider::JUMP_T); }
    else if (l.goes) l.t = fminf(l.t + 3.2f * dt, rider::JUMP_READY);
    else {
        l.want = hangs ? 2.5f : fmaxf(0.f, l.want - dt);
        // The game sends him from one window to the other every two seconds while Max is behind (Pablo's test, 2026-12-27: he turned to and fro for minutes). He gets ready on the side Max's car is
        // on, and stays on the side he is on while it is about in line
        bool left = state == HANGS_LEFT;
        if (hangs) { const uint8_t* to = PlayersVehicle(); float side = 0.f; if (to) { const float* o = (const float*)(to + 0x208); const float a[3] = { o[12] - m[12], o[13] - m[13], o[14] - m[14] }; side = Dot(a, m); } if (fabsf(side) > 1.5f) left = side < 0.f; else if (l.t > 0.f) left = l.left; }
        if (hangs && l.t <= 0.f) { l.left = left; Say("motorcycle: enemy %p gets ready on the %s of %p", who, left ? "left" : "right", f.car); }
        l.t = Clamp(l.t + (there && l.want > 0.f && (!hangs || left == l.left) ? 1.25f * dt : -dt), 0.f, rider::JUMP_READY);
    }
    s.weight = Clamp(s.weight + (l.air ? -dt / 0.35f : there ? dt / 0.4f : -dt / 0.2f), 0.f, 1.f); if (s.weight <= 0.f) return there && !l.air;
    uint8_t** pose; rider::Q q[rider::BONES] = {}; rider::V p[rider::BONES] = {}; rider::Out o; float* local = FoeRead(who, pose, q, p); if (!local) return true;
    rider::In in = f.in; in.dt = fmaxf(dt, 0.001f); in.pillion = true;
    rider::Pose(in, s.st, q, p, o); o.hips = o.hips + rider::V{ 0, 0.863f, 0.422f };          // the bike's frame
    if (l.t > 0.f) {
        rider::Out j; rider::JumpPose(l.t, l.left, q, p, j); const float x = rider::smooth(l.t / 0.2f);
        if (x < 1.f) { for (int i = 0; i < rider::BONES; i++) if (j.set[i] && o.set[i]) j.q[i] = rider::slerp(o.q[i], j.q[i], x); j.hips = rider::mix(o.hips, j.hips, x); for (int i = 0; i < 2; i++) j.seat[i] = rider::mix(o.seat[i], j.seat[i], x); }
        o = j;
    }
    auto in3 = [&](const float* a) { return rider::V{ Dot(a, m), Dot(a, m + 4), Dot(a, m + 8) }; }; const float d[3] = { c[12] - m[12], c[13] - m[13], c[14] - m[14] };
    rider::MountTo(o, rider::frame(in3(c), in3(c + 4), in3(c + 8)), in3(d));                  // into the frame of where the game has him
    if (!FoeWrite(pose, local, q, p, o, rider::smooth(s.weight))) s.st = rider::State();
    return true;
}
// where the game wants its first person camera: out = offset x the object under the seat; ours = offset x his eyes
// GetPlayerVehicleFirstPersonTransform (character, offset, out)
typedef bool (*FirstPerson_t)(uint8_t*, const float*, float*);
static FirstPerson_t o_FirstPerson;
static void EyeCamera(const float* a, float* out) {
    static bool said;
    alignas(16) float w[16], n[16];
    if (!((bool (*)(uint8_t*, float*))A->FirstPersonOffset)(g_car, w)) return;          // CVehicle::GetFirstPersonOffset: that object's world matrix; its axes are the bike's
    if (!said) { said = true; Say("first person: offset %.3f %.3f %.3f | %.3f %.3f %.3f, object rows %.2f %.2f %.2f / %.2f %.2f %.2f, bike %.2f %.2f %.2f / %.2f %.2f %.2f", a[12], a[13], a[14], a[0], a[5], a[10],
        w[0], w[1], w[2], w[8], w[9], w[10], ((float*)(g_car + 0x208))[0], ((float*)(g_car + 0x208))[1], ((float*)(g_car + 0x208))[2], ((float*)(g_car + 0x208))[8], ((float*)(g_car + 0x208))[9], ((float*)(g_car + 0x208))[10]); }
    memcpy(n, w, 64);
    auto turn = [&](int a, int b, float x) {                                    // axis a towards b by x
        const float cs = cosf(x), sn = sinf(x); float p[3], q[3];
        for (int i = 0; i < 3; i++) { p[i] = n[4 * a + i] * cs + n[4 * b + i] * sn; q[i] = n[4 * b + i] * cs - n[4 * a + i] * sn; }
        memcpy(n + 4 * a, p, 12); memcpy(n + 4 * b, q, 12);
    };
    turn(0, 1, EYE_LEVEL * Clamp(atan2f(-w[1], fmaxf(w[5], 0.2f)), -1.2f, 1.2f));             // towards the horizon
    turn(0, 2, g_eyeYaw);                                                       // to the right
    turn(1, 2, -EYE_DOWN);                                                      // up leans back when it looks up
    const float e[3] = { g_eyeCam[0] + 0.010f, g_eyeCam[1] - 1.593f, g_eyeCam[2] - 0.142f };          // from the object's place in the bike to the camera's
    for (int i = 0; i < 3; i++) n[12 + i] = w[12 + i] + e[0] * w[i] + e[1] * w[4 + i] + e[2] * w[8 + i];
    for (int r = 0; r < 4; r++) for (int k = 0; k < 4; k++) out[4 * r + k] = a[4 * r] * n[k] + a[4 * r + 1] * n[4 + k] + a[4 * r + 2] * n[8 + k] + a[4 * r + 3] * n[12 + k];
}
// the game blurs what is near the camera: here that is his hands and the instruments. CCameraControlManager::PushPostEffects hands the camera's result
// (this +0x270: flags +0x90, 2 = it has a depth of field of its own; max_dof_near +0x4C) over to the environment's settings, each value with a weight
// (+0x340: max_dof_near's is the third). This camera has none, so the environment's holds: one value is put in its place, the others keep weight 0
typedef void (*PushPost_t)(uint8_t*);
static PushPost_t o_PushPost;
static float g_nearBlur = 0.12f;
static void h_PushPost(uint8_t* thiz) {
    uint8_t* flags = nullptr; float value = 0.f, weight[9];
    __try {
        if (g_eyes && g_eyeOn && g_first && !(thiz[0x270 + 0x90] & 2)) {
            float* w = (float*)(thiz + 0x340); float* v = (float*)(thiz + 0x270 + 0x4C);
            memcpy(weight, w, sizeof weight); value = *v; memset(w, 0, sizeof weight);
            *v = g_nearBlur; w[2] = fminf(1.f, g_firstT / 0.5f); flags = thiz + 0x270 + 0x90; *flags |= 2;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { flags = nullptr; }
    o_PushPost(thiz);
    if (flags) { *flags &= ~2; *(float*)(thiz + 0x270 + 0x4C) = value; memcpy(thiz + 0x340, weight, sizeof weight); }
}
static bool h_FirstPerson(uint8_t* ch, const float* a, float* out) {
    if (!o_FirstPerson(ch, a, out)) return false;
    __try { if (g_eyes && g_eyeOn && g_ridePose && g_car && ch == g_max && !CarGone()) EyeCamera(a, out); } __except (EXCEPTION_EXECUTE_HANDLER) { if (Fault("first person")) g_eyes = false; }
    return true;
}
// the biggest bag (inventory level 5) is hidden by the game in every vehicle: a task of Max's 99 seated states sends 181777EB (hide) on
// the way into the state and E64CA707 (show) on the way out, as the bag would stand in the seat's back. The bike has none: shown again at once.
// CAnimatedModel::HandleEvent
typedef void (*AnimEvent_t)(uint8_t*, const void*, const void*);
static AnimEvent_t o_AnimEvent;
static void BagKeep(const char* where) {
    static int hid, said; static bool was;
    const bool on = g_ridePose && g_max && g_car && (g_rideOn || g_mounting || g_mountOff);
    if (was && !on) Say("bag: off the bike, the game had hidden it %d times", hid);
    if (on != was) { was = on; hid = said = 0; }
    if (!on) return;
    uint8_t* am = g_max + 0x1B20;                        // parts +B60, shown +BE0, their show and hide events +BF8 and +BF0
    for (int i = 0; i < 16; i++) if (*(void**)(am + 0xB60 + 8 * i) && !am[0xBE0 + i] && *(void**)(am + 0xBF0 + 16 * i)) {
        ((void (*)(uint8_t*, uint64_t, bool))A->ModelVisible)(am, (uint64_t)i, true);                    // CAnimatedModel::SetModelVisible
        hid++;
        if (said++ < 3) Say("bag: part %d hidden by the game (state %08X, %s), shown again", i, StateId(0), where);
    }
}
static void h_AnimEvent(uint8_t* am, const void* ev, const void* data) {
    o_AnimEvent(am, ev, data);
    if (g_max && am == g_max + 0x1B20) __try { BagKeep("event"); } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

typedef bool (*AddEntry_t)(uint8_t*, uint8_t*); static AddEntry_t o_AddEntry;      // CInteractionUserProxy::ValidationAddEntry
#if !MOTO_LAB
struct Seen { uint8_t* volatile car; uint8_t* chassis; int is; float age; bool known, parked; Mat4 at; bool enemys, foe; uint8_t* place; };        // place: the interaction that puts somebody behind the rider (foe_mount.h); is: 0 not looked at yet, 1 a motorcycle; at: where it is parked; foe: enemies get off or on it (foe_mount.h)
static Seen g_seen[96];
static Seen* Of(uint8_t* car); static bool (*g_enemys)(uint8_t* car);      // g_enemys: set by the host: does an enemy drive it now
static void PlaceAt(uint8_t* who, const uint8_t* car, float x, float z, float yaw, float k);
#include "foe_mount.h"
#endif
static void (*g_before)(float), (*g_after)();              // the test plugin's recorder
static void FoePoses(uint8_t* ch) {
#if !MOTO_LAB
    FoeBoards(ch);
    for (auto& f : g_foes) { if (f.who == ch) f.drawn = GetTickCount64(); for (int k = 0; k < 2; k++) if (f.mv[k].on && FoeMovePose(ch, f, k)) return; }
#endif
    for (auto& f : g_foes) if (f.who == ch) { FoeApply(ch, f.sat, f.in, f.on); return; }
    for (auto& f : g_foes) {
        if (!f.who || !f.car) continue;
        const float* m = (const float*)(f.car + 0x208); const float* c = (const float*)(ch + 0x1D8); const float d[3] = { c[12] - m[12], c[13] - m[13], c[14] - m[14] };
        if (f.second != ch && Dot(d, d) > 9.f) continue;
        const bool sits = f.on && FoeSeated(ch, m);                                                       // the game puts the second one where the first one sits
        if (sits && f.second != ch && (!f.second || f.pillion.weight <= 0.f)) { f.pillion = {}; f.leap = {}; f.second = ch; Say("motorcycle: enemy %p behind the rider of %p", ch, f.car); }
        if (f.second != ch) continue;
        const uint32_t state = StateOf(ch, 0);
        if (g_nearLog) { static uint8_t* w[8]; static uint32_t was[8]; const int k = (int)(&f - g_foes); if (w[k] != ch || was[k] != state) { w[k] = ch; was[k] = state; Say("pillion: %p in %08X at %.2f %.2f %.2f, facing %.2f, t %.2f", ch, state, Dot(d, m), Dot(d, m + 4), Dot(d, m + 8), Dot(c + 8, m + 8), f.leap.t); } }
        if (!PillionApply(ch, f, state, f.on && Dot(d, d) < 9.f && (sits || state == SITS || state == HANGS_RIGHT || state == HANGS_LEFT || state == LEAVES))) { f.second = nullptr; Say("motorcycle: enemy %p no longer behind the rider of %p", ch, f.car); }
        return;
    }
}
#if MOTO_LAB
static void NearLog(uint8_t*) {}
#else
static void NearLog(uint8_t* ch);
#endif
static void h_CharUpdateIK(uint8_t* ch, float dt) {
    o_CharUpdateIK(ch, dt);
    if (ch != g_max) {
        if (g_nearLog) NearLog(ch);
        __try { FoePoses(ch); } __except (EXCEPTION_EXECUTE_HANDLER) { if (Fault("enemy rider's pose")) g_driver = nullptr; }
        return;
    }
    __try { BagKeep("frame"); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    if (g_before) g_before(dt);
    if (g_ridePose) __try { RiderApply(); } __except (EXCEPTION_EXECUTE_HANDLER) { if (Fault("rider pose")) g_ridePose = false; }
    __try { GunKeep(); } __except (EXCEPTION_EXECUTE_HANDLER) { g_gunItem = nullptr; g_gunKept = false; }
    if (g_after) g_after();
}

static void ThrowMax(float up, uint32_t state) {
    __try {
        float* lin = (float*)(*(uint8_t**)(g_trackedChassis + 8) + 0xE0);
        float v[3] = { lin[0], lin[1], lin[2] };
        Say("throw: car at %.1f %.1f %.1f m/s, Max in state %08X", v[0], v[1], v[2], StateId(0));
        ((void (*)(void*))A->ForceNeutral)(g_max);
        Say("throw: out of the seat, state %08X", StateId(0));
        if (state) Say("throw: state %08X set: %d", state, ((bool (*)(void*, const uint32_t*))A->SetState)(RuleSystem(0), &state));
        for (int i = 0; i < 3; i++) g_throwV[i] = v[i];
        g_throwV[1] += up;
        g_throwT = 1.f; g_afterT = 14.f;
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("throw: fault"); }
}

// the fall. state 8EAD845C, the tumble of the game's own exit from a moving car (E3D4BC9B -> 592B845C -> 8EAD845C):
// ragdoll, rolling, getting up, and it sets limpy_hurtness 4 (Max limps for a while). Not 592B845C, which goes on to the tumble only
// with a script value the exit sets (> 14), else to a landing on his feet
// Limits checked on Pablo's rides 3-5: hits over 10 m/s and turning over = 1 every 1-2 minutes, no curve (roll 36 deg at most) fires
static float g_fallHit = MOTO_LAB ? 0.f : 10.f, g_fallUp = 3.f;       // m/s
// the fall costs health: 5 % (10 m/s) to 50 % (40 m/s and more) of the maximum, never the last 5 %. CDamageable::SetHealth: a drop is
// damage his health blocks take
static void FallDamage(float speed) {                    // below 10 m/s: 0.5 % a m/s
    __try {
        float mx = *(float*)(g_max + 0x180), hp = *(float*)(g_max + 0x184);
        float part = speed < 10.f ? 0.005f * fmaxf(speed, 1.f) : fminf(0.5f, 0.05f + 0.45f * (speed - 10.f) / 30.f), to = fmaxf(0.05f * mx, hp - part * mx);
        if (!(mx > 1.f) || !(hp > 0.f) || to >= hp) { Say("fall: no damage (health %.0f of %.0f)", hp, mx); return; }
        uint32_t why = 0;
        ((void (*)(void*, float, const uint32_t*))A->SetHealth)(g_max, to, &why);
        Say("fall: %.0f %% damage at %.0f m/s, health %.0f -> %.0f of %.0f", part * 100.f, speed, hp, to, mx);
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("fall: damage fault"); }
}

static void FallCheck(float dt) {
    static float hist[3], over, side, cool;              // hist = the car's velocity, following with a 0.2 s lag
    static uint8_t* of;
    if (g_fallHit <= 0.f || !g_max || !g_car || !g_trackedChassis || Lifting()) { of = nullptr; return; }
    __try {
        uint8_t* ch = *(uint8_t**)(g_car + 0x1648);
        if (ch != g_trackedChassis) { of = nullptr; return; }
        float* v = (float*)(*(uint8_t**)(ch + 8) + 0xE0);
        float m[16]; memcpy(m, g_car + 0x208, 64);
        float d[3] = { g_playerPos[0] - m[12], g_playerPos[1] - m[13], g_playerPos[2] - m[14] };
        float x = d[0] * m[0] + d[1] * m[1] + d[2] * m[2], y = d[0] * m[4] + d[1] * m[5] + d[2] * m[6], z = d[0] * m[8] + d[1] * m[9] + d[2] * m[10];
        bool seated = StateId(1) == 0x57984508 && fabsf(x) < 0.3f && fabsf(y - 0.86f) < 0.3f && fabsf(z - 0.42f) < 0.3f;   // the driving layer: the full-body state changes in the air (0FD8571B, 753A4B6C)
        if (!seated) { of = nullptr; return; }
        if (of != g_car) { of = g_car; memcpy(hist, v, 12); over = side = 0.f; cool = 1.f; }
        if (cool > 0.f) { cool -= dt; memcpy(hist, v, 12); return; }
        float hx = hist[0] - v[0], hz = hist[2] - v[2], was = sqrtf(hist[0] * hist[0] + hist[2] * hist[2]), now = sqrtf(v[0] * v[0] + v[2] * v[2]);
        float hit = sqrtf(hx * hx + hz * hz);
        float roll = asinf(fmaxf(-1.f, fminf(1.f, m[1]))) * 57.29578f;
        bool tilted = m[5] < 0.25f || fabsf(roll) > 50.f;
        bool low = tilted && m[13] - GroundY(m[12], m[13] + 1.f, m[14]) < 1.3f;       // a somersault in the air can still be landed: only at the ground
        over = low && m[5] < 0.25f && (now > 4.f || !g_rider) ? over + dt : 0.f;
        side = low && fabsf(roll) > 50.f && now > 4.f ? side + dt : 0.f;
        const char* why = hit > g_fallHit && was > now ? "hit" : over > 0.2f ? "turned over" : side > 0.3f ? "slide" : nullptr;
        if (why) {
            Say("fall: %s (speed %.1f -> %.1f m/s, change %.1f, roll %.0f, up %.2f)", why, was, now, hit, roll, m[5]);
            float back[3] = { hist[0], fmaxf(v[1], 0.f), hist[2] };
            ThrowMax(g_fallUp, FALL_STATE);
            if (!strcmp(why, "hit")) { g_throwV[0] = 0.7f * back[0]; g_throwV[2] = 0.7f * back[2]; }     // he flies on as the bike was going
            g_throwV[1] = fmaxf(-2.f, fminf(6.f, g_throwV[1]));
            FallDamage(!strcmp(why, "hit") ? hit : now);
            of = nullptr;
            return;
        }
        float k = fminf(1.f, dt / 0.1f);
        for (int i = 0; i < 3; i++) hist[i] += k * (v[i] - hist[i]);
    } __except (EXCEPTION_EXECUTE_HANDLER) { if (Fault("fall")) g_fallHit = 0.f; }
}

// the stand. Getting off (state 2F27287F) an upright, slow motorcycle leaves it leaning on its stand; after a fall it lies where it
// fell. Lying: the game lets Max sit on it as it lies and rights it under him, so its entries are refused (h_AddEntry) and R, held next to
// it, lifts it first; then the game's own way in is open again.
// CInteractionUserProxy::ValidationAddEntry(entry): entry +0x68 graph, graph +0x60 context
static volatile bool g_noEntry;
static uint8_t* g_proxyOf;                               // whose it was when it was seen
static uint8_t* g_maxProxy;                              // Max's CInteractionUserProxy (+8 = the character; valid entries +0x240 .. +0x248)
// is this entry one of the tracked car's? CVehicle +0x438 = its interaction contexts, a std::map (node: left, parent, right, key +0x18, context +0x20, nil +0x29)
static bool InTree(uint8_t* n, uint8_t* ctx, int depth) {
    return n && depth < 12 && !n[0x29] && (*(uint8_t**)(n + 0x20) == ctx || InTree(*(uint8_t**)n, ctx, depth + 1) || InTree(*(uint8_t**)(n + 0x10), ctx, depth + 1));
}
static bool OurEntry(uint8_t* entry) {
    uint8_t* graph = entry ? *(uint8_t**)(entry + 0x68) : nullptr;
    uint8_t* ctx = graph ? *(uint8_t**)(graph + 0x60) : nullptr;
    uint8_t* head = *(uint8_t**)(g_car + 0x438);
    return ctx && head && InTree(*(uint8_t**)(head + 8), ctx, 0);
}
static bool h_AddEntry(uint8_t* proxy, uint8_t* entry) {
    __try {
        if (*(uint8_t**)(proxy + 8) == g_max) {
            g_maxProxy = proxy; g_proxyOf = g_max;
            if (g_noEntry && g_car && OurEntry(entry)) {
                static DWORD said;
                if (GetTickCount() - said > 5000) { said = GetTickCount(); Say("stand: getting on refused, it lies"); }
                return false;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return o_AddEntry(proxy, entry);
}
// has he a way in at hand, and is one of them the bike's? (another car next to it)
static bool AnotherCars() {
    if (!g_maxProxy || g_proxyOf != g_max) return false;
    uint8_t** b = *(uint8_t***)(g_maxProxy + 0x240); uint8_t** e = *(uint8_t***)(g_maxProxy + 0x248); int all = 0, ours = 0;
    for (; b && b < e && all < 64; b++) { all++; if (OurEntry(*b)) ours++; }
    if (all && !ours) Say("mount: %d ways in at hand, none of them the bike's", all);
    return all && !ours;
}
static void DropEntries() {                              // those found while it still stood
    if (!g_maxProxy || g_proxyOf != g_max) return;
    for (int n = 0; n < 8; n++) {
        uint8_t** b = *(uint8_t***)(g_maxProxy + 0x240); uint8_t** e = *(uint8_t***)(g_maxProxy + 0x248);
        uint8_t* ours = nullptr;
        for (; b && b < e; b++) if (OurEntry(*b)) { ours = *b; break; }
        if (!ours) return;
        ((void (*)(uint8_t*, void*))A->SetEngagedUser)(ours, nullptr);                          // CInteractionGraphEntry::SetEngagedUser: takes it off the list
        Say("stand: entry dropped, it lies");
    }
}

// Pablo's test of 2026-12-27: after a fast travel no prompt came any more (fuel, his car, a fuel can) until he started again, and no log says why. So the log notes what the game keeps about
// Max's prompts whenever it changes: +0x10 the graph he is in (a seat, a way in), +0x240 .. +0x248 the prompts at hand, +0x280 his state in it, +0x284 the game is choosing one
static void Prompts() {
    static uint32_t had = ~0u; static ULONGLONG at, since; static int lines; const ULONGLONG now = GetTickCount64();
    if (!g_maxProxy || g_proxyOf != g_max || now - at < 500 || lines >= 600) return;
    at = now; if (*(uint8_t**)(g_maxProxy + 8) != g_max) return;
    const int n = (int)((*(uint8_t**)(g_maxProxy + 0x248) - *(uint8_t**)(g_maxProxy + 0x240)) / 8); const bool in = *(void**)(g_maxProxy + 0x10) != nullptr, sits = PlayersVehicle() != nullptr;
    const uint32_t is = (uint32_t)((in ? 1 : 0) | (sits ? 2 : 0) | (n > 0 ? 4 : 0) | (g_maxProxy[0x284] ? 8 : 0)) | (*(uint32_t*)(g_maxProxy + 0x280) & 0xFF) << 8;
    if (is == had) { if (since && in && !sits && now - since > 20000) { since = 0; lines++; Say("prompts: Max on foot and still in a graph after 20 s: no prompt can come (body %08X)", StateOf(g_max, 0)); } return; }
    had = is; since = now; lines++;
    Say("prompts: %s, %s, %d at hand, state %u%s, body %08X", sits ? "in a car" : "on foot", in ? "in a graph" : "free", n, *(uint32_t*)(g_maxProxy + 0x280), g_maxProxy[0x284] ? ", choosing" : "", StateOf(g_max, 0));
}
static void Stand(float dt) {
    static float keep[3], slow, tip, back[2], stay, low, up0, lean0;
    static bool lifted;                                  // it comes up with his movement (mount_pose.h, LIFT_*)
    static bool set;                                     // parked: it stands at keep, back, stay
    static float leans;
    static uint8_t* of;
    static uint32_t was;
    static bool rode;
    g_noEntry = false;
    if (!g_stand || !g_car || !g_trackedChassis || !g_max || CarGone()) { lifted = false; if (!g_car) of = nullptr; return; }
    __try {
        uint8_t* ch = *(uint8_t**)(g_car + 0x1648);
        if (ch != g_trackedChassis) return;
#if !MOTO_LAB
        if (Seen* s = Of(g_car)) if (s->foe) { of = nullptr; return; }                    // enemies get off or on it: foe_mount.h holds it
#endif
        if (of != g_car) { of = g_car; g_parked = g_stands; rode = set = false; slow = tip = 0.f; }      // a new one stands, one left lying lies (Pick)
        uint32_t s0 = StateId(0);
        bool riding = StateId(1) == 0x57984508;
        float m[16]; memcpy(m, g_car + 0x208, 64);
        float d[3] = { g_playerPos[0] - m[12], g_playerPos[1] - m[13], g_playerPos[2] - m[14] };
        float* w = (float*)(*(uint8_t**)(ch + 8) + 0xF0);
        float* v = w - 4;
        float sp = sqrtf(Dot(v, v)), nl = sqrtf(m[8] * m[8] + m[10] * m[10]);
        float nose[2] = { -m[8] / fmaxf(nl, 1e-3f), -m[10] / fmaxf(nl, 1e-3f) }, roll = atan2f(m[1], m[5]);
        if (riding && Dot(d, d) < 2.25f && !(g_mounting && g_parked)) { g_parked = set = false; lifted = false; rode = g_known = true; slow = 0.f; was = s0; return; }
        if (s0 == 0x2F27287F && was != s0 && rode && m[5] > 0.75f && sp < 3.f && Dot(d, d) < 25.f) { g_parked = true; set = false; Say("stand: down (roll %.0f)", roll * DEG); }
        was = s0;
        float g0 = GroundY(m[12], m[13] + 1.f, m[14]);
        float slope = Clamp(atanf((GroundY(m[12] + nose[0] * 0.7f, m[13] + 1.5f, m[14] + nose[1] * 0.7f) - GroundY(m[12] - nose[0] * 0.7f, m[13] + 1.5f, m[14] - nose[1] * 0.7f)) / 1.4f), -0.6f, 0.6f);
        if (Lifting() && !lifted) {              // he takes it by the bar: from here on it goes with his movement
            lifted = g_parked = set = true; memcpy(keep, m + 12, 12); back[0] = -nose[0]; back[1] = -nose[1]; stay = slope; leans = roll;
            low = g0 + 0.02f; up0 = m[13] - low - rider::MountRise(roll); lean0 = fmaxf(fabsf(roll), 0.1f);
            Say("stand: lifting it (roll %.0f)", roll * DEG);
        }
        if (lifted && !g_mounting) {
            lifted = false; keep[1] = low + rider::MountRise(leans);
            if (fabsf(leans) > 0.3f) { g_parked = set = false; Say("stand: he lets go of it (roll %.0f)", leans * DEG); return; }
        }
        if (g_mounting && !g_parked && m[5] > 0.75f && sp < 3.f) { g_parked = true; set = false; Say("stand: held while he gets on"); }      // straight from under its rider: it never stood on its stand
        if (g_parked) {
            if (!lifted && (sp > 2.5f || (m[5] < 0.6f && sp > 0.5f))) { g_parked = set = false; Say("stand: knocked over (%.1f m/s, up %.2f)", sp, m[5]); return; }
            // on its stand; upright while he pulls it up to get on and when he sits on it
            float sx = Dot(d, m), sy = Dot(d, m + 4) - 0.863f, sz = Dot(d, m + 8) - 0.422f;
            float want = g_mounting ? g_mountLean : sx * sx + sy * sy + sz * sz < 0.02f ? 0.02f : LEAN_STAND;
            if (!set) {
                if (sp < 0.5f && m[13] - g0 < 0.3f && m[5] > 0.75f) { set = g_known = true; memcpy(keep, m + 12, 12); back[0] = -nose[0]; back[1] = -nose[1]; stay = slope; leans = roll; }
                else TurnTo(w, m, nose[0], nose[1], slope, want, 8.f, 3.f, 150.f * dt);
                return;
            }
            // on its stand it does not give way to Max (its body falls asleep leaning, and velocities do not wake it): put back when it is off
            leans += Clamp(want - leans, lifted ? -12.f * dt : g_mounting ? -3.5f * dt : -0.8f * dt, lifted ? 12.f * dt : g_mounting ? 3.5f * dt : 0.8f * dt);
            if (lifted) keep[1] = low + rider::MountRise(leans) + up0 * fminf(1.f, fabsf(leans) / lean0);
            float off = sqrtf((m[12] - keep[0]) * (m[12] - keep[0]) + (m[14] - keep[2]) * (m[14] - keep[2]));
            if (!lifted && sp < 0.5f && m[5] > 0.75f && (off > 0.4f || fabsf(m[13] - keep[1]) > 0.4f)) { set = false; return; }        // the game has put it somewhere else (a garage): it stands there
            if (!lifted && (off > 0.4f || fabsf(m[13] - keep[1]) > 0.4f)) { g_parked = set = false; Say("stand: pushed away (%.2f m)", off); return; }
            if (lifted || off > 0.01f || fabsf(roll - leans) > 0.01f || nose[0] * back[0] + nose[1] * back[1] > -0.9998f) {
                float rt[3] = { back[1], 0, -back[0] }, cs = cosf(stay), sn = sinf(stay), b3[3] = { back[0] * cs, -sn, back[1] * cs }, u[3]; Cross(b3, rt, u);
                Mat4 cm = {}; cm.m[15] = 1.f;
                for (int i = 0; i < 3; i++) { cm.m[i] = rt[i] * cosf(leans) + u[i] * sinf(leans); cm.m[4 + i] = u[i] * cosf(leans) - rt[i] * sinf(leans); cm.m[8 + i] = b3[i]; }
                memcpy(cm.m + 12, keep, 12);
                static const float still[3] = {};
                SetCar(cm, still, still);
            }
            return;
        }
        bool near0 = m[13] - g0 < 1.2f;
        // nobody on it and not on its stand: it does not balance by itself
        slow = m[5] > 0.75f && sp < 3.f && near0 ? slow + dt : 0.f;
        if (slow > 0.25f && tip <= 0.f) { tip = 0.5f; Say("stand: nobody holds it, it falls (roll %.0f)", roll * DEG); }
        if (tip > 0.f) { tip -= dt; float rate = Dot(w, m + 8), go = (roll < 0 ? -1.f : 1.f) * 1.8f; if (rate * go < go * go) for (int i = 0; i < 3; i++) w[i] += m[8 + i] * Clamp(go - rate, -12.f * dt, 12.f * dt); }
        bool lying = m[5] < 0.6f && sp < 1.5f && near0;
        g_noEntry = m[5] < 0.6f && !lying && Dot(d, d) < 400.f;  // tumbling: nobody gets on. Lying still: R lifts it and gets on
        if (g_noEntry) DropEntries();
    } __except (EXCEPTION_EXECUTE_HANDLER) { if (Fault("stand")) g_stand = false; }
}

// wheel dust. HandleWheelEffectParameters fills what the kick-up / skid / spin spray effects get: roll +0x58, skid +0x5C, spin +0x60
// (this +0x158 = the part: car +0x1A0, wheel index +0x22A). The motorcycle has the effects of four car wheels
typedef void (*WheelFx_t)(uint8_t*, uint8_t*, float, uint8_t*, uint8_t*, bool, bool);
static WheelFx_t o_WheelFx;
static void h_WheelFx(uint8_t* fx, uint8_t* par, float dt, uint8_t* a, uint8_t* b, bool player, bool rev) {
    o_WheelFx(fx, par, dt, a, b, player, rev);
    if (g_dust < 0.f || !g_car) return;
    __try {
        uint8_t* part = *(uint8_t**)(fx + 0x158);
        if (*(uint8_t**)(part + 0x1A0) != g_car) return;
        float* p = (float*)(par + 0x58);
        int i = part[0x22A];
        static DWORD said[4];
        if (i < 4 && GetTickCount() - said[i] > 1000 && (p[0] != 0.f || p[1] > 0.f || p[2] > 0.f)) { said[i] = GetTickCount(); if (g_track > 0.f) Say("dust: wheel %d roll %.2f skid %.2f spin %.2f load %.2f", i, p[0], p[1], p[2], p[3]); }
        float top = i & 1 ? 0.f : i == 0 ? g_dustFront : g_dust;
        if (g_trackedChassis && *(int8_t*)(g_trackedChassis + 0xE0) < 0) top = 0.f;    // pushed back with the feet
        // levels off: 80 (30 m/s) hides the bike on sand, 4 to 8 does not
        p[0] *= top / (fabsf(p[0]) + 25.f); p[1] *= 0.5f * top / 9.f; p[2] *= top / (fabsf(p[2]) + 25.f);
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_dust = -1.f; }
}

// someone (Max: PlaceMax) at x (right), z (back) of the bike, turned yaw to the right of its heading; k 0 = at the seat's height, 1 = on the ground
static void PlaceAt(uint8_t* who, const uint8_t* car, float x, float z, float yaw, float k) {
    float m[16]; memcpy(m, car + 0x208, 64);
    float l = sqrtf(m[8] * m[8] + m[10] * m[10]); if (l < 0.3f) return;
    const float bx = m[8] / l, bz = m[10] / l;                                   // back, along the ground; right = (bz, -bx)
    Mat4 p = {}; p.m[5] = p.m[15] = 1.f;
    p.m[12] = m[12] + bz * x + bx * z; p.m[14] = m[14] - bx * x + bz * z;
    float g = GroundY(p.m[12], m[13] + 1.f, p.m[14]); if (fabsf(g - m[13]) > 1.f) g = m[13];
    p.m[13] = (m[13] + 0.863f) * (1.f - k) + g * k;
    const float cs = cosf(yaw), sn = sinf(yaw);
    p.m[0] = bz * cs + bx * sn; p.m[2] = -bx * cs + bz * sn;                     // right' = right cos + back sin
    p.m[8] = bx * cs - bz * sn; p.m[10] = bz * cs + bx * sn;                     // back' = back cos - right sin
    ((void (*)(uint8_t*, const float*))A->CharSetTransform)(who + 8, p.m);               // CCharacter::SetTransform
}
static void PlaceMax(float x, float z, float yaw, float k) { PlaceAt(g_max, g_car, x, z, yaw, k); }

// getting off: the game takes him to the right, the body gets off on the left, on the stand's side; he is put where the body is
static void MountRoot() {
    if (!g_mountOff || !g_max || !g_car) return;
    __try {
        float k; rider::V r = rider::MountRoot(g_mountNow, g_mountReal, k);
        PlaceMax(r.x, r.y, r.z, k);
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("mount: fault"); g_mountOff = false; }
}

// ---- the frame
static void Throwing(float dt) { if (g_throwT > 0.f && (g_throwT -= dt) <= 0.f) Say("throw: no ragdoll was made"); }
static void FirstPersonTime(float dt) { const bool f = FirstPersonOn(); g_firstT = f == g_first ? g_firstT + dt : 0.f; g_first = f; }

static int g_hooksOk, g_hooksWanted;
template <class F> static void Hook(const char* what, uintptr_t at, F hook, F* orig) {
    MH_STATUS s = MH_CreateHook((LPVOID)at, (LPVOID)hook, (LPVOID*)orig);
    if (s == MH_OK) s = MH_EnableHook((LPVOID)at);
    ++g_hooksWanted; if (s == MH_OK) ++g_hooksOk; else Say("motorcycle: hook %s: %s", what, MH_StatusToString(s));
}
// true when the running executable is one of the two known ones and its functions start as they should (or with another mod's jump)
static bool FindGame() {
    const uint8_t* base = (const uint8_t*)GetModuleHandleA(nullptr);
    const uint32_t stamp = ((const IMAGE_NT_HEADERS*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew))->FileHeader.TimeDateStamp;
    for (int b = 0; b < 2; b++) if (BUILDS[b].stamp == stamp && (uintptr_t)base == 0x140000000) {
        const uintptr_t* at = &BUILDS[b].UpdateController;
        for (int i = 0; i < (int)(sizeof FIRST_BYTES[0] / 8); i++) {
            uint64_t is = 0; __try { is = *(const uint64_t*)at[i]; } __except (EXCEPTION_EXECUTE_HANDLER) {}
            const int skip = (is & 0xFF) == 0xE9 ? 40 : 0;
            if (is >> skip != FIRST_BYTES[b][i] >> skip) { Say("motorcycle: the game's code differs at %llX (%016llX), off", (unsigned long long)at[i], (unsigned long long)is); return false; }
        }
        A = &BUILDS[b]; return true;
    }
    Say("motorcycle: unknown game version (%08X), off", stamp); return false;
}
static void InstallHooks() {
    Hook("UpdateCombinedCenterOfMass", A->UpdateCom, h_UpdateCom, &o_UpdateCom);
    Hook("SetHandbrakeInput", A->SetHandbrake, h_SetHandbrake, &o_SetHandbrake);
    Hook("SetReverseInput", A->SetReverse, h_SetReverse, &o_SetReverse);
    Hook("DoSyncRagdollState", A->DoSyncRagdoll, h_DoSync, &o_DoSync);
    Hook("UpdateIK", A->UpdateIK, h_CharUpdateIK, &o_CharUpdateIK);
#if !MOTO_LAB
    if (const uintptr_t at = DO_INTERACTION[A - BUILDS]; *(const uint64_t*)at == 0x6C894808245C8948ULL) Hook("DoInteraction", at, h_DoInteraction, &o_DoInteraction);
    if (const uintptr_t at = SEND_EVENTS[A - BUILDS]; *(const uint64_t*)at == 0x6C894810245C8948ULL) Hook("SendEvents", at, h_SendEvents, &o_SendEvents);
#endif
    Hook("CAnimatedModel::HandleEvent", A->AnimEvent, h_AnimEvent, &o_AnimEvent);
    Hook("GetPlayerVehicleFirstPersonTransform", A->FirstPerson, h_FirstPerson, &o_FirstPerson);
    Hook("PushPostEffects", A->PushPost, h_PushPost, &o_PushPost);
    Hook("ValidationAddEntry", A->AddEntry, h_AddEntry, &o_AddEntry);
    Hook("HandleWheelEffectParameters", A->WheelFx, h_WheelFx, &o_WheelFx);
}

#if !MOTO_LAB
// ---- which vehicle is the motorcycle: the host tells of every vehicle's chassis made and destroyed; one with the bike's fork joint is a motorcycle
static volatile LONG g_seenLock;
static void Lock() { while (InterlockedExchange(&g_seenLock, 1)) YieldProcessor(); }
static void Unlock() { InterlockedExchange(&g_seenLock, 0); }
static void Made(void* vehicle, void* chassis) {
    if (!A || !vehicle || !chassis) return;
    Lock(); Seen* to = nullptr;
    for (auto& s : g_seen) if (s.car == vehicle) { to = &s; break; } else if (!s.car && !to) to = &s;
    if (to) *to = { (uint8_t*)vehicle, (uint8_t*)chassis, 0, 0.f };
    Unlock();
}
static void Gone(void* chassis) {
    if (!A) return;
    Lock(); for (auto& s : g_seen) if (s.car && s.chassis == chassis) s = {}; Unlock();
    if (chassis && chassis == g_trackedChassis) { g_trackedChassis = nullptr; g_car = nullptr; Say("motorcycle: gone"); }
}
static bool CarGone() { return !g_car; }
static uint8_t* PlayersVehicle() { __try { return ((uint8_t* (*)())A->PlayerVehicle)(); } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; } }
static uint32_t g_hFork;
static int IsBike(uint8_t* car) {                        // -1 cannot say yet
    __try {
        void* ctrl = ((void* (*)(void*))A->AnimControl)(car + 0x6B0);
        return ctrl ? ((int (*)(void*, const uint32_t*))A->FindBone)(ctrl, &g_hFork) > 0 : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
static Seen* Of(uint8_t* car) { if (car) for (auto& s : g_seen) if (s.car == car) return &s; return nullptr; }
template <class F> static void Each(F f) { for (auto& s : g_seen) if (s.is == 1) if (uint8_t* car = s.car) f(car); }      // game thread
// the ones not at hand stay on their stands
static void Hold() {
    static const float still[3] = {};
    for (auto& s : g_seen) if (s.parked && s.is == 1 && s.car && s.car != g_car) __try {
        const float* m = (const float*)(s.car + 0x208); const float d[3] = { m[12] - s.at.m[12], m[13] - s.at.m[13], m[14] - s.at.m[14] }, off = Dot(d, d);
        if (off > 0.16f) { s.parked = false; Say("stand: %p let go (%.2f m off)", s.car, sqrtf(off)); }      // pushed away, or the game took it somewhere
        else if (off > 1e-4f || Dot(m + 4, s.at.m + 4) < 0.9999f) SetCar(s.at, still, still, s.car);
    } __except (EXCEPTION_EXECUTE_HANDLER) { s.parked = false; }
}
// the one he rides, else a new one until it stands, else the nearest: at any distance, it is kept on its stand
static void Pick(float dt) {
    static float wait; static uint8_t* wasIn; uint8_t* in = PlayersVehicle();
    if ((wait += dt) < 0.25f && (!in || in == wasIn || in == g_car)) return;
    wait = 0.f; wasIn = in; uint8_t* best = nullptr; uint8_t* chassis = nullptr; float bd = 1e30f;
    if (Seen* s = g_known ? Of(g_car) : nullptr) s->known = true;
    for (auto& s : g_seen) {
        uint8_t* car = s.car; if (!car) continue;
        if (!s.is) {
            const int is = IsBike(car); s.age += 0.25f;
            if (is < 0 && s.age < 20.f) continue;
            Lock(); if (s.car == car) { if (is == 1) { s.is = 1; s.age = 0.f; } else s = {}; } Unlock();
            if (is != 1) continue;
            Say("motorcycle: here (%p)", car);
        }
        if (car != in && g_enemys && g_enemys(car) && !JustTaken(car)) {             // ridden by an enemy: neither held on its stand nor balanced here; once he is off, it falls
            if (!s.enemys) { s.enemys = true; Say("motorcycle: %p has an enemy on it", car); }
            s.known = true; s.parked = false; continue;
        }
        if (s.enemys) { s.enemys = false; Say("motorcycle: %p lost its rider", car); }
        if (s.foe) { s.known = true; continue; }
        __try {
            const float* m = (const float*)(car + 0x208); const float x = m[12] - g_playerPos[0], y = m[13] - g_playerPos[1], z = m[14] - g_playerPos[2];
            float d = x * x + y * y + z * z; if (car == in) d = -2.f; else if (!s.known) { d = -1.f; if ((s.age += 0.25f) > 6.f) s.known = true; } else if (car == g_car) d *= 0.25f;
            if (d < bd) { bd = d; best = car; chassis = s.chassis; }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    if (best == g_car) return;
    if (Seen* s = Of(g_car)) { s->parked = g_parked; __try { memcpy(&s->at, g_car + 0x208, 64); } __except (EXCEPTION_EXECUTE_HANDLER) { s->parked = false; } }
    Seen* s = Of(best); g_stands = !s || !s->known || s->parked; g_known = s && s->known;
    g_trackedChassis = nullptr; g_car = best; g_trackedChassis = chassis;
    if (best) Say("motorcycle: at hand %p, %s", best, !g_known ? "new" : g_stands ? "on its stand" : "not on its stand");
}

static void NearLog(uint8_t* ch) {
    static struct { uint8_t* ch; ULONGLONG at; } was[8]; const ULONGLONG now = GetTickCount64();
    __try {
        for (auto& s : g_seen) if (s.is == 1 && s.car) {
            const float* m = (const float*)(s.car + 0x208); const float* q = (const float*)(ch + 0x1D8); const float d[3] = { q[12] - m[12], q[13] - m[13], q[14] - m[14] };
            if (Dot(d, d) > 6.f) continue;
            int k = 0; for (; k < 7 && was[k].ch && was[k].ch != ch; k++) {}
            if (was[k].ch == ch && now - was[k].at < 1000) return;
            was[k].ch = ch; was[k].at = now; uint8_t* prod = *(uint8_t**)(*(uint8_t**)(ch + 0x1C30) + 0x88);
            uint8_t** rs = *(uint8_t***)(ch + 0x1B50); uint8_t** re = *(uint8_t***)(ch + 0x1B58); uint32_t st[2] = {};       // as RuleSystem / StateId, his
            for (int i = 0; i < 2; i++) if (rs && rs + 2 * i < re && rs[2 * i]) { const uint32_t* id = ((const uint32_t* (*)(uint8_t*, unsigned))A->StateByIndex)(ch, (unsigned)i); if ((uintptr_t)id >= 0x10000) st[i] = *id; }
            Say("near: %p in %08X %08X at %.2f %.2f %.2f of %p, facing %.2f, upright %.2f, flags %02X, %d bones%s", ch, st[0], st[1], Dot(d, m), Dot(d, m + 4), Dot(d, m + 8), s.car, Dot(q + 8, m + 8), Dot(q + 4, m + 4), ch[0x430], prod ? *(int*)((*(uint8_t***)(prod + 0x38))[0] + 0x30) : -1, g_driver && g_driver(s.car) == ch ? ", the driver" : "");
            return;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
// the enemies on motorcycles, once a frame; one who is gone gives his place back when his pose has faded
static void Foes(float dt) {
    if (!g_driver) return;
    for (auto& f : g_foes) f.fresh = false;
    for (auto& s : g_seen) if (s.is == 1 && s.enemys && s.car && s.car != g_car) __try { FoeInput(s.car, s.chassis, dt); } __except (EXCEPTION_EXECUTE_HANDLER) { if (Fault("enemy rider")) g_driver = nullptr; }
    __try { FoeMoves(dt); } __except (EXCEPTION_EXECUTE_HANDLER) { for (auto& f : g_foes) { if (Seen* s = Of(f.car)) s->foe = false; f = {}; } if (Fault("enemies getting off or on")) g_driver = nullptr; }
    static bool was[8];
    for (int i = 0; i < 8; i++) {
        Foe& f = g_foes[i]; if (f.fresh) f.gone = 0.f; else { f.on = false; if (((f.gone += dt) > 1.f || (f.sat.weight <= 0.f && f.pillion.weight <= 0.f)) && !f.Busy()) f.who = nullptr; }
        if (f.on != was[i]) { was[i] = f.on; if (f.car) Say("motorcycle: enemy %p %s %p", f.who, f.on ? "in the saddle of" : "off", f.car); }
    }
}
static void Tick(float dt) {
    Foes(dt); Pick(dt); Hold(); FirstPersonTime(dt); Throwing(dt); FallCheck(dt); Ride(dt); Stand(dt); __try { Prompts(); } __except (EXCEPTION_EXECUTE_HANDLER) { g_maxProxy = nullptr; } MountRoot(); RiderInput(dt);
}
typedef void (*UpdateController_t)(void*, float);
static UpdateController_t o_UpdateController;
static void (*g_everyFrame)();                           // the host's own work once a frame, game thread
static void h_UpdateController(void* player, float dt) {
    o_UpdateController(player, dt);
    if (g_everyFrame) g_everyFrame();
    bool ok = false;
    __try {
        uint8_t* ch = *(uint8_t**)((uint8_t*)player + 0x20);
        if (ch && *(uintptr_t*)(ch + 8) == A->characterVtable) { memcpy(g_playerPos, ch + 0x208, 12); g_max = ch; g_player = (uint8_t*)player; ok = true; }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    if (ok && dt > 0.f && dt < 0.5f) Tick(dt);
}
static void Init(void (*say)(const char*, ...), uint32_t (*hash)(const char*)) {
    Say = say; if (!FindGame()) return;
    g_hFork = hash("jnt_vpart_chassis_upperstearing");
    InstallHooks();
    Hook("UpdateController", A->UpdateController, h_UpdateController, &o_UpdateController);
    Say("motorcycle: %d of %d hooks in place (%s)", g_hooksOk, g_hooksWanted, A->name);
}
#else
static uint8_t* PlayersVehicle() { return nullptr; }                 // the test tool has its own
#endif
}
