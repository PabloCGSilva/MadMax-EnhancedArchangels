// Max gets on and off the motorcycle, computed like rider_pose.h.
// Measured (2026-12-24): Max 1.85 m, hip joint 1.00 m, crotch about 0.90 m; seat 0.85 m (z 0.3 .. 0.4), its tail 0.93 m (z 0.6 .. 1.0), tank 1.04 m,
// foot pegs 0.28 m.
// The steps (Pablo, ride 10, checked against riding manuals):
//  from the left:  beside the bike - bar - half turned to it - left foot on the peg - up on it like on a stair - right leg over the seat - right foot on
//                  the ground - the bike upright, off its stand - the left foot folds the stand
//  from the right: beside the bike - bar - the bike tipped far over to him, that lowers the seat - the right foot stays on the ground - left leg over -
//                  a push with the right leg, onto the seat - the bike upright - the left foot folds the stand
//  it lies:        LIFT_NEAR, LIFT_FAR: lifted and got on in one movement, from the side he is on
//  off:            the left foot folds the stand out - the bike down on it - left foot on the ground - right leg back over the seat - he lets go
// No key poses: every channel has its own moves (start, end, goal; the speed is a bell curve) and they overlap, so nothing stops in between; a foot's
// way is one curve run through at one swell of speed. photo23's keys stopped at each one: foot 6 - 2.4 - 3.9 m/s, "robotic".
// Frame G: the bike's heading, but upright: x right, y up from the tyres' level, z back. The bike leans in it (lean > 0 = to its left).
#pragma once
#include "rider_pose.h"

