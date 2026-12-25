// Max lifts the fallen motorcycle, computed like rider_pose.h (same skeleton, no game code; rider_preview.py draws it).
// Everything here is in the bike's ground frame B: origin = the point under the bike's origin, y up, z = the bike's back along the ground,
// x = its right side. The bike lies tilted by phi towards side s (+1 = its top to the right). It is only pushed up from that side: from the other
// one he would have to pull it. So if he is behind its wheels he first walks round its nose or tail. On the right side he turns his back to
// it, squats with his hips against the seat, one hand on the bar and one on the seat, and pushes it up with his legs, stepping backwards.
// Then he turns round to it, ready to get on.
#pragma once
#include "rider_pose.h"

namespace rider {

struct Lift {
    float s = 1, phi0 = 1.3f, phiEnd = -0.13f;             // side, tilt it lies at, tilt on its stand (towards s)
    float t = 0, walk = 0, t1 = 0, gait = 0;               // seconds since the start; the walk round: its length, time, 1 = a real walk, 0 = a step or two
    float r0 = 0, a0 = 0, r1 = 0, a1 = 0, da = 0, yaw0 = 0; // the walk: polar round the bike, and how he faced
    float swing[2] = {};                                   // how far ahead of him each foot is while he walks
    V at{}; float yaw = 0;                                 // where he is (B), yaw: forward = (-sin yaw, 0, -cos yaw)
    float phi = 0, bend = 0, grip = 0, weight = 0;
    V foot[2] = {}, from[2] = {}; float step[2] = { 1, 1 };  // feet planted (B), a step under way 0..1
    bool done = false;
};
static const float BENDT = 0.75f, LIFTT = 2.0f, OFFT = 0.95f;

inline V LiftPoint(const Lift& L, float x, float y, float z) {   // a point of the tilted bike, x outwards on Max's side
    return { L.s * (y * sinf(L.phi) + x * cosf(L.phi)), 0.10f * fabsf(sinf(L.phi)) + y * cosf(L.phi) - x * sinf(L.phi), z };
}
static const float HIPS_Z = 0.14f;                       // where along the bike his hips push: the seat's front end
inline V LiftHips(const Lift& L) {                      // his hips: against the seat's edge as far as they can go down to it
    V e = LiftPoint(L, 0.13f, 0.88f, HIPS_Z);
    float y = 0.93f + (clampf(e.y + 0.14f, 0.40f, 0.93f) - 0.93f) * L.bend;
    return { e.x + L.s * (0.13f + 0.10f * (1 - L.bend)), y, HIPS_Z };
}
inline float LiftDown(const Lift& L) { return (0.93f - LiftHips(L).y) / 0.53f; }      // 0 standing .. 1 squatting
inline float LiftStandAt(const Lift& L) { return fmaxf(fabsf(LiftHips(L).x) + 0.26f * LiftDown(L) + 0.02f, 0.44f); }
inline float wrap(float a) { return remainderf(a, 6.2831853f); }
inline V Turned(float yaw, V v) { return { v.x * cosf(yaw) + v.z * sinf(yaw), v.y, v.z * cosf(yaw) - v.x * sinf(yaw) }; }      // body -> B
static const float WALKV = 1.75f, WALKR = 0.35f;         // m/s, seconds to get there and to stop
static const float MIDDLE = 0.45f;                      // of the lying bike, towards its top: it takes 0 .. 1 m by 1.2 m each way
inline V LiftWalk(const Lift& L, float k) {             // the way round, k 0..1: clear of a rounded box round it
    float a = L.a0 + L.da * k, r = L.r0 + (L.r1 - L.r0) * k, c = cosf(a) / 0.84f, z = sinf(a) / 1.55f;
    float clear = 1.f / sqrtf(sqrtf(c * c * c * c + z * z * z * z));
    if (clear > r) r += (clear - r) * smooth(fminf(k, 1 - k) / 0.2f);
    return { L.s * MIDDLE + r * cosf(a), 0, r * sinf(a) };
}
// other: round the other end
inline void LiftStart(Lift& L, float roll, float rollStand, V max, float yaw, bool other = false) {
    L = Lift();
    L.s = roll > 0 ? -1.f : 1.f;                            // roll > 0 = the right side up: it lies on its left
    L.phi0 = L.phi = fabsf(roll); L.phiEnd = -L.s * rollStand;
    L.at = max; L.yaw0 = L.yaw = yaw;
    float x = L.s * LiftStandAt(L), z = HIPS_Z;
    max.x -= L.s * MIDDLE; x -= L.s * MIDDLE;
    L.r0 = sqrtf(max.x * max.x + max.z * max.z); L.a0 = atan2f(max.z, max.x); L.r1 = sqrtf(x * x + z * z); L.a1 = atan2f(z, x);
    L.da = wrap(L.a1 - L.a0); if (other) L.da -= L.da > 0 ? 6.2831853f : -6.2831853f;
    for (int i = 0; i < 24; i++) L.walk += len(LiftWalk(L, (i + 1) / 24.f) - LiftWalk(L, i / 24.f));
    L.gait = smooth((L.walk - 0.7f) / 0.6f);
    L.t1 = fmaxf(0.45f, L.walk / WALKV + WALKR);
    for (int i = 0; i < 2; i++) L.foot[i] = L.from[i] = L.at + Turned(yaw, V{ i ? -0.13f : 0.13f, 0, 0 });
}
// moves the lift on by dt; the bike's tilt is L.phi, Max stands at L.at / L.yaw
inline void LiftStep(Lift& L, float dt) {
    L.t += dt;
    const float t1 = L.t1, t2 = t1 + BENDT, t3 = t2 + LIFTT, t4 = t3 + OFFT;
    V was = L.at;
    float face = L.s > 0 ? -1.5707963f : 1.5707963f;        // his back to the bike: forward = s x
    float goal;
    if (L.t < t1) {
        float left = t1 - L.t, went = L.t < WALKR ? L.t * L.t / (2 * WALKR) : left < WALKR ? t1 - WALKR - left * left / (2 * WALKR) : L.t - WALKR / 2;
        L.at = LiftWalk(L, clampf(went / (t1 - WALKR), 0.f, 1.f));
        V go = L.at - was;
        goal = L.gait > 0.5f && left > 0.40f && len(go) > 1e-4f ? atan2f(-go.x, -go.z) : face;       // he looks where he goes, then turns his back to it
    } else {
        goal = face + L.s * 3.1415927f * smooth((L.t - t3 - 0.15f) / 0.6f);
        L.phi = L.phi0 + (L.phiEnd - L.phi0) * smooth((L.t - t2) / LIFTT);
        L.bend = L.t < t3 ? smooth((L.t - t1) / BENDT) : 1 - smooth((L.t - t3) / 0.4f);
        L.at = { L.s * (LiftStandAt(L) + 0.14f * smooth((L.t - t3) / 0.5f)), 0, HIPS_Z };
    }
    L.yaw += clampf(wrap(goal - L.yaw), -7.5f * dt, 7.5f * dt);
    L.grip = L.t < t3 ? smooth((L.t - t1 - 0.2f) / (BENDT - 0.2f)) : 1 - smooth((L.t - t3) / 0.25f);
    L.weight = fminf(smooth(L.t / 0.2f), 1 - smooth((L.t - t4 + 0.3f) / 0.3f));
    L.done = L.t >= t4;
    // the feet: planted; the one furthest behind steps
    V v = (L.at - was) * (1.f / fmaxf(dt, 1e-3f));
    const float g = L.t < t1 ? L.gait * fminf(1.f, len(v) / 1.2f) : 0.f, wide = 0.15f - 0.05f * g, lead = 0.16f + 0.05f * g;
    for (int i = 0; i < 2; i++) {
        float ahead = L.t > t1 ? (i ? 0.10f : -0.08f) : 0.f;                    // braced: one foot behind the other
        V want = L.at + Turned(L.yaw, V{ i ? -wide : wide, 0, ahead }) + v * lead;
        if (L.step[i] < 1.f) {
            L.step[i] = fminf(1.f, L.step[i] + dt / (0.27f + 0.13f * g));
            L.foot[i] = mix(L.from[i], want, smooth(L.step[i])); L.foot[i].y = (0.09f + 0.03f * g) * sinf(L.step[i] * 3.14159f);
        } else {
            L.foot[i].y = 0;
            V o = L.at + Turned(L.yaw, V{ i ? wide : -wide, 0, -ahead }) + v * lead;
            float mine = len(V{ want.x - L.foot[i].x, 0, want.z - L.foot[i].z }), other = len(V{ o.x - L.foot[1 - i].x, 0, o.z - L.foot[1 - i].z });
            if (mine > 0.13f && L.step[1 - i] >= 1.f && (mine >= other || i == 1)) { L.from[i] = L.foot[i]; L.step[i] = 0.f; }
        }
        V rel = Turned(-L.yaw, L.foot[i] - L.at);
        L.swing[i] += (-rel.z * g - L.swing[i]) * (1 - expf(-14.f * dt));
    }
}
// his pose; ground[2]: height of the ground under each foot over that under Max
inline void LiftPose(const Lift& L, const float* ground, const Q* local, const V* pos, Out& o) {
    memset(&o, 0, sizeof o);
    Q gl[BONES]; V gp[BONES];
    const V X{ 1, 0, 0 }, Y{ 0, 1, 0 }, Z{ 0, 0, 1 };
    auto in = [&](V b) { return Turned(-L.yaw, b - L.at); };                    // B -> his model space
    auto set = [&](int b, Q model, Q parent) { o.q[b] = normq(conj(parent) * model); o.set[b] = true; gl[b] = model; };
    auto pitch = [&](float a) { return axis(X, -a); };
    const float b = LiftDown(L), e = L.bend, side = L.s;                          // the bar is on his left when he looks to the bike's right
    V hips = in(LiftHips(L)); hips = mix(V{ 0, hips.y - 0.035f * fminf(1.f, (fabsf(L.swing[0]) + fabsf(L.swing[1])) * 2.f), 0.02f }, hips, e);
    const float stride = L.swing[0] - L.swing[1], go = fminf(1.f, fabsf(stride) * 3.f);     // walking: arms and shoulders against the legs
    o.hips = hips;
    Q root{ 0, 0, 0, 1 }, pelvis = axis(Y, 0.14f * stride) * pitch(0.03f + 0.30f * b + 0.12f * e);
    set(UPPERHIPS, pelvis, root); gp[UPPERHIPS] = hips; set(LOWERHIPS, pelvis, root);
    const struct { int b; float a; } S[5] = { { SPINE, 0.03f + 0.45f * b + 0.10f * e }, { SPINE1, 0.02f + 0.52f * b + 0.08f * e }, { SPINE2, 0.10f + 0.55f * b + 0.05f * e }, { NECK, 0.15f + 0.30f * b }, { HEAD, 0.12f + 0.12f * b } };
    Q p = pelvis; V at = hips;
    for (auto& k : S) { at = at + rot(p, pos[k.b]); { float lean = -side * (k.b == HEAD ? 0.10f : k.b == NECK ? 0.25f : k.b == SPINE ? 0.20f : 0.36f) * (0.35f * e + 0.65f * b); set(k.b, axis(Y, side * (k.b >= NECK ? 0.55f : 0.22f) * e - (k.b >= NECK ? 0.f : 0.16f) * stride) * axis(Z, -lean) * pitch(k.a + 0.05f * go), p); } gp[k.b] = at; p = gl[k.b]; }
    for (int i = 0; i < 2; i++) {
        const Arm& A = ARM[i]; const float m = i ? -1.f : 1.f;
        int cl = i ? L_SHOULDER : R_SHOULDER;
        Q clav = gl[SPINE2] * local[cl];
        V sh = gp[SPINE2] + rot(gl[SPINE2], pos[cl]) + rot(clav, pos[A.arm]);
        bool bar = -side * m > 0;                                                // which hand is at the front
        V hold = in(bar ? LiftPoint(L, 0.22f - 0.12f * b, 1.11f, -0.27f) : LiftPoint(L, 0.13f - 0.15f * b, 0.86f, 0.40f));
        const float arm = 0.75f * L.swing[1 - i];                                // it swings with the other side's leg
        V rest = sh + V{ m * 0.07f, -0.50f + 0.35f * fabsf(arm) + 0.03f * go, -0.06f - arm };
        V hz = X, f0 = norm(mix(V{ m * -0.05f, -1.f, -0.15f }, V{ m * 0.35f, -1.f, 0.55f }, L.grip)), hy = norm(f0 - hz * dot(f0, hz));
        V hx = cross(hy, hz);                                                    // a right hand's axes: x to the palm's side
        if (i) hx = hx * 1.f;
        V wrist = mix(rest, hold - hx * 0.03f - hy * 0.075f, L.grip);
        V pole{ m * 0.8f, -0.1f, 0.6f };
        V w = wrist, el = Bend(sh, w, 0.2690f, 0.2550f, pole);
        V du = norm(el - sh), df = norm(w - el), n = norm(cross(du, df)) * (i ? 1.f : -1.f);
        auto bone = [&](V d, V hinge, float off) { V y = i ? d * -1.f : d, x = i ? hinge * -1.f : hinge; return frame(x, y, cross(x, y)) * axis(X, off); };
        Q qa = bone(du, n, 0.0856f), qf = bone(df, n, 0.0786f), qh = i ? frame(hx * -1.f, hy * -1.f, hz) : frame(hx, hy, hz);
        set(cl, clav, gl[SPINE2]); set(A.arm, qa, clav); set(A.fore, qf, qa); set(A.hand, qh, qf);
        Q h = o.q[A.hand]; float tw = wrap(2 * atan2f(h.y, h.w));
        auto roll = [&](int c, float r) { o.q[c] = axis(Y, r); o.set[c] = true; };
        roll(A.fore_roll, tw * 0.8f); roll(A.df1, tw * 0.27f); roll(A.df2, tw * 0.27f); roll(A.arm_roll, 0); roll(A.arm_df1, 0); roll(A.arm_df2, 0);
        for (int k = A.finger0; k <= A.finger1; k++) { o.q[k] = slerp(local[k], FINGERS[i][k - A.finger0], 0.3f + 0.6f * L.grip); o.set[k] = true; }
    }
    for (int i = 0; i < 2; i++) {
        const Leg& G = LEG[i]; const float m = i ? -1.f : 1.f;
        V hip = hips + rot(pelvis, pos[G.up]), f = in(L.foot[i]);
        float yaw = 0.18f * m, pt = 0.f, air = L.step[i] < 1.f ? sinf(L.step[i] * 3.14159f) : 0.f;
        pt = 0.25f * air + clampf((-L.swing[i] - 0.10f) * 1.6f, 0.f, 0.5f) - (L.step[i] > 0.6f && L.step[i] < 1.f ? 0.35f * (L.step[i] - 0.6f) * go : 0.f);   // off the toes, down on the heel
        V down{ 0, -1, 0 }, fwd{ sinf(yaw), 0, -cosf(yaw) }, toe = fwd * cosf(pt) + down * sinf(pt), fy = down * cosf(pt) - fwd * sinf(pt), fz = toe * -1.f, fx = cross(fy, fz);
        V ankle = V{ f.x, f.y + ground[i], f.z } + fwd * 0.15f - toe * 0.15f - fy * 0.112f;
        V kn = Bend(hip, ankle, 0.4775f, 0.4190f, V{ m * (0.10f + 0.35f * b), 0.1f, -1.f });
        V du = norm(kn - hip), dl = norm(ankle - kn), n = cross(du, dl);
        if (len(n) < 0.05f) n = cross(du, V{ 0, 0, -1 }) * -1.f;
        n = norm(n) * (n.x < 0 ? 1.f : -1.f);
        auto bone = [&](V d) { V x = norm(n - d * dot(n, d)); V y = i ? d * -1.f : d; return frame(x, y, cross(x, y)); };
        Q qu = bone(du), ql = bone(dl), qf = i ? frame(fx, fy * -1.f, fz * -1.f) : frame(fx, fy, fz);
        set(G.up, qu, pelvis); set(G.leg, ql, qu); set(G.foot, qf, ql);
        LegSkin(o, i);
    }
}

}  // namespace rider
