// The one behind the rider gets ready to jump onto a car beside the bike, and jumps (Pablo, 2026-12-26): from his seat he stands up on the foot peg
// on the car's side, brings the other leg up onto the seat, turns square to the car, one hand still where it was (the tail), and pushes off with the
// leg on the seat. The game's own movements are a car's: out through the window, beside and behind the bike.
// Computed like mount_pose.h (include that first). Frame B: the bike's own, x right, y up from the tyres' level, z back. Written for a car on the right;
// on the left it is the mirror image. t: 0 seated .. READY waiting .. JUMP_T in the air. It can stop at READY and run backwards (he sits down again).
#pragma once

namespace rider {

static const float JUMP_READY = 0.95f, JUMP_T = 1.30f;      // seconds
struct JumpSeq { Track hx, hy, hz, pp, pr, py, tp, tr, ty, look, nod, hold, reach, nyaw, npitch, nfree, fx, fy, fz, fyaw, fpitch, ffree, fknee, nx, ny, nz; };
#ifndef JUMP_SEQ
#define JUMP_SEQ static const JumpSeq
#endif
// near = the limbs on the car's side, far = the others. fknee: where the far knee points, yaw: ahead while the foot passes behind him, no other way round without a jerk. hold: the near hand on the tail; reach: the far arm out for balance; n, f: near, far foot (the sole under the ankle)
JUMP_SEQ JUMP = {
    /* hx */ { 0, { { .08f, .44f, -0.05f }, { .36f, .80f, -0.034f }, { .95f, 1.30f, 0.73f } } },
    /* hy */ { .995f, { { .08f, .46f, 1.147f }, { .44f, .85f, 1.246f }, { .95f, 1.30f, 1.62f } } },
    /* hz */ { .687f, { { .10f, .55f, 0.75f }, { .95f, 1.30f, 0.68f } } },
    /* pp */ { -.05f, { { .08f, .45f, 0.05f }, { .55f, .92f, 0.17f }, { .95f, 1.25f, .25f } } },
    /* pr */ { 0, { { .15f, .60f, 0.4f }, { .95f, 1.25f, 0.2f } } },
    /* py */ { 0, { { .12f, .85f, 1.30f }, { .95f, 1.25f, 1.5708f } } },
    /* tp */ { .05f, { { .06f, .42f, 0.59f }, { .46f, .88f, 0.47f }, { .95f, 1.28f, .40f } } },
    /* tr */ { 0, { { .15f, .60f, 0.649f }, { .60f, .92f, 0.747f }, { .95f, 1.25f, 0 } } },
    /* ty */ { 0, { { .10f, .80f, 1.20f }, { .95f, 1.25f, 1.5708f } } },
    /* look */ { 0, { { 0, .22f, .7f }, { .35f, .85f, .30f }, { .95f, 1.20f, 0 } } },
    /* nod */ { 0, { { .30f, .80f, -.35f }, { .95f, 1.25f, -.10f } } },
    /* hold */ { 1, { { .97f, 1.28f, 0 } } },
    /* reach */ { 0, { { .12f, .66f, .75f }, { .95f, 1.25f, 1 } } },
    /* nyaw */ { .1f, { { .15f, .70f, .85f }, { 1.02f, 1.28f, 1.5708f } } },
    /* npitch */ { .1f, { { .15f, .55f, .30f }, { .60f, .90f, .15f } } },
    /* nfree */ { 0, { { 1.04f, 1.22f, 1 } } },
    /* fx */ { -.215f, { { .20f, .42f, -0.472f }, { .38f, .74f, -0.048f }, { 1.20f, 1.30f, .14f } } },
    /* fy */ { .400f, { { .16f, .50f, 0.92f }, { .56f, .76f, .912f }, { 1.20f, 1.30f, 1.0f } } },
    /* fz */ { .500f, { { .16f, .55f, 0.55f } } },
    /* fyaw */ { -.1f, { { .25f, .80f, 1.25f } } },
    /* fpitch */ { .1f, { { .18f, .40f, .55f }, { .55f, .82f, .05f }, { .98f, 1.25f, .75f } } },
    /* ffree */ { 0, { { .20f, .36f, .6f }, { .55f, .78f, 0 }, { 1.22f, 1.30f, .5f } } },
    /* fknee */ { 0, { { .15f, .50f, 0.651f }, { .42f, .86f, 1.515f } } },
    /* nx */ { .215f, { { 1.02f, 1.30f, .85f } } },
    /* ny */ { .400f, { { 1.02f, 1.30f, 1.02f } } },
    /* nz */ { .500f, { { 1.02f, 1.30f, .72f } } } };

// miss (tests, 30 numbers): how far the near hand, the near foot, the far foot are from their places, then hip knee ankle of the near and the far leg, the near arm. o: model space of someone whose origin is B's and who faces ahead
inline void JumpPose(float t, bool left, const Q* local, const V* pos, Out& o, float* miss = nullptr) {
    memset(&o, 0, sizeof o);
    Q gl[BONES]; V gp[BONES]; const V X{ 1, 0, 0 }, Y{ 0, 1, 0 }, Z{ 0, 0, 1 }; const float sg = left ? -1.f : 1.f; const JumpSeq& K = JUMP;
    auto set = [&](int b, Q model, Q parent) { o.q[b] = normq(conj(parent) * model); o.set[b] = true; gl[b] = model; };
    auto body = [&](float pitch, float roll, float yaw) { return axis(Y, -yaw) * (axis(Z, -roll) * axis(X, -pitch)); };
    const V hips{ sg * At(K.hx, t), At(K.hy, t), At(K.hz, t) }; o.hips = hips;
    const float PP = At(K.pp, t), PR = sg * At(K.pr, t), PY = sg * At(K.py, t), TP = At(K.tp, t), TR = sg * At(K.tr, t), TY = sg * At(K.ty, t), look = sg * At(K.look, t), nod = At(K.nod, t);
    const Q root{ 0, 0, 0, 1 }, pelvis = body(PP, PR, PY);
    set(UPPERHIPS, pelvis, root); set(LOWERHIPS, pelvis, root); gp[UPPERHIPS] = hips;
    const struct { int b; float w, pitch, more; } S[5] = { { SPINE, 0.40f, 1.f, 0.02f }, { SPINE1, 0.75f, 1.f, 0.04f }, { SPINE2, 1.f, 1.f, 0.12f }, { NECK, 1.f, 0.70f, 0.f }, { HEAD, 1.f, 0.40f, 0.f } };
    Q p = pelvis; V at = hips;
    for (auto& a : S) {
        at = at + rot(p, pos[a.b]);
        const float level = a.b == HEAD ? 0.1f : a.b == NECK ? 0.4f : 1.f, turn = a.b == HEAD ? 1.f : a.b == NECK ? 0.5f : 0.f;
        set(a.b, body((PP + (TP - PP) * a.w) * a.pitch + a.more + nod * turn, (PR + (TR - PR) * a.w) * level, PY + (TY - PY) * a.w + look * turn), p); gp[a.b] = at; p = gl[a.b];
    }
    const V side = rot(axis(Y, -TY), X), ahead = rot(axis(Y, -TY), V{ 0, 0, -1 });
    for (int i = 0; i < 2; i++) {
        const Arm& A = ARM[i]; const float m = i ? -1.f : 1.f; const int cl = i ? L_SHOULDER : R_SHOULDER; const bool near_ = (i == 1) == left;
        const float hold = near_ ? At(K.hold, t) : 1 - smooth(At(K.reach, t) / 0.75f), reach = At(K.reach, t), go = smooth((t - JUMP_READY) / (JUMP_T - JUMP_READY));
        Q clav = gl[SPINE2] * local[cl]; V joint = gp[SPINE2] + rot(gl[SPINE2], pos[cl]);
        const float slid = near_ ? smooth(PY * sg / 1.2f) : 0.f; V grip{ m * mix(0.072f, 0.100f, slid), 0.955f, mix(0.825f, 0.775f, slid) };                                      // as in rider_pose.h: the palm on the tail, the fingers over its edge; it slides a little to his side
        { V to0 = norm(grip - joint), now = norm(rot(clav, pos[A.arm])); V ax = cross(now, to0); const float a = asinf(clampf(len(ax), 0.f, 1.f)); if (a > 1e-3f) clav = axis(norm(ax), fminf(a, 0.55f) * hold) * clav; }      // the shoulder goes with it
        const V sh = joint + rot(clav, pos[A.arm]);
        // the hand on the tail turns with him
        const float tw = near_ ? 0.55f * PY : 0.f; V hy = norm(rot(axis(Y, -tw), V{ m * 0.12f, -0.26f, 0.95f })); V pd{ -m * 0.20f, -1, 0 }; V hx = norm(pd - hy * dot(pd, hy)), hz = cross(hx, hy); if (i) hz = hz * -1.f;
        const Q held = i ? frame(hx * -1.f, hy * -1.f, hz * -1.f) : frame(hx, hy, hz);
        // free: out ahead towards the car, both of them in the jump
        const V out = near_ ? sh + ahead * 0.40f + side * (m * 0.12f) + Y * (0.02f + 0.10f * go) : sh + ahead * mix(0.33f, 0.42f, go) + side * (m * mix(0.22f, 0.10f, go)) + Y * mix(-0.02f, 0.12f, go);
        V fy2 = norm(ahead + Y * 0.45f), fx2 = norm(Y * -1.f + ahead * 0.45f - side * (m * 0.35f)); fx2 = norm(fx2 - fy2 * dot(fx2, fy2)); V fz2 = cross(fx2, fy2); if (i) fz2 = fz2 * -1.f;
        const Q open = i ? frame(fx2 * -1.f, fy2 * -1.f, fz2 * -1.f) : frame(fx2, fy2, fz2);
        const V wrist = mix(out, grip, hold) + side * (m * 0.16f * 4 * hold * (1 - hold)); const Q qh = slerp(open, held, hold);
        const V pole = mix(side * (m * 0.75f) + Y * -0.55f + ahead * -0.35f, near_ ? side * (m * 0.5f) + Y * 0.45f + ahead * -0.9f : V{ m * 0.7f, 0.1f, 0.8f }, hold);
        V w = wrist, el = Bend(sh, w, 0.2690f, 0.2550f, pole); if (miss && near_) { miss[0] = len(w - wrist) * hold; const V d[3] = { sh, el, w }; memcpy(miss + 21, d, 36); }
        V du = norm(el - sh), df = norm(w - el), n = norm(cross(du, df)) * (i ? 1.f : -1.f);
        auto bone = [&](V d, V hinge, float off) { V y = i ? d * -1.f : d, x = i ? hinge * -1.f : hinge; return frame(x, y, cross(x, y)) * axis(X, off); };
        const Q qa = bone(du, n, 0.0856f), qf = bone(df, n, 0.0786f);
        set(cl, clav, gl[SPINE2]); set(A.arm, qa, clav); set(A.fore, qf, qa); set(A.hand, qh, qf);
        const Q h = o.q[A.hand]; const float twist = wrap(2 * atan2f(h.y, h.w)); auto roll = [&](int c, float v) { o.q[c] = axis(Y, v); o.set[c] = true; };
        roll(A.fore_roll, twist * 0.8f); roll(A.df1, twist * 0.27f); roll(A.df2, twist * 0.27f); roll(A.arm_roll, 0); roll(A.arm_df1, 0); roll(A.arm_df2, 0);
        for (int b = A.finger0; b <= A.finger1; b++) { o.q[b] = slerp(FINGERS_OPEN[b - A.finger0], FINGERS[i][b - A.finger0], 0.35f * hold + 0.15f); o.set[b] = true; }
    }
    for (int i = 0; i < 2; i++) {
        const Leg& G = LEG[i]; const float m = i ? -1.f : 1.f; const bool near_ = (i == 1) == left;
        const V hip = hips + rot(pelvis, pos[G.up]), f = near_ ? V{ sg * At(K.nx, t), At(K.ny, t), At(K.nz, t) } : V{ sg * At(K.fx, t), At(K.fy, t), At(K.fz, t) };
        const float yaw = sg * At(near_ ? K.nyaw : K.fyaw, t), pt = At(near_ ? K.npitch : K.fpitch, t), free = At(near_ ? K.nfree : K.ffree, t);
        const V down{ 0, -1, 0 }, fwd{ sinf(yaw), 0, -cosf(yaw) }, toe = fwd * cosf(pt) + down * sinf(pt), fy = down * cosf(pt) - fwd * sinf(pt), fz = toe * -1.f, fx = cross(fy, fz);
        // the near foot stands on the peg with its ball, the far one on the seat with its sole
        const V sole = near_ ? f - fy * 0.112f + fz * 0.085f : f + fwd * 0.06f - toe * 0.06f - fy * 0.112f, goal = mix(sole, f + Y * 0.112f, free); V ankle = goal;
        const V knees = near_ ? rot(axis(Y, -PY), V{ m * 0.30f, 0.25f, -1.f }) : rot(axis(Y, -sg * At(K.fknee, t)), V{ m * 0.10f, 0.35f, -1.f }), seated = V{ m * 0.75f, 0.35f, -1.f }; const V pole = mix(seated, knees, smooth(t / (near_ ? 0.55f : 0.40f)));
        const V kn = Bend(hip, ankle, 0.4775f, 0.4190f, pole); if (miss) { miss[near_ ? 1 : 2] = len(goal - ankle); const V d[3] = { hip, kn, ankle }; memcpy(miss + 3 + (near_ ? 0 : 9), d, 36); }
        const V du = norm(kn - hip), dl = norm(ankle - kn), u = norm(ankle - hip); V kd = kn - hip; kd = kd - u * dot(kd, u); if (len(kd) < 0.02f) kd = pole - u * dot(pole, u);
        const V n = norm(cross(kd, u));                                                // the knee's hinge; from the way it points, as du x dl changes sides in a deep crouch
        auto bone = [&](V d) { V x = norm(n - d * dot(n, d)); V y = i ? d * -1.f : d; return frame(x, y, cross(x, y)); };
        const Q qu = bone(du), ql = bone(dl); Q qf = i ? frame(fx, fy * -1.f, fz * -1.f) : frame(fx, fy, fz);
        if (free > 0) { const V t0 = norm(cross(dl, n)); const float a = 0.45f; const V ft = t0 * cosf(a) + dl * sinf(a), gy = dl * cosf(a) - t0 * sinf(a), gz = ft * -1.f, gx = cross(gy, gz); qf = slerp(qf, i ? frame(gx, gy * -1.f, gz * -1.f) : frame(gx, gy, gz), free); }
        set(G.up, qu, pelvis); set(G.leg, ql, qu); set(G.foot, qf, ql); LegSkin(o, i);
    }
}

}  // namespace rider