namespace rider {

struct Mv { float a, b, v; };                                  // from a to b seconds to the value v
struct Track { float v0; Mv m[7]; };
struct P4 { float x, y, z, w; };                               // w 1 = a point of the bike, 0 = over the ground
struct Way { float a, b; P4 p[7]; };                           // a foot's way through p; the last one with y > -1 is where it ends
static const P4 END{ 0, -9, 0, 0 };
struct Foot { P4 p0; Way w[6]; Track yaw, pitch, free, knee; };          // pitch: toes down / heel up; free: hanging from the leg; knee: outwards
struct Seq {
    float T, seat;                                             // its length; from here on he sits and may ride off (off: he may walk away)
    Track lean, hx, hy, hz, hb, tp, tr, ty, pp, pr, py, look, nod, gr, rt, gl, lt;     // hips (hb: with the bike), torso and pelvis pitch roll yaw,
    Foot f[2];                                                 // head; right hand holds (gr), 0 the tank .. 1 its grip (rt); left hand gl, lt; right, left foot
};
#ifndef MOUNT_SEQ
#define MOUNT_SEQ static const Seq                             // tools\carbodies\mount_fit.py changes them (rider_preview.cpp), and writes them back here
#endif
MOUNT_SEQ ON_LEFT = { 3.9f, 2.75f,
    /* lean */ { .13f, { { 2.35f, 3.05f, -.05f }, { 3.3f, 3.85f, 0 } } },
    /* hx */ { -.72f, { { 0, .6f, -.64f }, { .6f, 1.2f, -.6f }, { 1.3f, 1.986f, -.367f }, { 1.819f, 2.349f, -.148f }, { 2.148f, 2.753f, 0 } } },
    /* hy */ { .93f, { { .1f, .6f, .95f }, { .85f, 1.3f, .91f }, { 1.17f, 1.785f, 1.176f }, { 2.136f, 2.831f, .93f }, { 2.831f, 3.146f, .945f } } },
    /* hz */ { .34f, { { 0, .6f, .3f }, { .6f, 1.2f, .38f }, { 1.172f, 1.797f, .237f }, { 2.097f, 2.809f, .377f } } },
    /* hb */ { 0, { { 2.1f, 2.75f, 1 } } },
    /* tp */ { .06f, { { .2f, .7f, .14f }, { .9f, 1.5f, .42f }, { 1.5f, 2, .58f }, { 2.2f, 2.95f, .27f } } },
    /* tr */ { 0, { { .7f, 1.2f, .04f }, { 1.5f, 2.1f, -.06f }, { 2.3f, 2.8f, 0 } } },
    /* ty */ { 1.25f, { { 0, .6f, .25f }, { .6f, 1.2f, .8f }, { 1.55f, 2.4f, 0 } } },
    /* pp */ { .03f, { { .917f, 1.501f, .162f }, { 1.538f, 2.102f, .378f }, { 2.15f, 2.774f, .05f } } },
    /* pr */ { 0, { { .7f, 1.2f, .08f }, { 1.394f, 2.015f, -.379f }, { 2.232f, 2.811f, 0 }, { 2.9f, 3.2f, .04f }, { 3.5f, 3.85f, 0 } } },
    /* py */ { 1.25f, { { 0, .55f, .25f }, { .55f, 1.15f, .7f }, { 1.467f, 2.475f, 0 } } },
    /* look */ { 0, { { .3f, .7f, .25f }, { 1.6f, 2.2f, 0 }, { 2.85f, 3.15f, -.45f }, { 3.4f, 3.8f, 0 } } },
    /* nod */ { .1f, { { .6f, 1, .35f }, { 1.5f, 2, .15f }, { 2.85f, 3.15f, .45f }, { 3.4f, 3.8f, .02f } } },
    /* gr */ { 0, { { .75f, 1.25f, 1 } } },
    /* rt */ { 0, { { 2.05f, 2.55f, 1 } } },
    /* gl */ { 0, { { .1f, .55f, 1 } } },
    /* lt */ { 1, {} },
    { { { -.6f, 0, .46f, 0 },
        { { .05f, .42f, { { -.59f, .06f, .49f, 0 }, { -.58f, 0, .5f, 0 }, END } },
          { 1.334f, 2.938f, { { -.602f, .417f, .695f, 0 }, { -.55f, .773f, .938f, 0 }, { -.318f, .986f, 1.032f, .3f }, { .059f, 1.041f, .995f, 1 }, { .356f, .76f, .802f, 1 }, { .454f, .3f, .394f, 1 }, { .39f, 0, .13f, 0 } } } },
        { 1, { { .05f, .42f, .5f }, { 1.6f, 2.5f, .1f } } },
        { 0, { { 1.121f, 1.544f, .75f }, { 2.195f, 2.754f, .2f }, { 2.795f, 3.112f, 0 } } },
        { 0, { { 1.45f, 1.8f, 1 }, { 2.35f, 2.8f, 0 } } },
        { -.05f, { { 1.25f, 2.14f, .865f }, { 2.135f, 2.844f, .261f } } } },
      { { -.8f, 0, .2f, 0 },
        { { .25f, .62f, { { -.77f, .06f, .18f, 0 }, { -.74f, 0, .16f, 0 }, END } },
          { .64f, 1.36f, { { -.68f, .26f, .13f, 0 }, { -.42f, .41f, .2f, .5f }, { -.25f, .281f, .265f, 1 }, END } },
          { 2.95f, 3.22f, { { -.33f, .25f, .27f, 1 }, { -.35f, .17f, .36f, 1 }, END } },
          { 3.2f, 3.55f, { { -.36f, .22f, .64f, 1 }, END } },
          { 3.53f, 3.88f, { { -.33f, .33f, .47f, 1 }, { -.225f, .281f, .265f, 1 }, END } } },
        { 1.2f, { { .25f, .62f, .1f }, { .8f, 1.3f, .2f }, { 1.6f, 2.45f, 0 }, { 2.95f, 3.2f, -.45f }, { 3.5f, 3.85f, 0 } } },
        { 0, { { .75f, .95f, .3f }, { 1.05f, 1.3f, 0 }, { 2.95f, 3.2f, .2f }, { 3.5f, 3.85f, .1f } } },
        { 0, {} },
        { 0, { { .8f, 1.25f, .35f }, { 2.3f, 2.8f, .2f } } } } } };
MOUNT_SEQ ON_RIGHT = { 4, 2.9f,
    /* lean */ { .13f, { { .6f, 1.45f, -.45f }, { 2.3f, 3.1f, -.04f }, { 3.4f, 3.9f, 0 } } },
    /* hx */ { .7f, { { 0, .6f, .63f }, { .512f, 1.301f, .842f }, { 1.782f, 2.422f, .632f }, { 2.018f, 2.756f, 0 } } },
    /* hy */ { .93f, { { .1f, .6f, .95f }, { .671f, 1.393f, .898f }, { 1.378f, 2.004f, 1.055f }, { 2.085f, 2.729f, .93f }, { 2.408f, 3.036f, .945f } } },
    /* hz */ { .34f, { { 0, .6f, .32f }, { .652f, 1.385f, .359f }, { 1.553f, 2.018f, .383f }, { 2.047f, 2.596f, .377f } } },
    /* hb */ { 0, { { 2.05f, 2.7f, 1 } } },
    /* tp */ { .06f, { { .2f, .7f, .16f }, { .7f, 1.4f, .46f }, { 1.45f, 2, .58f }, { 2.15f, 2.9f, .27f } } },
    /* tr */ { 0, { { .7f, 1.4f, .1f }, { 2.1f, 2.7f, 0 } } },
    /* ty */ { -1.25f, { { 0, .6f, -.25f }, { .6f, 1.2f, -.35f }, { 1.6f, 2.35f, 0 } } },
    /* pp */ { .03f, { { .717f, 1.355f, .126f }, { 1.51f, 1.987f, .381f }, { 2.139f, 2.685f, .05f } } },
    /* pr */ { 0, { { 1.459f, 1.979f, .427f }, { 2.157f, 2.815f, 0 }, { 2.95f, 3.25f, .04f }, { 3.55f, 3.9f, 0 } } },
    /* py */ { -1.25f, { { 0, .55f, -.25f }, { .6f, 1.2f, -.35f }, { 1.489f, 2.411f, 0 } } },
    /* look */ { 0, { { .3f, .7f, -.25f }, { 1.6f, 2.2f, 0 }, { 2.9f, 3.2f, -.45f }, { 3.45f, 3.85f, 0 } } },
    /* nod */ { .1f, { { .6f, 1, .3f }, { 1.5f, 2, .15f }, { 2.9f, 3.2f, .45f }, { 3.45f, 3.85f, .02f } } },
    /* gr */ { 0, { { .1f, .55f, 1 } } },
    /* rt */ { 1, {} },
    /* gl */ { 0, { { .25f, .75f, 1 } } },
    /* lt */ { 0, { { 1.05f, 1.55f, 1 } } },
    { { { .74f, 0, .14f, 0 },
        { { .25f, .65f, { { .68f, .06f, .3f, 0 }, { .62f, 0, .42f, 0 }, END } },
          { 3.25f, 3.92f, { { .49f, .05f, .26f, 0 }, { .39f, 0, .13f, 0 }, END } } },
        { -1.1f, { { .25f, .65f, .1f } } },
        { 0, { { 1.5f, 1.95f, .45f }, { 2.1f, 2.5f, .1f }, { 2.5f, 3, .35f }, { 3.45f, 3.8f, 0 } } },
        { 0, {} },
        { 0, { { 2, 2.6f, .2f } } } },
      { { .54f, 0, .46f, 0 },
        { { .05f, .45f, { { .54f, .06f, .42f, 0 }, { .54f, 0, .38f, 0 }, END } },
          { 1.371f, 2.842f, { { .812f, .324f, .819f, 0 }, { .789f, .712f, 1.041f, 0 }, { .537f, .989f, 1.024f, 0 }, { -.137f, .987f, .903f, 1 }, { -.256f, .667f, .686f, 1 }, { -.316f, .48f, .488f, 1 }, { -.25f, .281f, .265f, 1 } } },
          { 3, 3.27f, { { -.33f, .25f, .27f, 1 }, { -.35f, .17f, .36f, 1 }, END } },
          { 3.25f, 3.6f, { { -.36f, .22f, .64f, 1 }, END } },
          { 3.58f, 3.93f, { { -.33f, .33f, .47f, 1 }, { -.225f, .281f, .265f, 1 }, END } } },
        { -1.1f, { { .05f, .45f, -.1f }, { 3, 3.25f, -.45f }, { 3.55f, 3.9f, 0 } } },
        { 0, { { 1.045f, 1.681f, .6f }, { 2.119f, 2.684f, .1f }, { 3, 3.25f, .2f }, { 3.55f, 3.9f, .1f } } },
        { 0, { { 1.45f, 1.75f, 1 }, { 2.3f, 2.65f, 0 } } },
        { -.05f, { { 1.4f, 2.278f, 1.046f }, { 2.017f, 2.638f, .104f } } } } } };
MOUNT_SEQ OFF_LEFT = { 3, 2.3f,
    /* lean */ { 0, { { .55f, 1.05f, .13f } } },
    /* hx */ { 0, { { .86f, 1.325f, -.243f }, { 1.406f, 2.085f, -.501f }, { 2.228f, 2.567f, -.8f } } },
    /* hy */ { .945f, { { .831f, 1.266f, 1.106f }, { 1.808f, 2.369f, .94f } } },
    /* hz */ { .377f, { { .752f, 1.558f, .253f }, { 1.451f, 2.353f, .36f } } },
    /* hb */ { 1, { { 1, 1.6f, 0 } } },
    /* tp */ { .27f, { { .15f, .55f, .36f }, { 1, 1.6f, .55f }, { 1.75f, 2.55f, .08f } } },
    /* tr */ { 0, { { 1.1f, 1.6f, -.05f }, { 1.8f, 2.3f, 0 } } },
    /* ty */ { 0, { { .3f, .65f, -.08f }, { 1.15f, 1.75f, .12f }, { 1.9f, 2.75f, .62f } } },
    /* pp */ { .05f, { { .966f, 1.503f, .328f }, { 1.75f, 2.479f, .03f } } },
    /* pr */ { 0, { { .835f, 1.153f, -.488f }, { 2, 2.596f, 0 } } },
    /* py */ { 0, { { 1.131f, 1.71f, .545f }, { 2.069f, 2.693f, .62f } } },
    /* look */ { 0, { { .05f, .35f, -.45f }, { .7f, 1.05f, 0 } } },
    /* nod */ { .02f, { { .05f, .35f, .5f }, { .75f, 1.1f, .15f }, { 1.9f, 2.5f, .02f } } },
    /* gr */ { 1, { { 1.9f, 2.35f, 0 } } },
    /* rt */ { 1, { { 1.1f, 1.55f, 0 } } },
    /* gl */ { 1, { { 2.1f, 2.55f, 0 } } },
    /* lt */ { 1, {} },
    { { { .39f, 0, .13f, 0 },
        { { .8f, 2.451f, { { .345f, .272f, .262f, 1 }, { .424f, .716f, .7f, 1 }, { .062f, .998f, .938f, 1 }, { -.326f, 1.036f, .965f, .3f }, { -.613f, .756f, .91f, 0 }, { -.732f, .223f, .734f, 0 }, { -.7f, 0, .48f, 0 } } } },
        { .1f, { { 1.2f, 2, .2f }, { 2, 2.6f, .7f } } },
        { 0, { { .353f, .936f, .55f }, { 1.597f, 2.213f, .25f }, { 2.078f, 2.564f, 0 } } },
        { 0, { { .95f, 1.25f, 1 }, { 1.8f, 2.15f, 0 } } },
        { .25f, { { .716f, 1.47f, .815f }, { 1.689f, 2.18f, .342f } } } },
      { { -.225f, .281f, .265f, 1 },
        { { .03f, .32f, { { -.35f, .24f, .6f, 1 }, END } },
          { .3f, .66f, { { -.45f, .15f, .46f, 1 }, { -.46f, .06f, .27f, 1 }, END } },
          { .66f, .9f, { { -.44f, 0, .26f, 0 }, END } },
          { 2.25f, 2.65f, { { -.7f, .06f, .33f, 0 }, { -.92f, 0, .3f, 0 }, END } } },
        { 0, { { .03f, .3f, -.45f }, { .66f, .9f, -.1f }, { 2.2f, 2.65f, .4f } } },
        { .1f, { { .03f, .3f, .2f }, { .6f, .9f, 0 }, { 1, 1.45f, .42f }, { 1.85f, 2.25f, 0 }, { 2.25f, 2.4f, .3f }, { 2.45f, 2.65f, 0 } } },
        { 0, {} },
        { .2f, { { .9f, 1.4f, 0 } } } } } };

// lifted and got on in one go (Pablo: an action hero, alone, no movement only for lifting), written for his place on the bike's right.
// It lies towards him: down to both grips, up with it with his legs, and the leg goes over while it still comes up
MOUNT_SEQ LIFT_NEAR = { 3.2f, 2.65f,
    /* lean */ { -1.3f, { { .38f, 1.258f, -.42f }, { 2.058f, 2.905f, -.03f }, { 2.727f, 3.062f, 0 } } },
    /* hx */ { 1.473f, { { 0, .45f, 1.516f }, { .512f, 1.226f, .778f }, { 1.628f, 2.238f, .608f }, { 1.834f, 2.52f, 0 } } },
    /* hy */ { .792f, { { 0, .42f, .53f }, { .385f, 1.411f, .868f }, { 1.07f, 1.802f, 1.047f }, { 1.905f, 2.654f, .924f }, { 2.206f, 2.879f, .945f } } },
    /* hz */ { .062f, { { 0, .45f, .091f }, { .506f, 1.153f, .306f }, { 1.305f, 1.71f, .355f }, { 1.855f, 2.35f, .377f } } },
    /* hb */ { 0, { { 1.85f, 2.5f, 1 } } },
    /* tp */ { .264f, { { 0, .42f, .976f }, { .488f, 1.218f, .46f }, { 1.203f, 1.824f, .679f }, { 1.95f, 2.7f, .27f } } },
    /* tr */ { -.001f, { { .694f, 1.245f, .147f }, { 1.9f, 2.5f, 0 } } },
    /* ty */ { -1.284f, { { .583f, 1.331f, -.243f }, { 1.461f, 2.129f, -.033f } } },
    /* pp */ { .052f, { { 0, .42f, .443f }, { .412f, 1.236f, .096f }, { 1.304f, 1.696f, .413f }, { 1.932f, 2.548f, .05f } } },
    /* pr */ { -.005f, { { 1.233f, 1.781f, .545f }, { 1.956f, 2.605f, 0 } } },
    /* py */ { -1.295f, { { .649f, 1.358f, -.443f }, { 1.222f, 2.284f, -.093f } } },
    /* look */ { 0, {} },
    /* nod */ { .1f, { { 0, .4f, .25f }, { 1.3f, 1.8f, .15f }, { 2.2f, 2.7f, .02f } } },
    /* gr */ { 0, { { .05f, .4f, 1 } } },
    /* rt */ { 1, {} },
    /* gl */ { 0, { { .05f, .4f, 1 } } },
    /* lt */ { 1, {} },
    { { { 1.326f, 0, -.103f, 0 },
        { { .418f, .808f, { { 1.136f, .05f, .034f, 0 }, { 1.019f, 0, .21f, 0 }, END } },
          { .804f, 1.225f, { { .837f, .05f, .375f, 0 }, { .613f, 0, .341f, 0 }, END } },
          { 2.489f, 3.296f, { { .5f, .05f, .26f, 0 }, { .39f, 0, .13f, 0 }, END } } },
        { -1.2f, { { .48f, .8f, -.5f }, { .88f, 1.2f, .1f } } },
        { 0, { { -.039f, .409f, .3f }, { .517f, .924f, 0 }, { 1.307f, 1.751f, .45f }, { 1.965f, 2.298f, .1f }, { 2.264f, 2.7f, .3f }, { 2.695f, 3.045f, 0 } } },
        { 0, {} },
        { .396f, { { .5f, 1, 0 }, { 1.8f, 2.4f, .2f } } } },
      { { 1.362f, 0, .263f, 0 },
        { { .653f, 1.076f, { { 1.024f, .06f, .339f, 0 }, { .734f, 0, .401f, 0 }, END } },
          { 1.148f, 2.684f, { { .803f, .33f, .846f, 0 }, { .733f, .73f, 1.102f, 0 }, { .48f, 1.022f, 1.092f, 0 }, { -.22f, .927f, .92f, 1 }, { -.309f, .614f, .692f, 1 }, { -.342f, .434f, .537f, 1 }, { -.225f, .281f, .265f, 1 } } } },
        { -1.45f, { { .66f, 1, -.1f }, { 1.8f, 2.4f, 0 } } },
        { 0, { { -.166f, .336f, .3f }, { .575f, .963f, 0 }, { 1.042f, 1.624f, .6f }, { 1.933f, 2.427f, .1f } } },
        { 0, { { 1.25f, 1.55f, 1 }, { 2.1f, 2.45f, 0 } } },
        { .4f, { { .474f, 1.128f, .231f }, { 1.148f, 1.93f, 1.123f }, { 1.833f, 2.468f, .093f } } } } } };
// it lies away from him: he bends over it, the near hand on the near grip, the other one on the tank, and pulls it up and over to his side
MOUNT_SEQ LIFT_FAR = { 3.3f, 2.75f,
    /* lean */ { 1.3f, { { .4f, 1.359f, -.42f }, { 2.204f, 2.946f, -.03f }, { 2.803f, 3.196f, 0 } } },
    /* hx */ { .231f, { { 0, .42f, -.028f }, { .418f, 1.309f, .846f }, { 1.713f, 2.365f, .636f }, { 1.913f, 2.602f, 0 } } },
    /* hy */ { .916f, { { 0, .42f, .785f }, { .549f, 1.392f, .897f }, { 1.316f, 1.919f, 1.029f }, { 1.964f, 2.575f, .927f }, { 2.251f, 2.988f, .945f } } },
    /* hz */ { .098f, { { 0, .42f, .028f }, { .766f, 1.218f, .275f }, { 1.489f, 1.986f, .335f }, { 1.889f, 2.494f, .377f } } },
    /* hb */ { 0, { { 1.95f, 2.6f, 1 } } },
    /* tp */ { .259f, { { 0, .42f, 1.32f }, { .485f, 1.45f, .225f }, { 1.221f, 1.879f, .692f }, { 2.05f, 2.8f, .27f } } },
    /* tr */ { .017f, { { .833f, 1.351f, .042f }, { 2, 2.6f, 0 } } },
    /* ty */ { -1.364f, { { .68f, 1.277f, -.406f }, { 1.642f, 2.172f, -.042f } } },
    /* pp */ { .082f, { { 0, .42f, .918f }, { .494f, 1.253f, .027f }, { 1.259f, 1.889f, .402f }, { 2.047f, 2.665f, .05f } } },
    /* pr */ { .044f, { { 1.302f, 1.867f, .569f }, { 2.089f, 2.728f, 0 } } },
    /* py */ { -1.253f, { { .517f, 1.419f, -.462f }, { 1.521f, 2.28f, -.004f } } },
    /* look */ { 0, {} },
    /* nod */ { .1f, { { 0, .4f, .1f }, { 1.4f, 1.9f, .15f }, { 2.3f, 2.8f, .02f } } },
    /* gr */ { 0, { { .05f, .42f, 1 } } },
    /* rt */ { 1, {} },
    /* gl */ { 0, { { .05f, .42f, 1 } } },
    /* lt */ { -1, { { 1.2f, 1.85f, 1 } } },
    { { { .171f, 0, -.193f, 0 },
        { { .687f, 1.157f, { { .377f, .06f, .118f, 0 }, { .614f, 0, .394f, 0 }, END } },
          { 2.578f, 3.117f, { { .5f, .05f, .26f, 0 }, { .39f, 0, .13f, 0 }, END } } },
        { -1.3f, { { .7f, 1.1f, 0 } } },
        { 0, { { 1.358f, 1.849f, .45f }, { 2.035f, 2.383f, .1f }, { 2.407f, 2.753f, .3f }, { 2.983f, 3.389f, 0 } } },
        { 0, {} },
        { -.022f, { { .5f, 1, 0 }, { 1.9f, 2.5f, .2f } } } },
      { { .201f, 0, .319f, 0 },
        { { .422f, .889f, { { .389f, .06f, .342f, 0 }, { .573f, 0, .364f, 0 }, END } },
          { 1.193f, 2.745f, { { .804f, .314f, .739f, 0 }, { .855f, .749f, .973f, 0 }, { .534f, .954f, .958f, 0 }, { -.117f, 1.005f, .862f, 1 }, { -.193f, .717f, .718f, 1 }, { -.349f, .451f, .522f, 1 }, { -.225f, .281f, .265f, 1 } } } },
        { -1.3f, { { .48f, .85f, -.4f }, { 1.9f, 2.5f, 0 } } },
        { 0, { { 1.274f, 1.776f, .6f }, { 2.133f, 2.586f, .1f } } },
        { 0, { { 1.35f, 1.65f, 1 }, { 2.2f, 2.55f, 0 } } },
        { .122f, { { .377f, 1.056f, .118f }, { 1.175f, 2.186f, .982f }, { 1.929f, 2.568f, .069f } } } } } };

// the one behind the rider (enemies): off to the left (off to the right: the mirror image), over the tail while the rider still holds the bike: up on the peg, a hand on the rider's shoulder
MOUNT_SEQ PIL_OFF = { 2.5f, 1.95f,
    /* lean */ { 0, {} },
    /* hx */ { 0, { { .2f, .8f, -.1f }, { .8f, 1.35f, -.36f }, { 1.3f, 1.95f, -.66f }, { 1.9f, 2.4f, -.8f } } },
    /* hy */ { .995f, { { .15f, .85f, 1.25f }, { 1.3f, 1.95f, .93f } } },
    /* hz */ { .67f, { { .15f, .85f, .6f }, { 1.3f, 2.2f, .66f } } },
    /* hb */ { 1, { { 1.15f, 1.7f, 0 } } },
    /* tp */ { .05f, { { .15f, .7f, .36f }, { .8f, 1.3f, .42f }, { 1.6f, 2.35f, .08f } } },
    /* tr */ { 0, { { .7f, 1.2f, -.06f }, { 1.5f, 2.1f, 0 } } },
    /* ty */ { 0, { { .2f, .7f, -.1f }, { 1.1f, 1.7f, .12f }, { 1.7f, 2.45f, .6f } } },
    /* pp */ { .05f, { { .4f, 1, .28f }, { 1.45f, 2.1f, .03f } } },
    /* pr */ { 0, { { .5f, 1, -.4f }, { 1.45f, 2.05f, 0 } } },
    /* py */ { 0, { { .9f, 1.5f, .45f }, { 1.7f, 2.4f, .6f } } },
    /* look */ { 0, { { .05f, .35f, -.4f }, { .8f, 1.2f, 0 } } },
    /* nod */ { .02f, { { .05f, .35f, .35f }, { .9f, 1.4f, .15f }, { 1.8f, 2.3f, .02f } } },
    /* gr */ { 0, {} },
    /* rt */ { 0, {} },
    /* gl */ { 0, { { .1f, .5f, 1 }, { 1.45f, 1.9f, 0 } } },
    /* lt */ { 1, {} },
    { { { .215f, .4f, .585f, 1 },
        { { .3f, 1.75f, { { .36f, .62f, .86f, 1 }, { .33f, .98f, 1.16f, 1 }, { 0, 1.13f, 1.28f, 1 }, { -.34f, 1.02f, 1.18f, .5f }, { -.6f, .55f, 1, 0 }, { -.69f, 0, .76f, 0 }, END } } },
        { .1f, { { .8f, 1.5f, .3f }, { 1.7f, 2.3f, .6f } } },
        { 0, { { .35f, .8f, .45f }, { 1.2f, 1.6f, .2f }, { 1.65f, 1.95f, 0 } } },
        { 0, { { .4f, .7f, 1 }, { 1.2f, 1.7f, 0 } } },
        { .2f, { { .4f, 1, .8f }, { 1.2f, 1.7f, .3f } } } },
      { { -.215f, .4f, .585f, 1 },
        { { 1.6f, 2.2f, { { -.38f, .4f, .5f, .5f }, { -.68f, .16f, .47f, 0 }, { -.91f, 0, .58f, 0 }, END } } },
        { -.1f, { { 1.5f, 2.1f, .4f } } },
        { 0, { { .7f, 1.2f, .3f }, { 1.5f, 1.9f, .3f }, { 1.95f, 2.15f, 0 } } },
        { 0, { { 1.5f, 1.7f, .5f }, { 1.8f, 2.05f, 0 } } },
        { .35f, { { .2f, .8f, .1f }, { 1.5f, 2, .1f } } } } } };
// and on, from the left, the rider sits already: a hand on his shoulder, the near foot on the peg, up, the far leg over the tail
MOUNT_SEQ PIL_ON = { 2.7f, 2.05f,
    /* lean */ { 0, {} },
    /* hx */ { -.78f, { { 0, .5f, -.7f }, { .55f, 1.1f, -.4f }, { .95f, 1.55f, -.15f }, { 1.45f, 2.1f, 0 } } },
    /* hy */ { .93f, { { .3f, .7f, .91f }, { .6f, 1.25f, 1.22f }, { 1.5f, 2.15f, .995f } } },
    /* hz */ { .66f, { { 0, .6f, .62f }, { .6f, 1.2f, .58f }, { 1.4f, 2.1f, .67f } } },
    /* hb */ { 0, { { .8f, 1.4f, 1 } } },
    /* tp */ { .06f, { { .2f, .7f, .24f }, { .7f, 1.25f, .44f }, { 1.6f, 2.25f, .05f } } },
    /* tr */ { 0, { { .7f, 1.2f, -.05f }, { 1.5f, 2, 0 } } },
    /* ty */ { 1.25f, { { .1f, .7f, .65f }, { .7f, 1.3f, .15f }, { 1.4f, 2, 0 } } },
    /* pp */ { .03f, { { .7f, 1.25f, .3f }, { 1.5f, 2.1f, .05f } } },
    /* pr */ { 0, { { .75f, 1.3f, -.4f }, { 1.5f, 2.1f, 0 } } },
    /* py */ { 1.25f, { { .1f, .7f, .8f }, { .8f, 1.4f, .3f }, { 1.4f, 2, 0 } } },
    /* look */ { 0, { { .2f, .6f, .2f }, { 1.3f, 1.8f, 0 } } },
    /* nod */ { .1f, { { .2f, .6f, .35f }, { 1.3f, 1.8f, .1f }, { 2, 2.4f, .02f } } },
    /* gr */ { 0, {} },
    /* rt */ { 0, {} },
    /* gl */ { 0, { { .15f, .55f, 1 }, { 1.75f, 2.2f, 0 } } },
    /* lt */ { 1, {} },
    { { { -.66f, 0, .8f, 0 },
        { { .85f, 2, { { -.68f, .4f, 1, 0 }, { -.52f, .88f, 1.18f, .3f }, { -.2f, 1.11f, 1.29f, 1 }, { .16f, 1.1f, 1.24f, 1 }, { .37f, .86f, 1, 1 }, { .34f, .55f, .74f, 1 }, { .215f, .4f, .585f, 1 } } } },
        { 1.2f, { { .8f, 1.4f, .4f }, { 1.5f, 2, .1f } } },
        { 0, { { .65f, 1.05f, .5f }, { 1.5f, 1.95f, 0 } } },
        { 0, { { .95f, 1.25f, 1 }, { 1.65f, 2, 0 } } },
        { 0, { { .9f, 1.5f, .8f }, { 1.6f, 2.1f, .2f } } } },
      { { -.84f, 0, .52f, 0 },
        { { .2f, .75f, { { -.68f, .26f, .5f, 0 }, { -.42f, .5f, .54f, .5f }, { -.215f, .4f, .585f, 1 }, END } } },
        { 1.2f, { { .2f, .7f, .2f }, { 1.3f, 1.9f, -.1f } } },
        { 0, { { .2f, .5f, .3f }, { .6f, .85f, .1f }, { .9f, 1.3f, .3f }, { 1.6f, 2, 0 } } },
        { 0, {} },
        { 0, { { .2f, .6f, .35f }, { 1.5f, 2, .35f } } } } } };

static const float MOUNT_PACE = 1.66f;                      // how much faster than written the game plays them (Pablo: a little slow; a third faster again)
struct Mount {
    float t = 0; bool off = false; float s = -1;              // s: -1 = on the left side, 1 = on the right one
    int lift = 0; float lean0 = 0;                             // the bike lies: 1 = towards him, 2 = away from him; the lean it lies at
    bool walk = false; float t0 = 0, x = 0, z = 0, yaw = 0;    // getting on: where he was (G, yaw to the right) at t0 <= 0, and steps from there to the start
    int steps = 2;
    bool pillion = false;                                      // the one behind the rider
};
static const float APPROACH = 0.45f;                        // he is at the start of the sequence by then
inline const Seq& MountSeq(const Mount& M) { return M.pillion ? M.off ? PIL_OFF : PIL_ON : M.off ? OFF_LEFT : M.lift == 1 ? LIFT_NEAR : M.lift == 2 ? LIFT_FAR : M.s < 0 ? ON_LEFT : ON_RIGHT; }
inline bool MountMirror(const Mount& M) { return M.off || M.pillion ? M.s > 0 : M.lift && M.s < 0; }                  // off on the right (the left is blocked), lifted from the left: the mirror image
inline float At(const Track& k, float t) {
    float v = k.v0, last = k.v0;
    for (const Mv& m : k.m) {
        if (m.b <= 0) break;
        float u = clampf((t - m.a) / (m.b - m.a), 0.f, 1.f);
        v += (m.v - last) * u * u * u * (10 - 15 * u + 6 * u * u); last = m.v;
    }
    return v;
}
inline V Leaned(V c, float lean) { return { c.x * cosf(lean) - c.y * sinf(lean), c.y * cosf(lean) + c.x * sinf(lean), c.z }; }      // a point of the bike in G
inline P4 WayAt(const Foot& f, float t, float lean) {          // where the foot is in G (w: how much it goes with the bike)
    auto g = [&](const P4& p) { V a = mix(V{ p.x, p.y, p.z }, Leaned({ p.x, p.y, p.z }, lean), p.w); return P4{ a.x, a.y, a.z, p.w }; };
    P4 from = f.p0; const Way* w = nullptr;
    for (const Way& k : f.w) {
        if (k.b <= 0 || t < k.a) break;
        if (w) { int e = 0; while (e < 6 && w->p[e + 1].y > -1) e++; from = w->p[e]; }
        w = &k;
    }
    if (!w) return g(from);
    P4 q[9]; int n = 1; q[0] = g(from);
    for (int i = 0; i < 7 && w->p[i].y > -1; i++) q[n++] = g(w->p[i]);
    float s = smooth((t - w->a) / (w->b - w->a));
    if (s >= 1) return q[n - 1];
    // Catmull-Rom through them, run through by its length
    auto at = [&](int i, float u) {
        const P4 &b = q[i], &c = q[i + 1], a = i ? q[i - 1] : P4{ 2 * b.x - c.x, 2 * b.y - c.y, 2 * b.z - c.z, b.w }, d = i + 2 < n ? q[i + 2] : P4{ 2 * c.x - b.x, 2 * c.y - b.y, 2 * c.z - b.z, c.w };
        auto one = [&](float A, float B, float C, float D) { return B + 0.5f * u * (C - A + u * (2 * A - 5 * B + 4 * C - D + u * (3 * (B - C) + D - A))); };
        return P4{ one(a.x, b.x, c.x, d.x), one(a.y, b.y, c.y, d.y), one(a.z, b.z, c.z, d.z), b.w + (c.w - b.w) * smooth(u) };
    };
    const int N = 12; float l[7 * 12 + 1]; l[0] = 0; P4 o = q[0];
    for (int i = 0; i < (n - 1) * N; i++) { P4 p = at(i / N, (i % N + 1) / (float)N); l[i + 1] = l[i] + len(V{ p.x - o.x, p.y - o.y, p.z - o.z }); o = p; }
    float want = s * l[(n - 1) * N]; int i = 0; while (i < (n - 1) * N - 1 && l[i + 1] < want) i++;
    float x = (i + (want - l[i]) / fmaxf(l[i + 1] - l[i], 1e-5f)) / N; int k = (int)fminf(x, n - 2.f);
    return at(k, x - k);
}
inline float wrap(float a) { return remainderf(a, 6.2831853f); }
// getting on from where he is: x, z in G, yaw to the right
inline void MountStart(Mount& M, float x, float z, float yaw) {
    const Seq& K = MountSeq(M); const float sg = MountMirror(M) ? -1.f : 1.f, d = sqrtf((x - sg * K.hx.v0) * (x - sg * K.hx.v0) + (z - K.hz.v0) * (z - K.hz.v0));
    M.walk = true; M.x = x; M.z = z; M.yaw = yaw; M.steps = 2 + (int)clampf(ceilf((d - 0.7f) / 0.6f), 0.f, 4.f);
    M.t = M.t0 = -MOUNT_PACE / 2.6f * clampf(d - 0.45f, 0.f, 2.f);                                   // 2.6 m/s
}
inline float MountGone(const Mount& M) { return M.walk ? smooth((M.t - M.t0) / (APPROACH - M.t0)) : 1.f; }      // 0 where he was .. 1 at the start
inline V MountBulge(const Mount& M, float k) {              // round the wheel's end when he comes from the nose or the tail
    const Seq& K = MountSeq(M); return { (MountMirror(M) ? -1.f : 1.f) * 0.35f * clampf((fabsf(M.z - K.hz.v0) - 0.6f) / 0.5f, 0.f, 1.f) * (M.lift == 2 || (M.lift == 1 && M.z < 0) ? 1.f : 0.f) * sinf(k * 3.14159f), 0, 0 };
}
inline float MountStep(const Mount& M, int foot, float& up) {        // how far this foot has come, and its height
    float k = 0; up = 0; if (!M.walk) return 1.f;
    const float T = (APPROACH - M.t0) / (M.steps + 0.35f);
    for (int j = foot; j < M.steps; j += 2) {
        float u = clampf((M.t - M.t0 - j * T) / (1.35f * T), 0.f, 1.f), to = j >= M.steps - 2 ? 1.f : (j + 1.f) / (M.steps - 1);
        if (u <= 0) break;
        k += (to - k) * smooth(u); up = 0.08f * sinf(u * 3.14159f);
    }
    return k;
}
inline P4 MountFoot4(const Mount& M, int foot, float lean) {
    const bool mir = MountMirror(M);
    P4 p = WayAt(MountSeq(M).f[mir ? 1 - foot : foot], M.t, mir ? -lean : lean);
    if (mir) p.x = -p.x;
    float up; const float k = MountStep(M, foot, up), side = foot ? -0.11f : 0.11f;
    if (k < 1) { V b = MountBulge(M, k); p.x = M.x + side * cosf(M.yaw) + (p.x - M.x - side * cosf(M.yaw)) * k + b.x; p.z = M.z + side * sinf(M.yaw) + (p.z - M.z - side * sinf(M.yaw)) * k; }
    p.y += up;
    return p;
}
inline V MountFoot(const Mount& M, int foot, float lean) { P4 p = MountFoot4(M, foot, lean); return { p.x, p.y, p.z }; }      // 0 right, 1 left
inline float MountLean(const Mount& M) {                    // the lean the bike should have meanwhile
    const Track& L = MountSeq(M).lean; float a = At(L, M.t); if (!M.lift) return a;
    const float sg = MountMirror(M) ? -1.f : 1.f;
    return sg * (a + (sg * M.lean0 - L.v0) * (1 - smooth((M.t - L.m[0].a) / (L.m[0].b - L.m[0].a))));
}
inline float MountRise(float lean) { float s = fabsf(sinf(lean)); return 0.10f * s * s * s; }           // lying, it rests on its bar and peg: that much higher
// getting off: where Max himself is meanwhile: x, z in G, yaw; k = 0 on the seat, 1 on the ground where the movement ends. t = the game's
// own time, not the movement's: 1.26 s in, the game lets him collide again, and he has to be clear of the bike by then (moto44: thrown)
inline V MountRoot(const Mount& M, float t, float& k) {
    const Seq& K = MountSeq(M); const float sg = MountMirror(M) ? -1.f : 1.f;
    k = smooth((t - 0.1f) / 0.9f);
    return { sg * At(K.hx, K.T) * k, At(K.hz, 0) * (1.f - k) + At(K.hz, K.T) * k, sg * At(K.py, K.T) * k };
}

// ground[2]: height of the ground under each foot in G; miss (tests): how far the feet are from where
// they should be; then of each leg the hip, knee, ankle, toes, knee hinge
static float MOUNT_HANDS[2];                             // tests: how far each hand is from what it holds (out of reach)
inline void MountPose(const Mount& M, float lean, const float* ground, const Q* local, const V* pos, Out& o, float* miss = nullptr) {
    memset(&o, 0, sizeof o);
    Q gl[BONES]; V gp[BONES];
    const V X{ 1, 0, 0 }, Y{ 0, 1, 0 }, Z{ 0, 0, 1 };
    const Seq& K = MountSeq(M); const bool mir = MountMirror(M); const float sg = mir ? -1.f : 1.f, t = M.t;
    auto set = [&](int b, Q model, Q parent) { o.q[b] = normq(conj(parent) * model); o.set[b] = true; gl[b] = model; };
    auto body = [&](float pitch, float roll, float yaw) { return axis(Y, -yaw) * (axis(Z, -roll) * axis(X, -pitch)); };
    P4 ft[2]; for (int i = 0; i < 2; i++) ft[i] = MountFoot4(M, i, lean);
    const float hb = At(K.hb, t), a0 = 1 - ft[0].w, a1 = 1 - ft[1].w, under = a0 + a1 > 0.05f ? (ground[0] * a0 + ground[1] * a1) / (a0 + a1) : 0.f;
    const float gone = MountGone(M), turn0 = M.walk ? wrap(M.yaw - sg * K.py.v0) * (1 - gone) : 0.f;
    V hc{ sg * At(K.hx, t), At(K.hy, t), At(K.hz, t) };
    if (gone < 1) hc = hc + V{ (M.x - sg * K.hx.v0) * (1 - gone), 0, (M.z - K.hz.v0) * (1 - gone) } + MountBulge(M, gone);
    V hips = mix(hc + Y * under, Leaned(hc, lean), hb);
    o.hips = hips;
    const float rl = -lean * hb, PPt = At(K.pp, t), PRl = sg * At(K.pr, t), PYw = sg * At(K.py, t) + turn0, TP = At(K.tp, t), TR = sg * At(K.tr, t), TY = sg * At(K.ty, t) + turn0;
    Q root{ 0, 0, 0, 1 }, pelvis = body(PPt, PRl + 0.8f * rl, PYw);
    set(UPPERHIPS, pelvis, root); gp[UPPERHIPS] = hips; set(LOWERHIPS, pelvis, root);
    const struct { int b; float w, pitch, more; } S[5] = { { SPINE, 0.40f, 1.f, 0.02f }, { SPINE1, 0.75f, 1.f, 0.04f }, { SPINE2, 1.f, 1.f, 0.12f }, { NECK, 1.f, 0.70f, 0.f }, { HEAD, 1.f, 0.40f, 0.f } };
    const float look = sg * At(K.look, t), nod = At(K.nod, t);
    Q p = pelvis; V at = hips;
    for (auto& a : S) {
        at = at + rot(p, pos[a.b]);
        float level = a.b == HEAD ? 0.1f : a.b == NECK ? 0.4f : 1.f, turn = a.b == HEAD ? 1.f : a.b == NECK ? 0.5f : 0.f;
        set(a.b, body((PPt + (TP - PPt) * a.w) * a.pitch + a.more + nod * turn, (PRl + (TR - PRl) * a.w + rl * (0.8f - 0.4f * a.w)) * level, PYw + (TY - PYw) * a.w + look * turn), p);
        gp[a.b] = at; p = gl[a.b];
    }
    const V side = rot(axis(Y, -TY), X), ahead = rot(axis(Y, -TY), V{ 0, 0, -1 });
    const Q tilt = axis(Z, lean);                              // what the bike's own directions turn by
    for (int i = 0; i < 2; i++) {
        const Arm& A = ARM[i]; const float m = i ? -1.f : 1.f;
        int cl = i ? L_SHOULDER : R_SHOULDER;
        Q clav = gl[SPINE2] * local[cl];
        V sh = gp[SPINE2] + rot(gl[SPINE2], pos[cl]) + rot(clav, pos[A.arm]);
        const bool r = (i == 0) != mir;
        const float g = At(r ? K.gr : K.gl, t), bar = At(r ? K.rt : K.lt, t);
        const float b1 = fmaxf(bar, 0.f), low = smooth((fabsf(lean) - 0.45f) / 0.5f);       // bar -1: the tank's edge on his side; the lower grip of a lying bike is out of reach: nearer the middle
        V hold = Leaned(mix(mix(V{ m * 0.02f, 1.06f, 0.02f }, V{ sg * 0.14f, 0.93f, 0.08f }, fmaxf(-bar, 0.f)), V{ m * 0.335f * (lean * m < 0 ? 1 - 0.65f * low : 1.f), 1.131f, -0.287f }, b1) + Y * (0.16f * b1 * (1 - b1)), lean);
        if (M.pillion) hold = Leaned(V{ sg * -0.19f, 1.475f, 0.36f }, lean);                   // the rider's near shoulder
        V rest = sh + side * (m * (M.pillion ? 0.20f : 0.08f)) + Y * (M.pillion ? -0.45f : -0.49f) + ahead * 0.08f;
        V hz = norm(mix(side, rot(tilt, V{ 0.967f, 0, m * 0.256f }), g)), f0 = norm(mix(Y * -1.f + ahead * 0.15f, mix(rot(tilt, V{ 0, -0.25f, -1.f }), norm(hold - sh), low), g)), hy = norm(f0 - hz * dot(f0, hz));
        V hx = cross(hy, hz);
        V wrist = mix(rest, hold - hx * 0.036f - hy * 0.070f, g) + ahead * (0.10f * g * (1 - g) * 4 * 0.5f);
        V pole = side * (m * 0.75f) + Y * -0.45f + ahead * -0.6f;
        V w = wrist, el = Bend(sh, w, 0.2690f, 0.2550f, pole); MOUNT_HANDS[i] = len(w - wrist) * g;
        V du = norm(el - sh), df = norm(w - el), n = norm(cross(du, df)) * (i ? 1.f : -1.f);
        auto bone = [&](V d, V hinge, float off) { V y = i ? d * -1.f : d, x = i ? hinge * -1.f : hinge; return frame(x, y, cross(x, y)) * axis(X, off); };
        Q qa = bone(du, n, 0.0856f), qf = bone(df, n, 0.0786f), qh = i ? frame(hx * -1.f, hy * -1.f, hz) : frame(hx, hy, hz);
        set(cl, clav, gl[SPINE2]); set(A.arm, qa, clav); set(A.fore, qf, qa); set(A.hand, qh, qf);
        Q h = o.q[A.hand]; float tw = wrap(2 * atan2f(h.y, h.w));
        auto roll = [&](int c, float v) { o.q[c] = axis(Y, v); o.set[c] = true; };
        roll(A.fore_roll, tw * 0.8f); roll(A.df1, tw * 0.27f); roll(A.df2, tw * 0.27f); roll(A.arm_roll, 0); roll(A.arm_df1, 0); roll(A.arm_df2, 0);
        for (int b = A.finger0; b <= A.finger1; b++) { o.q[b] = slerp(local[b], FINGERS[i][b - A.finger0], (0.35f + 0.6f * bar) * g); o.set[b] = true; }
    }
    for (int i = 0; i < 2; i++) {
        const Leg& G = LEG[i]; const float m = i ? -1.f : 1.f; const Foot& F = K.f[mir ? 1 - i : i];
        V hip = hips + rot(pelvis, pos[G.up]), f{ ft[i].x, ft[i].y + ground[i] * (1 - ft[i].w), ft[i].z };
        const float free = At(F.free, t), knee = At(F.knee, t), yaw = sg * At(F.yaw, t) + turn0 + 0.12f * m, pt = At(F.pitch, t);
        // over the ball of the foot (0.15 ahead of the ankle) when the heel goes up
        V down{ 0, -1, 0 }, fwd{ sinf(yaw), 0, -cosf(yaw) }, toe = fwd * cosf(pt) + down * sinf(pt), fy = down * cosf(pt) - fwd * sinf(pt), fz = toe * -1.f, fx = cross(fy, fz);
        V flat = f + fwd * 0.15f - toe * 0.15f - fy * 0.112f, ankle = mix(flat, f + Y * 0.112f, free), goal = ankle;
        V pole = rot(axis(Y, -PYw), V{ m * (0.12f + 1.6f * knee), 0.1f - 0.25f * knee, -1.f + 0.55f * knee });
        V kn = Bend(hip, ankle, 0.4775f, 0.4190f, pole);
        V du = norm(kn - hip), dl = norm(ankle - kn), n = cross(du, dl), u = norm(ankle - hip), kd = kn - hip; kd = kd - u * dot(kd, u);
        if (len(n) < 0.03f) n = cross(du, pole) * -1.f;
        n = norm(n);
        V nk = cross(len(kd) > 0.02f ? norm(kd) : norm(pole), dl);                  // hinge from the way the knee points: x of a right leg is to the left
        if (dot(n, nk) < 0) n = n * -1.f;
        auto bone = [&](V d) { V x = norm(n - d * dot(n, d)); V y = i ? d * -1.f : d; return frame(x, y, cross(x, y)); };
        Q qu = bone(du), ql = bone(dl), qf = i ? frame(fx, fy * -1.f, fz * -1.f) : frame(fx, fy, fz);
        if (free > 0) {                                                               // in the air the foot hangs from the shin, toes stretched a little
            V t0 = norm(cross(dl, n)); const float a = 0.45f;
            V ft0 = t0 * cosf(a) + dl * sinf(a), gy = dl * cosf(a) - t0 * sinf(a), gz = ft0 * -1.f, gx = cross(gy, gz);
            qf = slerp(qf, i ? frame(gx, gy * -1.f, gz * -1.f) : frame(gx, gy, gz), free);
        }
        if (miss) {
            miss[i] = len(goal - ankle);
            V d[5] = { hip, kn, ankle, ankle + rot(qf, V{ 0, 0.06f * m, -0.17f * m }), n }; memcpy(miss + 2 + 15 * i, d, 60);
        }
        set(G.up, qu, pelvis); set(G.leg, ql, qu); set(G.foot, qf, ql);
        LegSkin(o, i);
    }
}
// from G to the model space of a Max who is at `at`, turned by r (his model space -> G)
inline void MountTo(Out& o, Q r, V at) {
    Q c = conj(r);
    o.hips = rot(c, o.hips - at);
    o.q[UPPERHIPS] = normq(c * o.q[UPPERHIPS]); o.q[LOWERHIPS] = normq(c * o.q[LOWERHIPS]);
}

}  // namespace rider
