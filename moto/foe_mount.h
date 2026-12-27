// Two enemies get off their motorcycle and on it again (backlog 66; the movements: mount_pose.h). Included by moto.h.
// For the game both sit where a car's driver sits. It takes the rider out to the right after a second (state 2F27287F, as Max) and the one behind half a second later through the
// windscreen, onto the "bonnet"; nobody holds the bike and it falls. Here: the one behind first, to the side away from the stand, then the rider to the stand's side; the bike is held
// upright, leant on its stand and stays there. Getting on (99C561EF from the right, 4C215C7B from the left, about 1.9 s): the rider's own movement, a lying bike is lifted with it.
// The game thread runs the time (FoeMoves), h_CharUpdateIK of each of them draws his pose (FoeMovePose).
static const uint32_t GETS_OFF = 0x2F27287F, GETS_ON_LEFT = 0x4C215C7B, GETS_ON_RIGHT = 0x99C561EF, OUT_IN_FRONT = 0x2E7A3C25, ON_BONNET = 0x38BD298B, OFF_BONNET = 0x562EF102, DEAD = 0x6F6357CE, DIES_SEATED = 0x15B95A64;
static const float RIDER_WAITS = 0.25f;                    // s: until the leg of the one behind is up; the game lets the rider go 1.5 s after the start, his own leg has to be nearly down by then

// The one behind has no way back in the game: his place (interaction_context.boarding_source) has no entrance from the ground. Our bike has one (entry.pillion, build_moto_enemy.py), kind 14,
// which the enemies' AI looks for besides the driver's (5): it walks him there. Then he is put on his place as at his birth (CCharacter::PostInit): interaction.teleport.boarder4, taken from there.
static const uintptr_t DO_INTERACTION[2] = { 0x1403B2830, 0x141FA7B30 };      // CInteraction::DoInteraction, as BUILDS
static const uint32_t PLACE_BEHIND = 0xE886ACB9;           // interaction.teleport.boarder4
static bool (*o_DoInteraction)(uint8_t* interaction, uint8_t* user);      // user: character + 0x2810; its +8 the character, +0x10 the graph he is in
struct Place { uint8_t* volatile ch; uint8_t* interaction; }; static Place g_places[16]; static volatile LONG g_placeN;
static bool h_DoInteraction(uint8_t* interaction, uint8_t* user) {
    __try { if (user && *(const uint32_t*)(interaction + 0x20) == PLACE_BEHIND) { Place& p = g_places[InterlockedIncrement(&g_placeN) & 15]; p.ch = nullptr; p.interaction = interaction; p.ch = *(uint8_t**)(user + 8); } } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return o_DoInteraction(interaction, user);
}
static bool FoeBehind(const uint8_t* ch, const uint8_t* car) {      // on his way to the place behind, not to the driver's
    const uint8_t* graph = *(uint8_t* const*)(ch + 0x2820); return graph && graph != *(uint8_t* const*)(car + 0x390);
}

struct Boards { uint8_t* volatile ch; uint8_t* car; uint32_t state; volatile ULONGLONG at; };              // hook -> game thread: he begins to get on this one
static Boards g_boards[8];

