// The motorcycle rider's pose, computed: no game code here, so tools\carbodies\rider_preview.py can draw it outside the game (rider_preview.cpp).
// Max's skeleton (skel012, 171 bones) in model space = the seat joint's frame of the bike: x right, y up, z back, origin (0, 0.863, 0.422) of
// the vehicle. hands: on the grips, turned with the fork; feet: on the pegs, or on the ground when it (nearly) stands or turns slowly.
// Quaternions x y z w, matrices with the axes in rows (row vectors), like the game's. The left limbs' bones are the right ones mirrored
// with all three axes negated (skel012).
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace rider {

struct V { float x, y, z; };
inline V operator+(V a, V b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline V operator-(V a, V b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline V operator*(V a, float s) { return { a.x * s, a.y * s, a.z * s }; }
inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V cross(V a, V b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
inline float len(V a) { return sqrtf(dot(a, a)); }
inline V norm(V a) { float l = len(a); return l > 1e-6f ? a * (1.f / l) : V{ 0, 1, 0 }; }
inline V mix(V a, V b, float t) { return a + (b - a) * t; }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float smooth(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }

struct Q { float x, y, z, w; };
inline Q operator*(Q p, Q q) {                     // p's child q: Hamilton p q (rotate by q first)
    return { p.w * q.x + p.x * q.w + p.y * q.z - p.z * q.y, p.w * q.y - p.x * q.z + p.y * q.w + p.z * q.x,
             p.w * q.z + p.x * q.y - p.y * q.x + p.z * q.w, p.w * q.w - p.x * q.x - p.y * q.y - p.z * q.z };
}
inline Q conj(Q q) { return { -q.x, -q.y, -q.z, q.w }; }
inline Q normq(Q q) { float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); return { q.x / l, q.y / l, q.z / l, q.w / l }; }
inline V rot(Q q, V v) { V u{ q.x, q.y, q.z }; V t = cross(u, v) * 2.f; return v + t * q.w + cross(u, t); }
inline Q axis(V a, float ang) { float s = sinf(ang / 2); return { a.x * s, a.y * s, a.z * s, cosf(ang / 2) }; }
inline Q slerp(Q a, Q b, float t) {
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w, s = d < 0 ? -t : t, k = 1 - t;
    return normq({ a.x * k + b.x * s, a.y * k + b.y * s, a.z * k + b.z * s, a.w * k + b.w * s });
}
inline Q frame(V X, V Y, V Z) {                    // rotation taking the unit axes to X, Y, Z
    float m[3][3] = { { X.x, X.y, X.z }, { Y.x, Y.y, Y.z }, { Z.x, Z.y, Z.z } }, t = m[0][0] + m[1][1] + m[2][2];
    if (t > 0) { float s = sqrtf(t + 1) * 2; return normq({ (m[1][2] - m[2][1]) / s, (m[2][0] - m[0][2]) / s, (m[0][1] - m[1][0]) / s, s / 4 }); }
    int i = m[1][1] > m[0][0] ? 1 : 0; if (m[2][2] > m[i][i]) i = 2;
    int j = (i + 1) % 3, k = (i + 2) % 3;
    float s = sqrtf(1 + m[i][i] - m[j][j] - m[k][k]) * 2, q[4];
    q[i] = s / 4; q[j] = (m[i][j] + m[j][i]) / s; q[k] = (m[i][k] + m[k][i]) / s; q[3] = (m[j][k] - m[k][j]) / s;
    return normq({ q[0], q[1], q[2], q[3] });
}

enum Bone { HIPS = 1, UPPERHIPS = 2, SPINE = 3, SPINE1 = 4, SPINE2 = 5, NECK = 6, HEAD = 7, R_SHOULDER = 69, L_SHOULDER = 100, LOWERHIPS = 142, BONES = 171 };
struct Arm { int arm, fore, hand, fore_roll, df1, df2, arm_roll, arm_df1, arm_df2, finger0, finger1; };
struct Leg { int up, leg, foot, toe, knee, leg_roll, up_roll, seat; };
static const Arm ARM[2] = { { 70, 71, 72, 91, 92, 93, 94, 95, 96, 73, 89 }, { 101, 102, 103, 122, 123, 124, 125, 126, 127, 104, 120 } };
static const Leg LEG[2] = { { 143, 144, 146, 147, 148, 145, 151, 152 }, { 156, 157, 159, 160, 161, 158, 162, 163 } };
#include "rider_fingers.h"                         // FINGERS[2][17]: the fingers closed round a rim (the game's driving pose, posedump)

struct In {
    float dt = 1 / 60.f;
    float speed = 0;                               // m/s along the nose, < 0 = backwards
    float steer = 0;                               // the fork's angle, rad, > 0 = to the right (wheel +0x15C)
    float turn = 0;                                // the steering key, -1 left .. 1 right
    float gas = 0, brake = 0;                      // 0..1
    float weight = 0;                              // forward 1 / back -1 (keys), in the air
    float roll = 0;                                // the bike's lean, rad, > 0 = to the right
    float accel = 0, rise = 0;                     // m/s2 along the nose / upwards, of the bike
    bool air = false;                              // both wheels off the ground
    float ground[2] = { -0.863f, -0.863f };        // height of the ground under the right / left foot's place (model space)
    float up[3] = { 0, 1, 0 };                     // the world's up in model space
    float back = 0;                                // the reverse key while he walks it back, 0..1
    bool first = false;                            // seen through his own eyes: he does not turn round when he walks it back
    float spin = 0;                                // how fast the bike turns, rad/s, > 0 = its nose to the left
    bool moved = false; float step[2] = {}, turned = 0;        // how far it went since the last pose (its right, back; rad, > 0 = nose to the left): what the feet on the ground go by
    // the weapon (photo26): the game has it in the hand at once and leaves 0.13 s to draw it; here the hand goes and gets it
    bool aim = false;                              // the game wants it drawn (aiming, firing), else put away or never drawn
    bool fire = false;                             // being fired or loaded: no time to lose, the arm follows the game at once
    bool away = false;                             // the game is putting it away
    bool inhand = false;                           // the game has it in the hand
    int holster = 153;                             // the bone it hangs on, on the right thigh (sm_RightLegGunHolster_v2)
    bool pillion = false;                          // the one behind him: further back on the seat, feet up beside the seat, hands on the tail behind him
    const Q* model = nullptr;                      // the game's pose in model space: aiming, the right arm and the head are its
};
struct State {
    float foot[2] = {}, want[2] = {}, hold = 0, skim = 0, walk = 0, stride = 0;
    float stand = 0, bob = 0, bobv = 0, lean = 0.26f, side = 0, look = 0, twist = 0, pedal = 0, shift = 0, steer = 0, rough = 0, behind = 0, behindv = 0, over = -1, overT = 0, rest[2] = {}, ground[2] = { -0.863f, -0.863f };
    int last = 1;                                  // the foot put down last (1 = left)
    bool going = false;                            // walking it back, or finishing the step
    float pace = 0; float px[2] = { 0.34f, -0.34f }, pz[2] = { -0.32f, -0.32f }, fx[2] = {}, fz[2] = {};    // where each foot is on the ground (it stays there while the bike moves); where it left it
    // rest: how far each hand is from the grip to the seat behind him: looking back he turns with the whole body, and the arm of that side plants itself there
    // drawing: the hand leaves the grip for the holster (reach), closes on the weapon (grab: out), pulls it out and raises it (raise); putting away: back the same way
    float reach = 0, grab = 0, raise = 0, eyes = 0; bool out = false;
    Q aimed[14] = {}, clav[2] = {}; bool known = false;                         // the game's aim as last seen (AIMED), the shoulders before he drew
};
// walking it back: a foot is on the ground for STANCE of the time and goes with the ground, then it is swung to where the next push starts
static const float STRIDE = 1.16f, STANCE = 0.52f;  // m the bike goes back in one step of each foot
static const float PATH_X = 0.32f, PATH_Z = -0.062f; // where the foot pushes: beside the bike, and the middle of its way
static const float BACK_PACE = 1.65f;               // m/s, on average
inline float BackPulse(float stride) { return 1 + 0.12f * cosf((stride - 0.35f) * 12.566371f); }      // fastest while one leg pushes alone
// the hand resting on the seat behind him, straight / at full lock: shoulder down (rad), shoulder back (rad), wrist behind the hips (m); beside the middle, over the seat (m), the hand's slope, its turn outwards; chest leaning over it at full lock (rad); the palm's tilt outwards, how much the fingers stay bent
static float REST[13] = { 0.30f, 0.50f, 0.f, 0.60f, 0.17f, 0.20f, 0.055f, 0.032f, 0.37f, -0.25f, 0.04f, 0.40f, 0.5f };
static float SeatTop(float z) { static const float Y[9] = { 0.849f, 0.848f, 0.849f, 0.872f, 0.887f, 0.900f, 0.910f, 0.915f, 0.919f }; const float u = clampf((z - 0.40f) / 0.04f, 0.f, 7.999f); const int k = (int)u; return Y[k] + (Y[k + 1] - Y[k]) * (u - k); }     // measured on the bike, 5 cm beside its middle
static const int AIMED[14] = { HEAD, NECK, SPINE2, SPINE1, R_SHOULDER, 70, 71, 72, 91, 92, 93, 94, 95, 96 };    // the first 8 in model space, the rest in their parent's
struct Out { Q q[BONES]; bool set[BONES]; V hips, seat[2]; bool keep, drawn; };                   // seat: where the bones of the buttocks are (LEG[].seat); keep: the weapon is in its holster, whatever the game says; drawn: it is in his hand

// the bones that only shape the skin of a leg, as the game's own poses have them (posedumps, tools\carbodies\photo\moto48.txt): the buttock's and
// the knee's turn back by half of what the thigh / the shin is off the reference pose, the buttock's moves out 1 mm a degree, the shin's lower
// part takes half of the foot's twist. Left alone they keep the car's pose, and the skin stays behind the leg
inline void LegSkin(Out& o, int i) {
    static const Q UP[2] = { { 0.02812f, -0.01855f, 0.99892f, -0.0321f }, { 0.0321f, 0.99892f, 0.01855f, 0.02812f } }, SHIN{ 0.09636f, 0.02225f, 0.00468f, 0.99509f }, KNEE{ 0, 0.09414f, 0, 0.99556f }, FOOT{ -0.05415f, 0.15882f, -0.01005f, 0.98577f };
    const Leg& G = LEG[i];
    auto off = [](Q ref, Q now) { Q d = conj(ref) * now; return d.w < 0 ? Q{ -d.x, -d.y, -d.z, -d.w } : d; };
    auto half = [](Q d) { return normq({ d.x, d.y, d.z, d.w + 1 }); };
    auto put = [&](int b, Q q) { o.q[b] = normq(q); o.set[b] = true; };
    Q d = off(UP[i], o.q[G.up]), f = off(FOOT, o.q[G.foot]);
    put(G.seat, conj(half(d))); o.seat[i] = { 0, 0, (i ? -1.f : 1.f) * 0.001f * 57.2958f * 2 * acosf(fminf(d.w, 1.f)) };
    put(G.knee, KNEE * conj(half(off(SHIN, o.q[G.leg]))));
    put(G.leg_roll, KNEE * axis({ 0, 1, 0 }, clampf(atan2f(f.y, f.w), -0.6f, 0.6f)));
    put(G.up_roll, { 0, 0, 0, 1 });
}

// 0..1 with speed left at the end: the hand does not stop at the holster
inline float swift(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t) * 0.35f + t * t * (2 - t) * 0.65f; }

inline void to(float& x, float goal, float rate, float dt) { x += (goal - x) * (1.f - expf(-rate * dt)); }

// two bones from S to W, bent towards pole; the joint between them
inline V Bend(V S, V& W, float a, float b, V pole) {
    V d = W - S; float l = len(d), top = (a + b) * 0.995f;
    V u = norm(d);
    if (l > top) { l = top; W = S + u * l; }
    if (l < fabsf(a - b) + 0.02f) l = fabsf(a - b) + 0.02f;
    float c = (a * a + l * l - b * b) / (2 * a * l), h = a * sqrtf(fmaxf(0.f, 1 - c * c));
    V p = norm(pole - u * dot(pole, u));
    return S + u * (a * c) + p * h;
}

// the body on the way to the holster: sits up, leans over to the right, turns to the right, the shoulder goes down (rad; tools\carbodies\gun_preview.py fit)
#ifndef DRAW_BODY
#define DRAW_BODY static const float
#endif
DRAW_BODY BODY_DRAW[4] = { 0.06f, 0.18f, 0.35f, 0.50f };

inline void Pose(const In& in, State& s, const Q* local, const V* pos, Out& o) {
    memset(&o, 0, sizeof o);
    const float dt = clampf(in.dt, 0.001f, 0.1f), v = in.speed, av = fabsf(v);
    // ---- what the rider does
    to(s.steer, in.steer, 25, dt);
    int inner = in.turn > 0 ? 0 : 1;
    float want[2] = {};
    bool still = av < (s.foot[0] + s.foot[1] > 0.5f ? 1.6f : 0.9f), slow = !in.pillion && v > 0 && v < (s.skim > 0.3f ? 6.5f : 5.5f) && fabsf(in.turn) > 0.35f;
    bool back = !in.pillion && (v < (s.walk > 0.3f ? -0.08f : -0.25f) || (in.back > 0.1f && v < 0.3f)) && v > -6.f && !in.air;
    if (!in.air) {
        if (back || s.going) want[0] = want[1] = 1;                             // both feet walk it back, and finish the step
        else if (still) { int f = fabsf(in.roll) > 0.07f ? (in.roll > 0 ? 0 : 1) : fabsf(in.turn) > 0.35f ? inner : s.last; want[f] = 1; }
        else if (slow) want[inner] = 1;                                         // the inner foot out, over the ground
    }
    if (in.pillion) want[0] = want[1] = 0;
    s.hold += dt;
    if ((want[0] != s.want[0] || want[1] != s.want[1]) && (s.hold > 0.35f || in.air)) { s.want[0] = want[0]; s.want[1] = want[1]; s.hold = 0; }
    for (int f = 0; f < 2; f++) {
        float step = dt / (s.want[f] > s.foot[f] ? 0.28f : 0.38f);
        s.foot[f] += clampf(s.want[f] - s.foot[f], -step, step);
        if (s.want[f] > 0 && s.want[1 - f] == 0) s.last = f;
        to(s.ground[f], clampf(in.ground[f], -1.15f, -0.45f), 18, dt);
    }
    to(s.skim, slow && !still ? 1.f : 0.f, 6, dt);
    // walking it back: the foot that is on the ground pushes and stays where it is, the other one goes back for the next step
    const float gone[3] = { in.moved ? in.step[0] : 0.f, in.moved ? in.step[1] : -v * dt, in.moved ? in.turned : in.spin * dt };
    to(s.pace, clampf(gone[1] / dt, 0.f, 2.5f), 12, dt);
    const float astern = s.pace;
    if (back && !s.going) { s.stride = s.last ? 0.1f : 0.6f; s.going = true; for (int i = 0; i < 2; i++) { s.fx[i] = s.px[i]; s.fz[i] = s.pz[i]; } }
    if (s.going) {
        const bool lifted = s.stride >= STANCE || (s.stride >= STANCE - 0.5f && s.stride < 0.5f);
        if (!back && !lifted) s.going = false;                                   // both feet down: he stands
        const float T = STANCE * STRIDE / fmaxf(astern, 0.6f), was = s.stride;
        if (s.going) s.stride += (back ? fmaxf(clampf(gone[1], 0.f, 0.15f), 0.6f * in.back * dt) : 1.3f * dt) / STRIDE;
        s.stride -= floorf(s.stride);
        for (int i = 0; i < 2; i++) {
            const float m = i ? -1.f : 1.f, X = m * PATH_X, W = in.spin * T * 0.5f;
            const float x0 = X + W * 0.30f, z0 = PATH_Z - 0.12f * fminf(1.f, fabsf(s.steer)) * fabsf(s.behind) + 0.5f * STANCE * STRIDE * clampf(astern / (0.7f * BACK_PACE), 0.35f, 1.f) - W * X;       // where the push starts: its path is centred beside the seat
            float ph = s.stride + (i ? 0.5f : 0.f), old = was + (i ? 0.5f : 0.f); ph -= floorf(ph); old -= floorf(old);
            if (ph < STANCE) {
                const float k = ph / STANCE;
                if (s.foot[i] < 0.6f) { s.px[i] = x0 - 2 * W * 0.30f * k; s.pz[i] = z0 - STANCE * STRIDE * k + 2 * W * X * k; }        // still on its way down from the peg
                else if (old >= STANCE) { s.px[i] = x0; s.pz[i] = z0; }
                else { const float x = s.px[i], z = s.pz[i] + 0.422f; s.px[i] -= gone[0] + gone[2] * z; s.pz[i] -= gone[1] - gone[2] * x; }
                s.pz[i] = clampf(s.pz[i], PATH_Z - 0.46f, PATH_Z + 0.36f); s.px[i] = m * clampf(m * s.px[i], 0.27f, 0.42f);
                s.fx[i] = s.px[i]; s.fz[i] = s.pz[i];
            } else {
                const float u = (ph - STANCE) / (1 - STANCE), e = smooth(u);
                s.px[i] = s.fx[i] + (x0 - s.fx[i]) * e + m * 0.025f * sinf(u * 3.14159f); s.pz[i] = s.fz[i] + (z0 - s.fz[i]) * e;
            }
        }
    } else for (int i = 0; i < 2; i++) {                                         // standing they stay where they are; else beside the bike, turning: forward
        const float x = (i ? -1.f : 1.f) * (0.34f + 0.07f * s.skim), z = -0.32f - 0.30f * s.skim;
        if (s.foot[i] < 0.02f) { s.px[i] = x; s.pz[i] = z; }
        else if (av > 0.3f || s.skim > 0.02f) { to(s.px[i], x, 8, dt); to(s.pz[i], z, 8, dt); }
    }
    to(s.walk, s.going ? 1.f : 0.f, s.going ? 10.f : 6.f, dt);
    // he looks over the shoulder on the side the tail goes to; the weight goes from foot to foot
    s.overT = s.steer * s.over < -0.12f ? s.overT + dt : 0.f;
    if (s.overT > 0.15f || (s.walk < 0.05f && fabsf(s.steer) > 0.12f)) { s.over = s.steer > 0 ? 1.f : -1.f; s.overT = 0; }
    const bool armed = in.aim || in.away || s.reach > 0;                          // the weapon goes first
    { const float goal = back && !in.first ? s.over * (armed ? 0.35f : 1.f) : 0.f, K = 9.f; s.behindv = (s.behindv + K * K * dt * (goal - s.behind)) / (1 + 2 * K * dt + K * K * dt * dt); s.behind += s.behindv * dt; }      // starts and ends softly
    for (int i = 0; i < 2; i++) {
        const float side = i ? -1.f : 1.f;
        const bool plant = back && s.walk > 0.5f && side * s.behind > 0.35f && s.rest[1 - i] < 0.45f && !(armed && !i);
        s.rest[i] = clampf(s.rest[i] + (plant ? dt / 0.42f : -dt / 0.32f), 0.f, 1.f);
    }
    const float TAU = 6.2831853f, half = fmodf(s.stride * 2, 1.f);
    const float push = s.walk * cosf((s.stride - 0.30f) * TAU), reachy = s.walk * cosf((s.stride - 0.10f) * TAU);      // > 0 = he stands on the right foot / the right foot is the one behind
    const float heave = s.walk * (0.5f + 0.5f * cosf((s.stride - 0.35f) * 2 * TAU)), plant = s.walk * half * 8 * expf(1 - half * 8);
    to(s.rough, fminf(fabsf(in.rise) / 25.f, 1.f), fabsf(in.rise) / 25.f > s.rough ? 8.f : 1.2f, dt);
    to(s.stand, in.air ? 1.f : av > 7.f ? clampf((s.rough - 0.25f) * 1.6f, 0.f, 0.7f) : 0.f, in.air ? 9.f : 4.f, dt);
    s.bobv += (-in.rise * 0.045f - s.bob * 160.f - s.bobv * 18.f) * dt;          // the legs take the bumps: a damped spring
    s.bob = clampf(s.bob + s.bobv * dt, -0.07f, 0.05f);
    float tuck = clampf((av - 14.f) / 26.f, 0.f, 1.f);
    to(s.lean, 0.24f + 0.30f * tuck + 0.012f * clampf(in.accel, -9.f, 9.f) + 0.16f * s.stand - (still ? 0.05f : 0.f), 5, dt);
    to(s.shift, in.air ? in.weight : 0.45f * clampf(in.accel / 9.f, -1.f, 1.f), 6, dt);
    float turning = in.turn * clampf(av / 12.f, 0.25f, 1.f);
    to(s.side, clampf(0.28f * in.roll + 0.10f * turning, -0.28f, 0.28f) * (1 - s.skim) - s.skim * 0.6f * in.roll - s.skim * 0.10f * in.turn, 6, dt);
    to(s.look, 0.45f * in.turn, 5, dt);
    to(s.twist, in.gas, 12, dt);
    to(s.pedal, in.brake, 12, dt);

    // ---- the weapon
    if (in.model) {
        const float k = in.fire ? 4.f : 1.f;
        auto go = [&](float& x, float rate) { x = clampf(x + dt * rate, 0.f, 1.f); };
        // one movement: what is left of a step when the hand gets to the holster goes to the next part
        float left = dt;
        auto part = [&](float& x, float goal, float rate) { const float need = fabsf(goal - x) / rate, t = fminf(need, left); x += (goal > x ? t : -t) * rate; if (need <= left) x = goal; left -= t; return x == goal; };
        if (in.aim) {
            if (!s.out) s.out = part(s.reach, 1, k / 0.24f);
            if (s.out) part(s.raise, 1, k / 0.38f);
            go(s.grab, s.out ? k / 0.05f : s.reach > 0.78f ? k / 0.10f : -1 / 0.08f);
        } else {
            if (s.out) s.out = !part(s.raise, 0, (in.inhand ? 1.f : 2.f) / 0.50f);         // he does not wait for the game, which hangs it back 0.57 s after the start
            if (!s.out) { part(s.reach, 0, 1 / 0.34f); go(s.grab, -1 / 0.08f); }
        }
        go(s.eyes, in.aim ? k / 0.25f : -1 / 0.40f);
    }
    o.drawn = s.out; o.keep = !s.out && (in.aim || in.away || s.reach > 0);
    // the game's pose jumps from state to state: followed softly; putting away goes the way it came, not the way of the game's car
    if (in.model) {
        if (in.aim || !s.known) for (int i = 0; i < 14; i++) {
            const bool head = i < 2, first = !s.known || (head ? s.eyes <= 0.1f : s.raise <= 0);
            s.aimed[i] = slerp(s.aimed[i], i < 8 ? in.model[AIMED[i]] : local[AIMED[i]], first || (in.fire && !head) ? 1.f : 1 - expf(-(head ? 16.f : 30.f) * dt));
        }
        for (int i = 0; i < 2; i++) if (!s.known || (s.reach <= 0 && !in.aim)) s.clav[i] = slerp(s.clav[i], local[i ? L_SHOULDER : R_SHOULDER], s.known ? 1 - expf(-8 * dt) : 1.f);
        s.known = true;
    }
    const float eyes = in.model ? smooth(s.eyes) : 0.f, gun = in.model ? smooth((s.raise - 0.48f) / 0.52f) : 0.f;      // gun 1 = the arm is the game's
    const float reach = swift(s.reach), pull = 1 - swift(1 - s.raise / 0.66f), down = reach * (1 - smooth(s.raise));          // down: he sits up and turns for it
    Q gl[BONES]; V gp[BONES];                                                    // model space of what is set here
    auto set = [&](int b, Q model, Q parent) { o.q[b] = normq(conj(parent) * model); o.set[b] = true; gl[b] = model; };
    // ---- pelvis and spine: pitch > 0 = back
    const float bar = in.pillion ? 0.f : clampf(s.steer, -1.f, 1.f), L = (in.pillion ? 0.30f * s.lean - 0.09f : s.lean) + (0.22f - s.lean) * 0.85f * down + (0.42f * bar * bar + 0.10f * fabsf(bar)) * (1 - 0.5f * fabsf(s.behind)) + (0.11f + 0.10f * fmaxf(0.f, bar * s.behind)) * fabsf(s.behind) + 0.07f * heave + 0.04f * plant, sit = 1 - s.stand;   // a turned bar pulls the outer shoulder after it
    V hips{ -0.035f * s.side / 0.2f + 0.02f * (s.foot[0] - s.foot[1]) * sit, 0.082f + 0.13f * s.stand + s.bob - 0.016f * plant + 0.008f * heave, 0.022f * heave - 0.045f - 0.05f * fabsf(bar) - (0.045f + 0.14f * fabsf(bar)) * fabsf(s.behind) - 0.075f * s.shift - 0.03f * s.stand };
    hips.x = clampf(hips.x + 0.07f * s.side, -0.06f, 0.06f);
    hips.x += 0.030f * push;
    if (in.pillion) hips = hips + V{ 0, 0.050f - 0.12f * s.stand, 0.310f };
    o.hips = hips;
    const float planted = smooth(s.rest[0]) - smooth(s.rest[1]);                  // the hand on the seat: right > 0
    const V X{ 1, 0, 0 }, Y{ 0, 1, 0 }, Z{ 0, 0, 1 };
    auto body = [&](float pitch, float roll, float yaw) { return axis(Y, -yaw) * (axis(Z, -roll) * axis(X, -pitch)); };    // forward / to the right / to the right
    Q pelvis = body(L * 0.55f - 0.10f, s.side * 0.35f - 0.045f * push, 0.07f * reachy + 0.17f * s.behind), root{ 0, 0, 0, 1 };
    set(UPPERHIPS, pelvis, root); gp[UPPERHIPS] = hips;
    set(LOWERHIPS, pelvis, root); gp[LOWERHIPS] = hips;
    const struct { int b; float pitch, roll, yaw; } S[5] = {
        { SPINE, L * 0.85f - 0.05f, 0.6f, 0.10f }, { SPINE1, L * 1.05f - 0.16f, 0.85f, 0.20f }, { SPINE2, L * 1.25f + 0.16f, 1.f, 0.30f },
        { NECK, L * 0.70f + 0.02f, 0.25f, 0.65f }, { HEAD, L * 0.10f + 0.02f, -0.1f, 1.f } };
    Q p = pelvis; V at = hips;
    for (auto& k : S) {
        at = at + rot(p, pos[k.b]);
        float level = k.b == HEAD ? -0.55f * in.roll : k.b == NECK ? -0.25f * in.roll : 0.f;    // the eyes stay with the horizon
        const float follow = k.b == HEAD ? 0.35f : k.b == NECK ? 0.6f : k.yaw / 0.30f;
        const float turned = k.b == HEAD ? 2.05f : k.b == NECK ? 1.40f : k.b == SPINE2 ? 0.92f : k.b == SPINE1 ? 0.62f : 0.36f, over = k.b == HEAD ? 0.05f : k.b == NECK ? 0.12f : k.b == SPINE2 ? 0.17f : k.b == SPINE1 ? 0.12f : 0.06f;
        float yaw = s.look * k.yaw * (1 - fabsf(s.behind)) + 0.62f * bar * follow * (1 - fabsf(s.behind)) + s.behind * turned * (k.b >= NECK ? 1.f : 1 - 0.4f * fabsf(bar));
        const float turnin = k.b == HEAD ? 0.2f : k.b == NECK ? 0.5f : k.yaw / 0.30f;
        Q q = body(k.pitch - BODY_DRAW[0] * down * turnin, s.side * k.roll + level + (k.b == HEAD ? 0.f : 0.075f * push * k.roll) + 0.08f * s.steer * s.walk * k.roll + over * s.behind * (1 - 0.9f * fabsf(bar)) + (k.b >= NECK ? 0.3f : k.roll) * REST[10] * planted * fminf(1.f, fabsf(bar) / 0.5f) + BODY_DRAW[1] * down * turnin, yaw + BODY_DRAW[2] * down * turnin);
        const float as = k.b == HEAD ? eyes : k.b == NECK ? 0.8f * eyes : k.b == SPINE2 ? 0.55f * gun : k.b == SPINE1 ? 0.25f * gun : 0.f;
        if (as > 0) q = slerp(q, s.aimed[k.b == HEAD ? 0 : k.b == NECK ? 1 : k.b == SPINE2 ? 2 : 3], as);
        set(k.b, q, p); gp[k.b] = at; p = q;
    }
    const V O{ 0, 0.863f, 0.422f };
    // ---- legs
    for (int i = 0; i < 2; i++) {
        const Leg& G = LEG[i]; const float m = i ? -1.f : 1.f;
        V hip = hips + rot(pelvis, pos[G.up]);
        const float peg_pitch = 0.10f + 0.10f * s.stand + (i ? 0.f : 0.22f * s.pedal * (1 - s.stand));   // toes down; the right foot brakes
        const float f = smooth(s.foot[i]);
        // on the ground: beside the bike; turning: forward and just over it; pushing back: strides
        float ph = s.stride + (i ? 0.5f : 0.f); ph -= floorf(ph);
        const float u = clampf((ph - STANCE) / (1 - STANCE), 0.f, 1.f), k = clampf(ph / STANCE, 0.f, 1.f), lift = 0.095f * sinf(powf(u, 0.85f) * 3.14159f);
        V gnd{ s.px[i], s.ground[i] + 0.045f * s.skim * clampf(av / 2.f, 0.f, 1.f) + s.walk * lift, s.pz[i] };      // the sole under the ankle
        V U = norm(V{ in.up[0], in.up[1], in.up[2] });
        // it lands on the ball of the foot, the heel comes down and pushes last
        float gp_pitch = -0.12f * s.skim + s.walk * (u > 0 ? -0.08f + 0.36f * smooth(u) + 0.22f * sinf(u * 3.14159f) : 0.28f * (1 - smooth(k / 0.35f)) - 0.08f * smooth((k - 0.4f) / 0.6f));
        gnd.y += s.walk * (gp_pitch > 0 ? 0.13f : -0.05f) * sinf(gp_pitch);
        // foot axes (right): y down through the sole, z back, x = y x z = to the left; toes a little outwards
        float yaw = (0.10f + 0.16f * f) * m, pt = peg_pitch + (gp_pitch - peg_pitch) * f;
        V down = norm(mix(V{ 0, -1, 0 }, U * -1.f, f));
        V fwd = norm(V{ sinf(yaw), 0, -cosf(yaw) } - down * dot(V{ sinf(yaw), 0, -cosf(yaw) }, down));
        V toe = fwd * cosf(pt) + down * sinf(pt), fy = down * cosf(pt) - fwd * sinf(pt), fz = toe * -1.f, fx = cross(fy, fz);
        V peg = (in.pillion ? V{ m * 0.215f, 0.400f, 0.500f } : V{ m * 0.225f, 0.281f, 0.180f }) - O;
        V onpeg = peg - fy * 0.112f + fz * 0.085f, ankle = mix(onpeg, gnd + U * 0.112f, f);
        ankle = ankle + V{ m * 0.10f, 0.05f, 0 } * (4 * f * (1 - f));              // round the peg on its way
        V pole{ m * (0.24f + 0.45f * s.skim * f + 0.10f * f), 0.30f, -1.f };
        if (in.pillion) pole = V{ m * 0.75f, 0.35f, -1.f };                       // his knees beside the rider
        V kn = Bend(hip, ankle, 0.4775f, 0.4190f, pole);
        V du = norm(kn - hip), dl = norm(ankle - kn), n = cross(du, dl);
        if (len(n) < 0.05f) n = cross(du, pole) * -1.f;
        n = norm(n) * (n.x * 1.f < 0 ? 1.f : -1.f);                                // both legs' x points left
        auto bone = [&](V d) { V x = norm(n - d * dot(n, d)); V y = i ? d * -1.f : d; return frame(x, y, cross(x, y)); };
        Q qu = bone(du), ql = bone(dl), qf = i ? frame(fx, fy * -1.f, fz * -1.f) : frame(fx, fy, fz);
        set(G.up, qu, pelvis); set(G.leg, ql, qu); set(G.foot, qf, ql);
        gp[G.up] = hip; gp[G.leg] = kn; gp[G.foot] = ankle;
        LegSkin(o, i);
    }
    // ---- arms: the hands on the grips
    const V fork{ 0, 0.919f, -0.407f }, sa{ 0, 0.93970f, 0.34202f };
    const Q st = axis(sa, -s.steer);
    // where the wrist is when the hand holds the holstered weapon (AttachHandRight on the holster's bone)
    V hw{}; Q hq{ 0, 0, 0, 1 };
    if (reach > 0) {
        const int up = LEG[0].up, on = in.holster, at = 90;
        V hp = gp[up] + rot(gl[up], pos[153]); Q h = gl[up] * local[153];
        if (on == 154) { hp = hp + rot(h, pos[154]); h = h * local[154]; }
        hq = normq(h * conj(local[at])); hw = hp - rot(hq, pos[at]);
    }
    for (int i = 0; i < 2; i++) {
        const Arm& A = ARM[i]; const float m = i ? -1.f : 1.f;                   // side; the left bones have their axes negated
        int cl = i ? L_SHOULDER : R_SHOULDER;
        Q clav = gl[SPINE2] * (in.model ? s.clav[i] : local[cl]);
        if (i && down + gun > 0) clav = axis(Y, -0.28f * fmaxf(down, gun)) * clav;    // the left shoulder goes forward: that hand stays on the bar
        const float rest = smooth(s.rest[i]);
        if (m * s.behind > 0) clav = axis(Y, m * 0.34f * fabsf(s.behind) * (1 - rest)) * clav;        // the shoulder he looks over goes back with the chest: until the hand has let go its arm needs the reach
        else if (s.behind != 0) clav = axis(Y, -m * (0.52f + 0.6f * fabsf(bar)) * fabsf(s.behind)) * clav;                   // the other one goes forward with its hand on the grip
        if (in.pillion) clav = axis(Y, -m * 0.30f) * (axis(Z, -m * 0.42f) * clav);      // the shoulders down and back, to the hands
        const float turn = fminf(1.f, fabsf(bar) / 0.5f);
        clav = axis(Y, -m * mix(REST[2], REST[3], turn) * rest) * (axis(Z, -m * mix(REST[0], REST[1], turn) * rest) * clav);                              // the shoulder goes down with the hand it leans on
        { V a0 = gp[SPINE2] + rot(gl[SPINE2], pos[cl]); gl[cl] = clav; gp[cl] = a0; }
        V sh = gp[cl] + rot(clav, pos[A.arm]);
        V grip = rot(st, V{ m * 0.335f, 1.131f, -0.287f } - fork) + fork - O;
        V out = norm(rot(st, V{ m * 0.967f, 0, 0.256f }));                       // along the grip, outwards
        float drop = 0.22f - (i ? 0.f : 0.42f * s.twist) - 0.15f * s.stand;       // fingers over the top; the right wrist rolls the throttle on
        V f0 = rot(st, V{ 0, -sinf(drop), -cosf(drop) }); f0 = norm(f0 - out * dot(f0, out));
        // hand axes (right): z outwards, y to the knuckles, x to the palm's side
        V hz = out * m, hy = f0, hx = cross(hy, hz);                             // the mirrored frame first: right-hand axes of a right hand
        if (i) { hz = out; hx = cross(hy, hz) * -1.f; }
        V wrist = grip - hx * 0.036f - hy * 0.070f;
        V pole{ m * (0.75f + 0.25f * s.stand), -0.55f + 0.35f * s.stand, 0.55f };
        Q qh = i ? frame(hx * -1.f, hy * -1.f, hz * -1.f) : frame(hx, hy, hz);
        if (in.pillion) {                                                        // Pablo: he holds on to the bike, not to the rider: the palms on the tail behind him, the fingers over its edge
            hy = norm(V{ m * 0.12f, -0.26f, 0.95f }); { const V pd{ -m * 0.20f, -1, 0 }; hx = norm(pd - hy * dot(pd, hy)); } hz = cross(hx, hy); if (i) hz = hz * -1.f;
            qh = i ? frame(hx * -1.f, hy * -1.f, hz * -1.f) : frame(hx, hy, hz); wrist = V{ m * 0.072f, 0.955f, 0.825f } - O; pole = V{ m * 0.7f, 0.1f, 0.8f };
        }
        if (rest > 0) {                                                          // the palm on the seat's end behind him, the fingers back and outwards; round the hip on its way
            V py = norm(V{ m * REST[9], REST[8], 0.90f }), px = norm(V{ -m * REST[11], -1, 0 }); px = norm(px - py * dot(px, py));
            V pz = cross(px, py); if (i) pz = pz * -1.f;
            const Q qr = i ? frame(px * -1.f, py * -1.f, pz * -1.f) : frame(px, py, pz);
            const float z = O.z + hips.z + mix(REST[4], REST[5], turn);
            const V w = V{ m * REST[6], SeatTop(z) + REST[7], z } - O;
            wrist = mix(wrist, w, rest) + V{ m * 0.24f, 0.03f, 0 } * (4 * rest * (1 - rest)); qh = slerp(qh, qr, rest); pole = mix(pole, V{ m * 0.80f, 0.10f, 0.70f }, rest);
        }
        if (!i && reach > 0) {
            // the shoulder goes down and back with it; the hand passes over the thigh and comes to the holster from outside
            clav = axis(norm(V{ 0.45f, 0.35f, 1.f }), -BODY_DRAW[3] * reach) * clav; gl[cl] = clav; sh = gp[cl] + rot(clav, pos[A.arm]);
            wrist = mix(wrist, hw, reach) + V{ 0.11f, 0.05f, 0 } * (4 * reach * (1 - reach));
            qh = slerp(qh, hq, smooth(s.reach * 1.15f)); pole = mix(pole, V{ 0.55f, 0.25f, 1.f }, reach);
            // photo27 (Pablo): the weapon is pulled straight up beside the body, the elbow high behind it; only from the ribs on it goes to the aim
            const V top = sh + V{ 0.09f, -0.13f, 0.11f }, mid{ top.x, wrist.y + 0.22f, wrist.z };
            wrist = mix(mix(wrist, mid, pull), mix(mid, top, pull), pull); pole = mix(pole, V{ 0.60f, 0.15f, 1.f }, pull);
            qh = slerp(qh, s.aimed[7], 0.45f * smooth((pull - 0.25f) / 0.75f));       // the muzzle comes up with it
        }
        const float a = 0.2690f, b = 0.2550f;
        V w = wrist, el = Bend(sh, w, a, b, pole);
        V du = norm(el - sh), df = norm(w - el), n = norm(cross(du, df)) * -1.f;  // hinge: x of a right arm
        if (i) n = n * -1.f;
        auto bone = [&](V d, V hinge, float off) {                               // y along the bone (its child sits off by a small angle about x)
            V y = i ? d * -1.f : d, x = hinge;
            if (i) x = hinge * -1.f;
            V z = cross(x, y);
            Q q = frame(x, y, z);
            return q * axis(X, off);
        };
        Q qa = bone(du, n, 0.0856f), qf = bone(df, n, 0.0786f);
        if (!i && gun > 0) { clav = slerp(clav, s.aimed[4], gun); qa = slerp(qa, s.aimed[5], gun); qf = slerp(qf, s.aimed[6], gun); qh = slerp(qh, s.aimed[7], gun);
            const Q round = axis(Z, 0.15f * 4 * gun * (1 - gun)); qa = round * qa; qf = round * qf; qh = round * qh;      // clear of the thigh
        }
        set(cl, clav, gl[SPINE2]); set(A.arm, qa, clav); set(A.fore, qf, qa); set(A.hand, qh, qf);
        gp[A.arm] = sh; gp[A.fore] = el; gp[A.hand] = w;
        Q h = o.q[A.hand]; float tw = 2 * atan2f(h.y, h.w); if (tw > 3.14159f) tw -= 6.28318f; if (tw < -3.14159f) tw += 6.28318f;
        auto roll = [&](int bone, float r) { o.q[bone] = axis(Y, r); o.set[bone] = true; };
        roll(A.fore_roll, tw * 0.8f); roll(A.df1, tw * 0.27f); roll(A.df2, tw * 0.27f);
        roll(A.arm_roll, 0); roll(A.arm_df1, 0); roll(A.arm_df2, 0);
        for (int k = A.finger0; k <= A.finger1; k++) {
            const int n = k - A.finger0; Q f = rest > 0 ? slerp(FINGERS[i][n], FINGERS_OPEN[n], smooth(s.rest[i] / 0.35f)) : FINGERS[i][n];
            if (rest > 0) { f.z *= mix(1.f, REST[12], rest); f = normq(f); }      // flat on the seat
            if (!i && s.reach > 0) f = slerp(slerp(f, FINGERS_OPEN[n], smooth(s.reach / 0.35f)), FINGERS_GUN[n], smooth(0.35f * clampf((s.reach - 0.6f) / 0.4f, 0.f, 1.f) + 0.65f * s.grab));
            if (in.pillion) f = slerp(f, FINGERS_OPEN[n], 0.65f);
            o.q[k] = f; o.set[k] = true;
        }
        if (!i && gun > 0) {
            for (int k = A.finger0; k <= A.finger1; k++) o.q[k] = slerp(o.q[k], in.aim ? local[k] : FINGERS_GUN[k - A.finger0], gun);
            for (int k = 8; k < 14; k++) o.q[AIMED[k]] = slerp(o.q[AIMED[k]], s.aimed[k], gun);
        }
    }
}

}  // namespace rider