static bool FoeMovePose(uint8_t* ch, Foe& f, int k) {      // false: no movement of his
    FoeMove& M = f.mv[k]; if (!M.on || M.who != ch) return false;
    M.seen = GetTickCount64();
    const float dt = SatStep(M.clock), w = M.w; const rider::Mount mo = M.m; const bool waits = M.wait > 0.f;
    uint8_t** pose; rider::Q q[rider::BONES] = {}; rider::V p[rider::BONES] = {}; rider::Out o, om; float* local = FoeRead(ch, pose, q, p); if (!local) return true;
    // While the game still has him in "gets off" he is put beside the bike every step (PlaceAt). From then on it walks him itself: put back every step he trembled (Pablo, 2026-12-27).
    // So he is let go, and what is left of the movement goes along with him: drawn from where he was last put.
    const float* c = (const float*)(f.car + 0x208); const float* mm = (const float*)(ch + 0x1D8);
    if (!k && M.m.off && !M.free && M.real > 1.4f && StateOf(ch, 0) != GETS_OFF) M.free = true;
    if (M.placed) { const float x = mm[12] - M.put[0], z = mm[14] - M.put[2], l = sqrtf(x * x + z * z); if (!M.free && l > M.slip) M.slip = l; }
    if (!M.free) memcpy(M.at, mm, 64); else mm = M.at;
    const float d[3] = { mm[12] - c[12], mm[13] - c[13], mm[14] - c[14] };
    rider::In in = f.in; in.dt = fmaxf(dt, 0.001f); in.pillion = k == 1; in.speed = in.gas = in.brake = in.accel = in.rise = in.spin = in.turn = 0.f; in.air = false;
    rider::Pose(in, M.st, q, p, o); o.hips = o.hips + rider::V{ 0, 0.863f, 0.422f };                       // in the saddle, in the bike's frame
    auto to = [&](rider::Out& x, const float* a, const float* b, const float* e) {                          // from the frame a b e into the one of where the game has him
        auto in3 = [&](const float* v) { return rider::V{ Dot(v, a), Dot(v, b), Dot(v, e) }; };
        rider::MountTo(x, rider::frame(in3(mm), in3(mm + 4), in3(mm + 8)), in3(d));
    };
    to(o, c, c + 4, c + 8);
    if (waits) om = o;
    else {
        const float lean = atan2f(c[1], c[5]); float gx[3], gy[3];
        for (int i = 0; i < 3; i++) { gx[i] = c[i] * cosf(lean) - c[4 + i] * sinf(lean); gy[i] = c[4 + i] * cosf(lean) + c[i] * sinf(lean); }
        rider::MountPose(mo, lean, M.ground, q, p, om); to(om, gx, gy, c + 8);
        auto blend = [](rider::Out& a, const rider::Out& b, float x) {                                       // x 1 = all of a
            for (int i = 0; i < rider::BONES; i++) if (a.set[i] && b.set[i]) a.q[i] = rider::slerp(b.q[i], a.q[i], x);
            a.hips = rider::mix(b.hips, a.hips, x); for (int i = 0; i < 2; i++) a.seat[i] = rider::mix(b.seat[i], a.seat[i], x);
        };
        if (mo.off && mo.t < 0.3f) blend(om, o, rider::smooth(mo.t / 0.3f));
        if (!mo.off) {
            if (M.quit <= 0.f) { M.st = rider::State(); if (!k) { const int s = rider::MountMirror(mo) ? 1 : 0; M.st.last = s; M.st.foot[s] = M.st.want[s] = 1.f; } }
            else blend(om, o, 1.f - rider::smooth(M.quit));
        }
    }
    if (!FoeWrite(pose, local, q, p, om, rider::smooth(w))) M.st = rider::State();
    return true;
}
// every enemy, from his own hook: does he begin to get on one of the motorcycles?
static void FoeBoards(uint8_t* ch) {
    const float* q = (const float*)(ch + 0x1D8); uint8_t* car = nullptr; float bd = 6.25f;
    for (auto& s : g_seen) if (s.is == 1 && s.car) { const float* m = (const float*)(s.car + 0x208); const float d[3] = { q[12] - m[12], q[13] - m[13], q[14] - m[14] }, l = Dot(d, d); if (l < bd) { bd = l; car = s.car; } }
    if (!car) return;
    const uint32_t s0 = StateOf(ch, 0); if (s0 != GETS_ON_LEFT && s0 != GETS_ON_RIGHT) return;
    for (auto& b : g_boards) if (b.ch == ch) { b.at = GetTickCount64(); return; }
    for (auto& b : g_boards) if (!InterlockedCompareExchangePointer((void* volatile*)&b.ch, ch, nullptr)) { b.car = car; b.state = s0; b.at = GetTickCount64(); return; }
}

// ---- the game thread
static bool FoeInVehicle(const uint8_t* who) { return (who[0x430] & 0x18) != 0; }
static void FoeBegin(Foe& f, int k, uint8_t* who, const rider::Mount& m, float wait) {
    FoeMove& M = f.mv[k]; M.on = false; M.m = m; M.who = who; M.wait = wait; M.real = M.quit = 0.f; M.w = m.off ? 1.f : 0.f; M.clock = {}; M.ground[0] = M.ground[1] = 0.f; M.free = M.placed = false; M.slip = 0.f; M.seen = GetTickCount64();
    M.st = m.off ? (k ? f.pillion.st : f.sat.st) : rider::State(); M.state = 0; M.on = true;
}
static void FoeOff(Foe& f, Seen& s) {
    const float* c = (const float*)(f.car + 0x208); uint8_t* two = f.second && f.pillion.weight > 0.5f && f.leap.t <= 0.f && !f.leap.air && !f.leap.goes ? f.second : nullptr;
    rider::Mount a; a.off = true; a.s = LeftFree(c) ? -1.f : 1.f;
    rider::Mount b = a; b.pillion = true; b.s = -a.s;
    if (two) FoeBegin(f, 1, two, b, 0.f);
    FoeBegin(f, 0, f.who, a, two ? RIDER_WAITS : 0.f);
    f.holds = true; f.set = false; f.held = 0.f; f.lifted = false; s.foe = true; s.parked = false;
    Say("motorcycle: enemy %p gets off %p to the %s%s", f.who, f.car, a.s < 0 ? "left" : "right", two ? ", the one behind first, to the other side" : "");
}
static void FoeOn(uint8_t* ch, uint8_t* car) {
    Seen* s = Of(car); if (!s) return; Foe* f = nullptr; const bool ridden = g_enemys && g_enemys(car), behind = s->place && FoeBehind(ch, car);
    for (auto& x : g_foes) if (x.car == car && (x.who || x.Busy())) f = &x;
    if (f) for (auto& m : f->mv) if (m.on && m.who == ch) return;
    if (!f) { for (auto& x : g_foes) if (!x.who && !x.Busy()) { f = &x; break; } if (!f) return; *f = {}; f->car = car; f->vel[0] = 1e9f; }
    const int k = behind || ridden || (f->mv[0].on && !f->mv[0].m.off) ? 1 : 0;
    const float* c = (const float*)(car + 0x208); const float* mm = (const float*)(ch + 0x1D8); const float d[3] = { mm[12] - c[12], mm[13] - c[13], mm[14] - c[14] }, lean = atan2f(c[1], c[5]); float gx[3];
    for (int i = 0; i < 3; i++) gx[i] = c[i] * cosf(lean) - c[4 + i] * sinf(lean);
    const float x = Dot(d, gx), z = Dot(d, c + 8), top = lean > 0 ? -1.f : 1.f; const bool lies = !k && c[5] < 0.75f;
    rider::Mount m; m.pillion = k == 1; m.s = x > 0.f ? 1.f : -1.f;
    if (lies) { m.lift = x * top > 0.45f ? 1 : 2; m.s = m.lift == 1 ? top : -top; m.lean0 = lean; }
    rider::MountStart(m, x, z, atan2f(-Dot(mm + 8, gx), Dot(mm + 8, c + 8)));
    f->in = rider::In(); f->in.up[0] = 0.f; f->in.up[1] = 1.f; f->in.up[2] = 0.f; f->in.ground[0] = f->in.ground[1] = -0.863f; f->in.first = true;
    if (!k) { f->who = ch; f->on = false; f->sat = {}; if (!f->mv[1].on) { f->second = nullptr; f->pillion = {}; } f->leap = {}; f->gone = 0.f; } else { f->second = ch; f->pillion = {}; f->leap = {}; }
    FoeBegin(*f, k, ch, m, 0.f);
    if (behind) {
        const bool done = o_DoInteraction(s->place, ch + 0x2810); f->mv[1].w = 1.f;
        Say("motorcycle: enemy %p put on the place behind: %d, in %08X", ch, done, StateOf(ch, 0));
    }
    if (k && !f->holds) { f->holds = true; f->set = false; f->held = 0.f; f->lifted = false; s->foe = true; s->parked = false; }
    if (!k) {
        f->holds = true; f->set = false; f->held = 0.f; f->lifted = lies; s->foe = true; s->parked = false;
        if (lies) { const float g0 = GroundY(c[12], c[13] + 1.f, c[14]); f->low = g0 + 0.02f; f->up0 = c[13] - f->low - rider::MountRise(lean); f->lean0 = fmaxf(fabsf(lean), 0.1f); }
    }
    Say("motorcycle: enemy %p gets on %p from the %s%s; from %.2f %.2f, %d steps", ch, car, m.s > 0 ? "right" : "left", k ? ", behind the rider" : lies ? ", lifting it" : "", x, z, m.steps);
}
// the bike while they move: upright, then on its stand; or up from there. As Stand() does for Max's
static void FoeHold(Foe& f, Seen& s, float dt) {
    float m[16]; memcpy(m, f.car + 0x208, 64); uint8_t* ch = s.chassis; if (*(uint8_t**)(f.car + 0x1648) != ch) return;
    float* w = (float*)(*(uint8_t**)(ch + 8) + 0xF0); float* v = w - 4; const float sp = sqrtf(Dot(v, v)), nl = fmaxf(sqrtf(m[8] * m[8] + m[10] * m[10]), 1e-3f), nose[2] = { -m[8] / nl, -m[10] / nl }, roll = atan2f(m[1], m[5]);
    const auto lets = [&](const char* why) { f.holds = false; s.foe = false; Say("motorcycle: %p let go: %s", f.car, why); };
    const bool on = f.mv[0].on && !f.mv[0].m.off, off = f.mv[0].on && f.mv[0].m.off;
    const bool two = f.mv[1].on && !f.mv[1].m.off && f.mv[1].quit <= 0.f, ridden = g_enemys && g_enemys(f.car);      // two: the one behind is getting on, the rider waits for him
    if (!two && on && f.mv[0].quit > 0.f) return lets("he rides it");
    if (!two && !f.mv[0].on && ridden) return lets("it is ridden");
    f.held += dt;
    const float want = f.mv[0].on ? f.mv[0].wait > 0.f ? 0.f : rider::MountLean(f.mv[0].m) : two && ridden ? 0.f : LEAN_STAND, g0 = GroundY(m[12], m[13] + 1.f, m[14]);
    if (!f.set) {
        if (f.lifted || (sp < 0.5f && m[13] - g0 < 0.3f && m[5] > 0.75f)) {
            f.set = true; memcpy(f.keep, m + 12, 12); f.back[0] = -nose[0]; f.back[1] = -nose[1]; f.leans = roll;
            f.stay = Clamp(atanf((GroundY(m[12] + nose[0] * 0.7f, m[13] + 1.5f, m[14] + nose[1] * 0.7f) - GroundY(m[12] - nose[0] * 0.7f, m[13] + 1.5f, m[14] - nose[1] * 0.7f)) / 1.4f), -0.6f, 0.6f);
        } else if (f.held > 2.5f) return lets("it does not stand still");
        else { const float k = expf(-5.f * dt); v[0] *= k; v[2] *= k; TurnTo(w, m, nose[0], nose[1], 0.f, want, 8.f, 3.f, 150.f * dt); return; }
    }
    const float away = sqrtf((m[12] - f.keep[0]) * (m[12] - f.keep[0]) + (m[14] - f.keep[2]) * (m[14] - f.keep[2]));
    if (away > 0.4f && !f.lifted) return lets("pushed away");
    const float rate = f.lifted ? 12.f : 3.5f; f.leans += Clamp(want - f.leans, -rate * dt, rate * dt);
    if (f.lifted) f.keep[1] = f.low + rider::MountRise(f.leans) + f.up0 * fminf(1.f, fabsf(f.leans) / f.lean0);
    const float rt[3] = { f.back[1], 0, -f.back[0] }, cs = cosf(f.stay), sn = sinf(f.stay), b3[3] = { f.back[0] * cs, -sn, f.back[1] * cs }; float u[3]; Cross(b3, rt, u);
    Mat4 cm = {}; cm.m[15] = 1.f; static const float still[3] = {};
    for (int i = 0; i < 3; i++) { cm.m[i] = rt[i] * cosf(f.leans) + u[i] * sinf(f.leans); cm.m[4 + i] = u[i] * cosf(f.leans) - rt[i] * sinf(f.leans); cm.m[8 + i] = b3[i]; }
    memcpy(cm.m + 12, f.keep, 12); SetCar(cm, still, still, f.car);
    if (!on && !off && !f.mv[1].on && !ridden && fabsf(want - f.leans) < 0.02f) { s.parked = s.known = true; s.at = cm; lets("on its stand"); }
}
static void FoeMoveTime(Foe& f, int k, float dt) {
    FoeMove& M = f.mv[k]; if (!M.on) return; uint8_t* who = M.who; const char* name = k ? "the one behind" : "the rider";
    if (GetTickCount64() - M.seen > 250) { M.on = false; Say("motorcycle: %s %p is gone", name, who); return; }                 // not drawn any more: who may not exist
    const uint32_t s0 = StateOf(who, 0); const bool in = FoeInVehicle(who); const rider::Seq& K = rider::MountSeq(M.m);
    if (s0 != M.state) { if (g_nearLog) Say("moves: %s %p in %08X, %s, %.2f s, t %.2f", name, who, s0, in ? "seated" : "free", M.real, M.m.t); M.state = s0; }
    if (s0 == DEAD || s0 == FALL_STATE || s0 == DIES_SEATED) { M.on = false; Say("motorcycle: %s %p falls", name, who); return; }
    if (M.m.off && M.real > 0.1f && M.real < 1.4f && (k ? s0 != SITS && s0 != OUT_IN_FRONT && s0 != ON_BONNET && s0 != OFF_BONNET : s0 != GETS_OFF)) {      // hit, harpooned, grabbed: the game has him
        M.on = false; if (k) { f.pillion = {}; f.second = nullptr; } else f.sat = {}; Say("motorcycle: %s %p is stopped getting off (%08X)", name, who, s0); return;
    }
    const FoeMove& R = f.mv[0]; const bool rides = g_enemys && g_enemys(f.car) && !(R.on && R.quit <= 0.f);      // the rider sits
    const bool first = k && !M.m.off && !rides && M.real < 6.f && M.m.t >= fminf(0.f, M.m.t0);                 // the one behind stands and waits for him
    M.real += dt; if (M.wait > 0.f) M.wait -= dt; else if (!first || M.m.t < 0.f) M.m.t += dt * rider::MOUNT_PACE;
    if (first && M.m.t > 0.f) M.m.t = 0.f;
    const bool climbs = k && M.m.off && M.real < 4.f && (in || s0 == OUT_IN_FRONT || s0 == ON_BONNET || s0 == OFF_BONNET);        // for the game he still climbs down from the bonnet, crouching: he stands beside the bike until that is over
    if (climbs) M.m.t = fminf(M.m.t, K.T - 0.4f);
    if (M.m.off) {
        M.w = fminf(1.f, (K.T - M.m.t) / 0.4f);
        if (M.w <= 0.f) { M.on = false; if (k) { f.pillion = {}; f.second = nullptr; } else f.sat = {}; Say("motorcycle: %s %p stands beside it; the game moved him up to %.3f m a step against us", name, who, M.slip); return; }
    } else {
        const bool good = in || s0 == GETS_ON_LEFT || s0 == GETS_ON_RIGHT;
        if (!good) { M.w -= dt / 0.25f; if (M.w <= 0.f) { M.on = false; Say("motorcycle: %s %p does not get on (%08X)", name, who, s0); return; } }
        else M.w = fminf(1.f, M.w + dt / 0.15f);
        if (M.quit > 0.f || (in && M.m.t > (k ? K.T - 0.3f : K.seat))) M.quit += dt / 0.3f;
        if (M.quit >= 1.f) {
            Sat& to = k ? f.pillion : f.sat; to.st = M.st; to.weight = 1.f; to.last = {}; M.on = false; if (!k) f.on = true;
            if (Seen* s = Of(f.car)) if (g_enemys && g_enemys(f.car)) s->enemys = true;
            Say("motorcycle: %s %p sits", name, who); return;
        }
    }
    // the ground under each foot, in the bike's upright frame
    const float* c = (const float*)(f.car + 0x208); const float lean = atan2f(c[1], c[5]); float gx[3], gy1 = c[5] * cosf(lean) + c[1] * sinf(lean);
    for (int i = 0; i < 3; i++) gx[i] = c[i] * cosf(lean) - c[4 + i] * sinf(lean);
    for (int i = 0; i < 2; i++) {
        const rider::V a = rider::MountFoot(M.m, i, lean); float at[3]; for (int j = 0; j < 3; j++) at[j] = c[12 + j] + a.x * gx[j] + a.z * c[8 + j];
        const float g = GroundY(at[0], at[1] + 1.f, at[2]) - at[1]; M.ground[i] = fabsf(g) < 1.f ? rider::clampf(g * gy1, -0.45f, 0.45f) : 0.f;
    }
    // where he is for the game: beside the bike, not where a car's door would have him
    if (M.m.off && !in && (k ? climbs || M.m.t < K.seat + 0.2f : !M.free && s0 == GETS_OFF)) {
        float to; const rider::V r = rider::MountRoot(M.m, M.real, to); PlaceAt(who, f.car, r.x, r.y, r.z, to); memcpy(M.put, who + 0x208, 12); M.placed = true;
    } else M.placed = false;
}
static void FoeMoves(float dt) {
    for (auto& b : g_boards) if (uint8_t* ch = b.ch) {
        if (b.car) { uint8_t* car = b.car; b.car = nullptr; if (GetTickCount64() - b.at < 200) FoeOn(ch, car); }
        if (GetTickCount64() - b.at > 300) b.ch = nullptr;
    }
    for (auto& f : g_foes) {
        if (!f.car) continue;
        Seen* s = Of(f.car); if (!s || s->is != 1) { if (f.Busy()) Say("motorcycle: %p is gone with them", f.car); f = {}; continue; }
        const ULONGLONG now = GetTickCount64();
        if (f.who && !f.on && !f.mv[0].on && !f.holds && f.gone < 0.3f && f.sat.weight > 0.f && now - f.drawn < 250 && StateOf(f.who, 0) == GETS_OFF) {
            const float* c = (const float*)(f.car + 0x208); const float* v = (const float*)(*(uint8_t**)(s->chassis + 8) + 0xE0);
            if (c[5] > 0.7f && Dot(v, v) < 25.f) FoeOff(f, *s);
        }
        if (!s->place && f.second) for (auto& p : g_places) if (p.ch == f.second) { s->place = p.interaction; Say("motorcycle: the place behind the rider of %p is %p", f.car, p.interaction); break; }
        for (int k = 0; k < 2; k++) FoeMoveTime(f, k, dt);
        if (f.holds) FoeHold(f, *s, dt);
    }
}
