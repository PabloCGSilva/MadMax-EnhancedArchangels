// Enhanced Archangels -- more Archangels for Mad Max (2015, PC).
//
// Part 1: names and descriptions for the three new Ripper Archangels added by
// dropzone\vehicles\archetypes.xlsc.
// Part 2: the 16-entry limit of the garage and Collectibles screens (see
// FillArchangelGui below).
// Part 3 (diagnostics): the game's script VM output -- dbgout messages and
// script exceptions -- copied into this log (see ScriptPrint_hook below).
// Part 4: the Grime Reaper and Stank Gum's Big Chief Chariot, cars of their
// own shipped as whole entity containers in the dropzone (see
// UpdateCached_hook below), unlocked in the vehicle collection, and their texts.
//
// The garage asks the string table for "gui_<archangel id>_name" and
// "gui_<archangel id>_desc" (e.g. gui_archangel_jack_name = "The Jack"). The
// string table is keyed by Jenkins(key), and every lookup goes through
// CLocator::GetLocalizedStringRaw(id) -> const char*. This plugin hooks that
// function and answers the ids of the new keys with its own text; every other
// id goes to the game untouched, so no language file is modified.
//
// Addresses are found by byte signature (taken from the GOG 2015-12-07 build),
// with the same "already hooked by another mod" tolerance as Wasteland Storms
// and Enhanced Convoys: MinHook leaves `E9 rel32` in the first 5 bytes and the
// rest of the prologue intact.

#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cstdarg>
#include <initializer_list>
#include <intrin.h>
#include <cmath>
#include "MinHook.h"

// EA_DEV 1: also copy the game's script output and script errors into the log
// (hooks two XVM functions and switches on the GUI VM's print flag). Release
// builds ship with 0.
#define EA_DEV 0
// EA_ROADTEST 1: [Road] Test=1, 2 in the ini makes every road encounter Rustlung / Skullbox with escorts (convoy/road.h)
#ifndef EA_ROADTEST
#define EA_ROADTEST 0
#endif
// EA_MINEDIAG 1: the Big Chief Chariot's mine layer (Stank Gum's) crashed the game once the car was driven (chariot1/2,
// 2026-12-15: CDestructibleObjectKeyframed::UpdatePreSim -> ApplyHardKeyFrame on a NULL part). Logs every destructible part load
// of the Chariot's mine (model instance, physics part) and skips the keyframe update of a destructible whose part is missing
// instead of crashing. GOG only (dev).
#define EA_MINEDIAG 0
// EA_ENTERDIAG 1: logs the vehicle interaction graph at work (conditions, entries, exits, interactions, modifiers, screen fades,
// a 10 ms sampler of the post-effect fade state; GOG only). Written for the Dune Vessel Carrier's cut entry (cutentry1-6,
// 2026-12-16); the fix itself is "full vehicle entry" below and does not need it.
#ifndef EA_ENTERDIAG
#define EA_ENTERDIAG 0
#endif
// EA_DOORDIAG 1: the Land Mover's left door opens but is not closed after Max gets in from the left (Pablo, landmover5; the game's
// cars close it, then Max moves to the driver's seat). Logs, for 7 s after each enter graph / exit: the nodes reached and every
// animation act and modifier any model gets (CAnimatedModel::DoAct / DoActAndModify, CAnimationRuleSystem::DoAction / SetModifier),
// hashes as hex (named offline). GOG only.
#define EA_DOORDIAG 0
// doordiag2 (Pablo, landmover10: the left door is locked and Max mimes opening it, but it does not move; landmover9: it was never
// locked, it swung free): each door part's state machine (CVehiclePart::SetState 0 locked / 1 opened by the animation through the
// hinge motor / 2 unlocked free / 3 disconnected, LockPart, UnlockPart) and, from CVehiclePart::UpdatePreSim, its state, flags,
// hinge angle and limits and the animation's hinge angle, on change. Fixed GOG addresses (timestamp checked).
// EA_STEAMDIAG 1: the Steam test of the 0.9.2 package (2026-12-17) crashed as soon as the Grime Reaper's or the Big Chief
// Chariot's container loaded (choose vehicle in a stronghold): write to [0+0x20] in a setter called by
// CAnimationRuleSystem::SetStateMachineInstance (Steam 0x1422A4B20) from CAnimatedModel::InitializeRuleSystems (Steam
// 0x142345DA0): an animation layer without a state machine instance. Logs every model whose layers have one missing (each
// layer's 0x30-byte record) and skips that layer instead of crashing. Fixed Steam addresses, bytes checked.
#define EA_STEAMDIAG 0
// EA_RIGLOG 1: telemetry of the six-wheel trucks (wheels, axles, drawn parts, crane hook, blade contacts); with 0 its hooks stay out.
#define EA_RIGLOG 0
#define EA_VERSION "0.9.6-beta1"

// ---------------------------------------------------------------- logging --
static char g_logPath[MAX_PATH] = "EnhancedArchangels.log";
static DWORD g_logStart = 0;

static void InitLog(HMODULE self) {
    char dir[MAX_PATH];
    if (GetModuleFileNameA(self, dir, MAX_PATH)) {
        char* slash = strrchr(dir, '\\');
        if (slash) slash[1] = 0;
        char prev[MAX_PATH];
        snprintf(g_logPath, MAX_PATH, "%sEnhancedArchangels.log", dir);
        snprintf(prev, MAX_PATH, "%sEnhancedArchangels.previous.log", dir);
        MoveFileExA(g_logPath, prev, MOVEFILE_REPLACE_EXISTING);
    }
    g_logStart = GetTickCount();
}

static void LogLine(const char* fmt, ...) {
    FILE* f = nullptr;
    if (fopen_s(&f, g_logPath, "a") != 0 || !f) return;
    SYSTEMTIME st; GetLocalTime(&st);
    DWORD t = GetTickCount() - g_logStart;
    fprintf(f, "[%02d:%02d:%02d +%5lu.%01lus] ", st.wHour, st.wMinute, st.wSecond, (unsigned long)(t / 1000), (unsigned long)((t % 1000) / 100));
    va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
    fputc('\n', f);
    fclose(f);
}

// ------------------------------------------------------ signature scanning --
struct GameSignature { const char* name; const char* pattern; bool required; uintptr_t resolved; int matches; bool alreadyHooked; };
static GameSignature g_sigs[] = {
    { "CLocator::GetLocalizedStringRaw", "40 53 48 83 EC 30 4C 8B 41 28 8B DA 49 8B 40 08 80 78 49 00 75 ?? 39 50 18", true, 0, 0, false },
    { "garage GUI fill (FUN_140272090)", "48 8B C4 55 56 57 41 54 41 55 41 56 41 57 48 8D A8 38 FC FF FF 48 81 EC 90 04 00 00", true, 0, 0, false },
    { "g_GarageState load in the GUI fill", "48 8B 05 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? 48 8B 88 50 01 00 00 48 2B 88 48 01 00 00", true, 0, 0, false },
    { "xvm_ava_win_print", "48 89 4C 24 08 48 89 54 24 10 4C 89 44 24 18 4C 89 4C 24 20 53 57 48 81 EC 38 04 00 00", false, 0, 0, false },
    { "XvmRaiseException", "48 89 5C 24 08 57 48 83 EC 20 49 8B C0 8B FA 48 8B D9 4D 85 C0 74 ?? 48 81 C1 B0 01 00 00", false, 0, 0, false },
    { "XvmExceptionToString", "83 F9 14 0F 87 ?? ?? ?? ?? 48 8D 15 ?? ?? ?? ?? 48 63 C1 8B 8C 82 ?? ?? ?? ??", false, 0, 0, false },
    { "NGSONodes::GetRaceTrophyId", "40 56 57 41 54 41 55 41 56 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 89 5C 24 60 48 89 6C 24 68 4C 8B F2 4C 8B E1 41 81 F8 4A A7 4B C9", false, 0, 0, false },
    // the Steam form (Thunderdome's, checked on a dump of the running Steam game 2026-11-28): reg-reg moves in the other ModRM direction
    { "CResourceLoader::UpdateResourceIfCached", "48 89 6C 24 18 48 89 74 24 20 57 41 54 41 55 48 83 EC 40 48 8B E9 49 8B F1 45 8B E8 49 8B C9 8B FA 41 81 F8 51 B3 AE D6", false, 0, 0, false },
    { "  ... its Steam form", "48 89 6C 24 18 48 89 74 24 20 57 41 54 41 55 48 83 EC 40 48 89 CD 4C 89 CE 45 89 C5 4C 89 C9 89 D7 41 81 F8 51 B3 AE D6", false, 0, 0, false },
    // the vehicle collection's saved state (Steam forms: analysis/steam/steam_forms.py, checked on the 2026-11-26 Steam dump)
    { "CRaceTrophies::Load", "40 53 55 57 48 83 EC 60 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 44 24 38 4C 8B 81 48 01 00 00 48 8B DA 48 8B 91 40 01 00 00 48 8B E9", false, 0, 0, false },
    { "  ... its Steam form", "53 55 57 48 83 EC 60 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 44 24 38 4C 8B 81 48 01 00 00 48 89 D3 48 8B 91 40 01 00 00 48 89 CD", false, 0, 0, false },
    { "CRaceTrophies::Reset", "48 8B 51 58 4C 8B 41 60 49 3B D0 74 ?? 0F 1F 00 48 8B 42 18 48 8B 4A 20 48 3B C1 74 ?? 0F 1F 00 C7 40 2C 00 00 00 00", false, 0, 0, false },
    { "  ... its Steam form", "48 8B 51 58 4C 8B 41 60 4C 39 C2 74 ?? 48 8B 42 18 48 8B 4A 20 48 39 C8 74 ?? C7 40 2C 00 00 00 00", false, 0, 0, false },
    { "CRaceTrophies::EnableRaceTrophy", "4C 8B 41 58 4C 8B 51 60 4C 8B DA 4D 3B C2 74 ?? 49 8B 40 18 4D 8B 48 20 49 3B C1 74 ?? 41 8B 13 39 10 74 ?? 48 83 C0 38 49 3B C1 75 ?? 49 83 C0 38 EB ?? 48 85 C0 74 ?? C6 40 2F 01 C6 41 54 01", false, 0, 0, false },
    { "  ... its Steam form", "4C 8B 41 58 4C 8B 51 60 49 89 D3 4D 39 D0 74 ?? 49 8B 40 18 4D 8B 48 20 4C 39 C8 74 ?? 41 8B 13 39 10 74 ?? 48 83 C0 38 4C 39 C8 75 ?? 49 83 C0 38 EB ?? ?? 48 85 C0 74 ?? C6 40 2F 01 C6 41 54 01", false, 0, 0, false },
    // the Chariot mines' collisions (IPfxInstance::CreateResource) and the mine diagnostics (EA_MINEDIAG), GOG forms
    { "CDestructibleObject::LoadPart", "40 55 53 56 57 41 54 41 55 41 56 48 8D 6C 24 E9 48 81 EC C0 00 00 00 48 C7 45 97 FE FF FF FF 48 8B 05 ?? ?? ?? ?? 48 33", false, 0, 0, false },
    { "CModelInstanceManager::CreateInstance", "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 30 41 0F B6 F9 44 8B 4C 24 78 49 8B F0 44 8B 44 24 68 48 8B E9", false, 0, 0, false },
    { "CDestructionPartManager::LoadPart", "48 8B C4 55 56 57 41 54 41 55 41 56 41 57 48 8D 68 A1 48 81 EC E0 00 00 00 48 C7 45 CF FE FF FF FF 48 89 58 18 0F 29 70", false, 0, 0, false },
    { "CDestructibleObjectKeyframed::UpdatePreSim", "40 55 56 57 48 8D 6C 24 E0 48 81 EC 20 01 00 00 48 C7 45 80 FE FF FF FF 48 89 9C 24 50 01 00 00 48 8B 05 ?? ?? ?? ?? 48", false, 0, 0, false },
    { "CPfxFactory::Create", "40 55 53 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 98 FE FF FF 48 81 EC 68 02 00 00 48 C7 45 D0 FE FF FF FF", false, 0, 0, false },
    { "hkpEntity::activate", "40 53 48 83 EC 20 48 8B 91 28 01 00 00 48 8B D9 48 85 D2 74 13 0F B6 42 32", false, 0, 0, false },
    { "IPfxInstance::CreateResource", "40 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 30 FF FF FF 48 81 EC D0 01 00 00 48 C7 45 F0 FE FF FF FF", false, 0, 0, false },
    { "NModelSystem::CModel::CreateResource", "48 89 5C 24 10 57 48 83 EC 50 33 DB 48 8B F9 48 8B 0D ?? ?? ?? ?? 89 5C 24 30 48 85 C9 0F 84 ?? ?? ?? ?? 8B 84 24 88 00 00 00 4C 8B C2", false, 0, 0, false },
    { "NModelSystem::CModelManager::GetModel", "48 8B C4 55 53 56 57 48 8D A8 D8 FB FF FF 48 81 EC 08 05 00 00 48 C7 85 E8 00 00 00 FE FF FF FF 0F 29 70 C8 0F 29 78 B8 44 0F 29 40 A8", false, 0, 0, false },
    // the enter/exit diagnostics (EA_ENTERDIAG), GOG forms
    { "CInteractionGraphEntry::EvaluateConditions", "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 48 8B F2 4C 8B C2 48 8B F9", false, 0, 0, false },
    { "CInteractionClearPathCondition::Evaluate", "48 8B C4 55 56 57 41 54 41 55 41 56 41 57 48 8D A8 E8 FB FF FF 48 81 EC E0 04 00 00 48 C7 85 98 00 00 00 FE FF FF FF", false, 0, 0, false },
    { "CInteractionScriptCondition::Evaluate", "48 8B C4 55 48 8D 68 A1 48 81 EC 90 00 00 00 48 C7 45 07 FE FF FF FF 48 89 58 10", false, 0, 0, false },
    { "CInteractionUserProxy::EnterGraph", "48 89 5C 24 10 57 48 83 EC 20 48 8B D9 48 89 51 30 C6 81 85 02 00 00 00", false, 0, 0, false },
    { "CInteraction::ActivateComponents", "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 41 54 41 55 41 56 41 57 48 83 EC 20 33 F6", false, 0, 0, false },
    { "CInteractionUserProxy::EnterExit", "48 89 5C 24 10 57 48 83 EC 20 48 83 79 30 00 48 8B FA 48 8B D9 75 ?? 48 83 79 28 00", false, 0, 0, false },
    { "CInteractionUserProxy::EnterNode", "48 89 5C 24 10 57 48 83 EC 20 4C 8B 41 18 48 8B FA 48 8B D9 4D 85 C0 74 ??", false, 0, 0, false },
    // the full vehicle entry (CAnimationRuleSystem::SetModifier, CInteractionGraph::RegisterTraversalEvents), GOG forms
    { "CAnimationRuleSystem::SetModifier", "40 53 48 83 EC 20 48 83 C1 10 41 8B D8 E8 ?? ?? ?? ?? 8B CB BA 01 00 00 00", false, 0, 0, false },
    { "CPostEffectsManager::SetFadeOut", "41 8B 00 89 81 6C 02 00 00 41 8B 40 04 89 81 70 02 00 00 41 8B 40 08 66 C7 81 4E 02 00 00 00 01", false, 0, 0, false },
    { "CPostEffectsManager::SetWorldFadeOut", "41 8B 00 89 81 5C 02 00 00 41 8B 40 04 89 81 60 02 00 00 41 8B 40 08 66 C7 81 4C 02 00 00 00 01", false, 0, 0, false },
    { "CPostEffectsManager::SetFadeIn", "41 8B 00 89 81 6C 02 00 00 41 8B 40 04 89 81 70 02 00 00 41 8B 40 08 66 C7 81 4E 02 00 00 01 00", false, 0, 0, false },
    { "CPostEffectsManager::SetWorldFadeIn", "41 8B 00 89 81 5C 02 00 00 41 8B 40 04 89 81 60 02 00 00 41 8B 40 08 66 C7 81 4C 02 00 00 01 00", false, 0, 0, false },
    { "CSpecialEffects::HandleFadeEffectMessage", "48 83 EC 38 F3 0F 10 41 1C F3 0F 10 49 20 F3 0F 11 44 24 20 F3 0F 10 41 24", false, 0, 0, false },
    { "CInteractionGraph::RegisterTraversalEvents", "4C 89 44 24 18 57 48 83 EC 60 48 C7 44 24 20 FE FF FF FF 48 89 5C 24 70", false, 0, 0, false },
    // the door diagnostics (EA_DOORDIAG), GOG forms
    { "CAnimatedModel::DoAct(act, x)", "40 55 56 57 48 81 EC E0 01 00 00 48 C7 44 24 38 FE FF FF FF 48 89 9C 24 18 02 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 D0 01 00 00 49 8B E8 48 8B F2 48 8B D9", false, 0, 0, false },
    { "CAnimatedModel::DoAct(act)", "40 55 56 57 48 81 EC F0 01 00 00 48 C7 44 24 40 FE FF FF FF 48 89 9C 24 20 02 00 00", false, 0, 0, false },
    { "CAnimatedModel::DoActAndModify(a, b, c)", "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 20 49 8B E9 49 8B D8", false, 0, 0, false },
    { "CAnimatedModel::DoActAndModify(a, b)", "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 49 8B F0 48 8B D9 E8 ?? ?? ?? ??", false, 0, 0, false },
    { "CAnimationRuleSystem::DoAction", "48 89 5C 24 08 57 48 83 EC 20 48 8B F9 48 8B 49 40 48 8B DA E8 ?? ?? ?? ?? 48 8B 4F 40 48 8B D3 E8 ?? ?? ?? ?? 84 C0 74 ?? 48 8B 4F 40 E8 ?? ?? ?? ?? B0 01 48 8B 5C 24 30 48 83 C4 20 5F C3 32 C0", false, 0, 0, false },
    { "NDeployWreckingBall::ReleaseWreckingBall", "48 8B C4 55 57 41 54 41 55 41 56 48 8D 68 C8 48 81 EC 10 01 00 00 48 C7 45 90 FE FF FF FF 48 89 58 18 48 89 70 20 0F 29", false, 0, 0, false },
    // more than four wheels (CVehicle::SetPropertiesPhysicsResources, CPhysicsVehicleChassis::SetNbWheels / SetNbAxles), GOG forms
    { "CVehicle::SetPropertiesParts", "48 8B C4 55 56 57 41 54 41 55 41 56 41 57 48 81 EC 60 01 00 00 48 C7 44 24 50 FE FF FF FF", false, 0, 0, false },
    { "CPhysicsVehicleChassis::CPhysicsVehicleChassis", "4C 8B DC 57 48 83 EC 70 48 C7 44 24 30 FE FF FF FF 49 89 5B 10 49 89 73 18", false, 0, 0, false },
    { "CPhysicsVehicleChassis::SetNbWheels", "40 56 57 41 54 48 83 EC 40 48 C7 44 24 30 FE FF FF FF 48 89 5C 24 68 48 89 6C 24 70 0F B6 F2 48 8B F9 0F B6 81 81 04 00 00", false, 0, 0, false },
    { "CPhysicsVehicleChassis::SetNbAxles", "40 56 57 41 54 48 83 EC 40 48 C7 44 24 30 FE FF FF FF 48 89 5C 24 68 48 89 6C 24 70 0F B6 F2 48 8B F9 0F B6 81 82 04 00 00", false, 0, 0, false },
    // our trucks on the road (convoy/road.h); both forms fit GOG and Steam
    { "...::ResolveEntitiesCompositionCritical", "48 89 5C 24 10 48 89 74 24 18 57 48 83 EC 20 48 8B 49 68", false, 0, 0, false },
    { "...::ResolveEntityMappingCritical", "4D ?? ?? 4C 8D 41 70 E9", false, 0, 0, false },
    { "CSpawnedEntityHandler::ApplyExportedEntityDependencies", "4C 89 44 24 18 55 41 56 48 83 EC 58 48 8B 81 A8 01 00 00", false, 0, 0, false },
};
enum { SIG_LOCRAW = 0, SIG_GUIFILL, SIG_GARAGESTATE, SIG_XVMPRINT, SIG_XVMRAISE, SIG_XVMEXCSTR, SIG_RACETROPHYID, SIG_UPDATECACHED,
       SIG_UPDATECACHED_STEAM, SIG_TROPHYLOAD, SIG_TROPHYLOAD_STEAM, SIG_TROPHYRESET, SIG_TROPHYRESET_STEAM, SIG_ENABLETROPHY,
       SIG_ENABLETROPHY_STEAM, SIG_DESTRLOADPART, SIG_CREATEINSTANCE, SIG_DPMLOADPART, SIG_KFPRESIM, SIG_PFXCREATE, SIG_HKACTIVATE, SIG_PFXRESOURCE, SIG_MODELRESOURCE, SIG_GETMODEL, SIG_ENTRYEVAL, SIG_CLEARPATHEVAL, SIG_SCRIPTCONDEVAL, SIG_ENTERGRAPH, SIG_ACTIVATECOMP,
       SIG_ENTEREXIT, SIG_ENTERNODE, SIG_RULESETMOD, SIG_FADEOUT, SIG_WORLDFADEOUT, SIG_FADEIN, SIG_WORLDFADEIN, SIG_FADEEFFECT, SIG_TRAVERSALEVENTS, SIG_DOACT2, SIG_DOACT1, SIG_DOACTMOD3, SIG_DOACTMOD2, SIG_DOACTION, SIG_RELEASEBALL, SIG_SETPARTS, SIG_CHASSISCTOR, SIG_SETNBWHEELS, SIG_SETNBAXLES, SIG_ROADCARS, SIG_CARFILE, SIG_CARNEEDS, SIG_COUNT };
// Diagnostic signatures: looked for only in the builds that use them.
static bool IsDiagSig(int i) {
    switch (i) {
    case SIG_DESTRLOADPART: case SIG_CREATEINSTANCE: case SIG_DPMLOADPART: case SIG_KFPRESIM: case SIG_PFXCREATE: case SIG_HKACTIVATE:
    case SIG_GETMODEL: case SIG_RELEASEBALL: return !EA_MINEDIAG;
    case SIG_ENTRYEVAL: case SIG_CLEARPATHEVAL: case SIG_SCRIPTCONDEVAL: case SIG_ACTIVATECOMP: case SIG_ENTEREXIT:
    case SIG_FADEOUT: case SIG_WORLDFADEOUT: case SIG_FADEIN: case SIG_WORLDFADEIN: case SIG_FADEEFFECT: return !EA_ENTERDIAG;
    case SIG_ENTERGRAPH: case SIG_ENTERNODE: return !EA_ENTERDIAG && !EA_DOORDIAG;
    case SIG_DOACT2: case SIG_DOACT1: case SIG_DOACTMOD3: case SIG_DOACTMOD2: case SIG_DOACTION: return !EA_DOORDIAG;
    case SIG_XVMPRINT: case SIG_XVMRAISE: case SIG_XVMEXCSTR: return !EA_DEV;
    default: return false;
    }
}

// The Steam build (exe timestamp 0x5628A448) runs its code from the protector's sections, re-encoded: register-to-register
// instructions in the other ModRM direction (GOG `48 8B CB` mov rcx,rbx = Steam `48 89 D9`), no empty REX on prologue pushes,
// some constants hidden behind two instructions, a few junk bytes after jumps (analysis/steam/steam_forms.py rules). These are
// the Steam forms of the GOG patterns, each checked to match once on a dump of the running Steam game (2026-11-26 dump,
// 2026-12-17); tried when the GOG form is not found. The older "... its Steam form" rows above work the same way.
static const struct { int sig; const char* pattern; } g_steamForms[] = {
    { SIG_LOCRAW, "53 48 83 EC 30 4C 8B 41 28 89 D3 49 8B 40 08 80 78 49 00 75 ?? 39 50 18" },
    { SIG_GUIFILL, "48 89 E0 55 56 57 41 54 41 55 41 56 41 57 48 8D A8 38 FC FF FF 48 81 EC 90 04 00 00" },
    { SIG_RACETROPHYID, "56 57 41 54 41 55 41 56 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 89 5C 24 60 48 89 6C 24 68 49 89 D6 49 89 CC 41 81 F8 4A A7 4B C9" },
    { SIG_PFXRESOURCE, "55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 30 FF FF FF 48 81 EC D0 01 00 00 48 C7 45 F0 FE FF FF FF" },
    { SIG_MODELRESOURCE, "48 89 5C 24 10 57 48 83 EC 50 31 DB 48 89 CF 48 8B 0D ?? ?? ?? ?? 89 5C 24 30 48 85 C9 0F 84 ?? ?? ?? ?? 8B 84 24 88 00 00 00 49 89 D0" },
    { SIG_RULESETMOD, "53 48 83 EC 20 48 83 C1 10 44 89 C3 E8 ?? ?? ?? ?? 89 D9 ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? D3 E2 09 10 48 83 C4 20 5B C3" },
    // more than four wheels (2026-12-23)
    { SIG_SETPARTS, "48 89 E0 55 56 57 41 54 41 55 41 56 41 57 48 81 EC 60 01 00 00 48 C7 44 24 50 FE FF FF FF" },
    { SIG_CHASSISCTOR, "49 89 E3 57 48 83 EC 70 48 C7 44 24 30 FE FF FF FF 49 89 5B 10 49 89 73 18" },
    { SIG_SETNBWHEELS, "56 57 41 54 48 83 EC 40 48 C7 44 24 30 FE FF FF FF 48 89 5C 24 68 48 89 6C 24 70 0F B6 F2 48 89 CF 0F B6 81 81 04 00 00" },
    { SIG_SETNBAXLES, "56 57 41 54 48 83 EC 40 48 C7 44 24 30 FE FF FF FF 48 89 5C 24 68 48 89 6C 24 70 0F B6 F2 48 89 CF 0F B6 81 82 04 00 00" },
};
static const unsigned STEAM_EXE_TIMESTAMP = 0x5628A448u;
static bool g_steamFormsAllowed = false;    // scripts\steam_try.txt (see DllMain)
static const char* SteamFormOf(int sig) {
    if (!g_steamFormsAllowed) return nullptr;
    for (auto& f : g_steamForms) if (f.sig == sig) return f.pattern;
    return nullptr;
}

// Where the game's code is: .text on GOG. The Steam build has no .text: its protector renames every section and runs the
// code from them once decrypted (the dump: game code in .xpdata, more int3-padded code in .bss); there, every section of
// 1 MB or more whose first 16 MB hold thousands of int3 runs is scanned.
static uintptr_t g_scanStart[4], g_scanEnd[4];
static int g_scanRegions = 0;
static bool g_hasText = false;

static bool RangeReadable(uintptr_t p, size_t n) {
    uintptr_t end = p + n;
    while (p < end) {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery((LPCVOID)p, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT) return false;
        if (!(mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))
            || (mbi.Protect & PAGE_GUARD)) return false;
        p = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
    }
    return true;
}

static int SectionPaddingRuns(uintptr_t base, const IMAGE_SECTION_HEADER* sec) {
    size_t n = sec->Misc.VirtualSize < 0x1000000 ? sec->Misc.VirtualSize : 0x1000000;
    if (!RangeReadable(base + sec->VirtualAddress, n)) return -1;
    const uint8_t* p = (const uint8_t*)(base + sec->VirtualAddress);
    int runs = 0;
    __try {
        for (size_t k = 0; k + 4 <= n; k += 4)
            if (*(const uint32_t*)(p + k) == 0xCCCCCCCCu) runs++;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
    return runs;
}

static bool FindCodeRegions() {
    uintptr_t base = (uintptr_t)GetModuleHandleA(NULL);
    const IMAGE_NT_HEADERS64* nt = (const IMAGE_NT_HEADERS64*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew);
    const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    g_scanRegions = 0; g_hasText = false;
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++)
        if (memcmp(sec[i].Name, ".text", 5) == 0) {
            g_scanStart[0] = base + sec[i].VirtualAddress; g_scanEnd[0] = g_scanStart[0] + sec[i].Misc.VirtualSize;
            g_scanRegions = 1; g_hasText = true;
            return true;
        }
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections && g_scanRegions < 4; i++) {
        if (sec[i].Misc.VirtualSize < 0x100000 || SectionPaddingRuns(base, sec + i) < 1000) continue;
        if (!RangeReadable(base + sec[i].VirtualAddress, sec[i].Misc.VirtualSize)) continue;
        g_scanStart[g_scanRegions] = base + sec[i].VirtualAddress;
        g_scanEnd[g_scanRegions] = g_scanStart[g_scanRegions] + sec[i].Misc.VirtualSize;
        g_scanRegions++;
    }
    return g_scanRegions > 0;
}

static int ParsePattern(const char* pattern, unsigned char* bytes, bool* wild, int cap) {
    int len = 0;
    for (const char* c = pattern; *c && len < cap; ) {
        while (*c == ' ') c++;
        if (!*c) break;
        if (c[0] == '?') { wild[len] = true; bytes[len] = 0; len++; c += 2; continue; }
        unsigned int v = 0; sscanf_s(c, "%2x", &v); bytes[len] = (unsigned char)v; wild[len] = false; len++; c += 2;
    }
    return len;
}

// Every match of a pattern in the code regions, up to `cap` (the count goes on past it).
static int ScanAll(const unsigned char* bytes, const bool* wild, int len, uintptr_t* out, int cap) {
    int n = 0;
    for (int r = 0; r < g_scanRegions; r++) {
        const unsigned char* p = (const unsigned char*)g_scanStart[r];
        const unsigned char* end = (const unsigned char*)g_scanEnd[r] - len;
        __try {
            while (p <= end) {
                if (!wild[0]) {
                    p = (const unsigned char*)memchr(p, bytes[0], (size_t)(end - p) + 1);
                    if (!p) break;
                }
                int i = 1;
                for (; i < len; i++) if (!wild[i] && p[i] != bytes[i]) break;
                if (i == len) { if (n < cap) out[n] = (uintptr_t)p; if (++n > cap) return n; }
                p++;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
    }
    return n;
}

static int ScanAllPattern(const char* pattern, uintptr_t* out, int cap) {
    unsigned char bytes[256]; bool wild[256];
    int len = ParsePattern(pattern, bytes, wild, 256);
    return ScanAll(bytes, wild, len, out, cap);
}

static bool ScanBytes(const unsigned char* bytes, const bool* wild, int len, GameSignature& sig) {
    uintptr_t hit = 0;
    sig.matches = ScanAll(bytes, wild, len, &hit, 1);
    sig.resolved = sig.matches == 1 ? hit : 0;
    return sig.matches == 1;
}

static bool ScanPatternText(GameSignature& sig, const char* pattern) {
    unsigned char bytes[128]; bool wild[128]; int len = 0;
    len = ParsePattern(pattern, bytes, wild, 128);
    sig.alreadyHooked = false;
    if (ScanBytes(bytes, wild, len, sig)) return true;
    if (sig.matches != 0 || len < 12) return false;
    bytes[0] = 0xE9; wild[0] = false;
    for (int i = 1; i < 5; i++) wild[i] = true;
    if (!ScanBytes(bytes, wild, len, sig)) return false;
    sig.alreadyHooked = true;
    return true;
}

// GOG form first, then the Steam form when there is one and the GOG form matched nothing.
static bool g_sigSteamForm[SIG_COUNT];
static bool ScanPattern(GameSignature& sig, const char* steamForm) {
    if (ScanPatternText(sig, sig.pattern) || sig.matches || !steamForm) return sig.matches == 1;
    return ScanPatternText(sig, steamForm);
}

// Jenkins lookup3 hashlittle, seed 0 -- the engine's string hash.
static uint32_t Jenkins(const char* str) {
    const uint8_t* k = (const uint8_t*)str; uint32_t length = (uint32_t)strlen(str);
    uint32_t a, b, c; a = b = c = 0xDEADBEEF + length;
    #define ROT(x, n) (((x) << (n)) | ((x) >> (32 - (n))))
    while (length > 12) {
        a += k[0] | (k[1] << 8) | (k[2] << 16) | ((uint32_t)k[3] << 24);
        b += k[4] | (k[5] << 8) | (k[6] << 16) | ((uint32_t)k[7] << 24);
        c += k[8] | (k[9] << 8) | (k[10] << 16) | ((uint32_t)k[11] << 24);
        a -= c; a ^= ROT(c, 4); c += b;  b -= a; b ^= ROT(a, 6);  a += c;
        c -= b; c ^= ROT(b, 8); b += a;  a -= c; a ^= ROT(c, 16); c += b;
        b -= a; b ^= ROT(a, 19); a += c; c -= b; c ^= ROT(b, 4);  b += a;
        length -= 12; k += 12;
    }
    switch (length) {
    case 12: c += (uint32_t)k[11] << 24; [[fallthrough]];
    case 11: c += k[10] << 16; [[fallthrough]];
    case 10: c += k[9] << 8; [[fallthrough]];
    case 9:  c += k[8]; [[fallthrough]];
    case 8:  b += (uint32_t)k[7] << 24; [[fallthrough]];
    case 7:  b += k[6] << 16; [[fallthrough]];
    case 6:  b += k[5] << 8; [[fallthrough]];
    case 5:  b += k[4]; [[fallthrough]];
    case 4:  a += (uint32_t)k[3] << 24; [[fallthrough]];
    case 3:  a += k[2] << 16; [[fallthrough]];
    case 2:  a += k[1] << 8; [[fallthrough]];
    case 1:  a += k[0]; break;
    case 0:  return c;
    }
    c ^= b; c -= ROT(b, 14); a ^= c; a -= ROT(c, 11); b ^= a; b -= ROT(a, 25);
    c ^= b; c -= ROT(b, 16); a ^= c; a -= ROT(c, 4);  b ^= a; b -= ROT(a, 14);
    c ^= b; c -= ROT(b, 24);
    #undef ROT
    return c;
}

// ------------------------ the motorcycle, the horn, the War Rig's tanker --
#ifndef EA_PERF
#define EA_PERF 0                                        // (test builds)
#endif
#include "perf.h"
#include "moto/moto.h"
#include "horn/horn.h"
#ifndef TANKER_LOG
#define TANKER_LOG 0                                     // (test builds)
#endif
#include "hitch/tanker.h"
#include "convoy/road.h"
#include "convoy/again.h"
#define EA_SOUNDLOG 0
#define PAINT_LOG 0                                      // (test builds)
#include "paint/paint.h"
#include "paint/select.h"

static void GameFolder(char (&path)[MAX_PATH], const char* file) {
    GetModuleFileNameA(NULL, path, MAX_PATH);
    if (char* s = strrchr(path, '\\')) s[1] = 0;
    strcat_s(path, file);
}
// scripts\EnhancedArchangels.ini, [section]: Key = one letter or digit, or a virtual key code as 0x..; None or 0 = off (0 here). No file or line = usual
static int IniKey(const char* section, const char* usual) {
    char path[MAX_PATH], v[32]; GameFolder(path, "scripts\\EnhancedArchangels.ini");
    GetPrivateProfileStringA(section, "Key", usual, v, sizeof v, path);
    if (char* c = strpbrk(v, " \t;")) *c = 0;
    const int key = !v[1] && isalnum((unsigned char)v[0]) && v[0] != '0' ? toupper((unsigned char)v[0]) : _strnicmp(v, "0x", 2) ? 0 : (int)strtol(v, nullptr, 16);
    return key <= 0 || key > 0xFE ? 0 : key;
}
#if EA_ROADTEST
// which model each model instance was made of, by the instance's address (both CModelInstanceManager::CreateInstance)
static struct ModelMade { void* volatile inst; char name[60]; } g_made[16384];
static void ModelMadeNote(void* inst, const char* name, uint32_t hash) {
    if (!inst) return;
    for (uint32_t i = (uint32_t)((uintptr_t)inst >> 4) * 2654435761u >> 18, n = 0; n < 64; n++, i = (i + 1) & 16383) {
        void* was = g_made[i].inst; if (was && was != inst) continue;
        if (!was && InterlockedCompareExchangePointer(&g_made[i].inst, inst, nullptr) && g_made[i].inst != inst) continue;
        if (name) { const char* s = strrchr(name, '/'); snprintf(g_made[i].name, sizeof g_made[i].name, "%s", s ? s + 1 : name); } else snprintf(g_made[i].name, sizeof g_made[i].name, "#%08X", hash);
        return;
    }
}
static const char* ModelMadeOf(void* inst) {
    for (uint32_t i = (uint32_t)((uintptr_t)inst >> 4) * 2654435761u >> 18, n = 0; n < 64; n++, i = (i + 1) & 16383) if (g_made[i].inst == inst) return g_made[i].name;
    return "?";
}
typedef void* (*CreateByHashFn)(void*, unsigned, const void*, bool, bool, int, bool); static CreateByHashFn CreateByHash_orig;
static void* CreateByHash_hook(void* self, unsigned hash, const void* m, bool a, bool b, int c, bool e) { void* r = CreateByHash_orig(self, hash, m, a, b, c, e); ModelMadeNote(r, nullptr, hash); return r; }
typedef void* (*CreateByNameFn)(void*, const void*, const void*, bool, bool, int, bool, int); static CreateByNameFn CreateByName_orig;
static void* CreateByName_hook(void* self, const void* s, const void* m, bool a, bool b, int c, bool e, int f) {
    void* r = CreateByName_orig(self, s, m, a, b, c, e, f); const uint8_t* p = (const uint8_t*)s;
    ModelMadeNote(r, *(const size_t*)(p + 0x18) >= 16 ? *(const char* const*)p : (const char*)p, 0); return r;
}
// his body: each part's model, visible, opacity; the size of his pose; once for each driver all bones (model space, as the pose has them)
static void BodyLog(uint8_t* who) {
    uint8_t* am = who + 0x1B20; char line[900]; int n = 0;
    for (int k = 0; k < 16; k++) if (uint8_t* inst = *(uint8_t**)(am + 0xB60 + 8 * k))
        n += snprintf(line + n, sizeof line - n, " | %d %s vis %d op %.2f", k, ModelMadeOf(inst), ((bool (*)(void*))0x1400E9F10)(inst), ((float (*)(void*))0x140210230)(inst));
    LogLine("body %p:%s", who, line);
    n = 0;                                               // the models themselves: address and size of the mesh
    for (int k = 0; k < 16; k++) if (uint8_t* inst = *(uint8_t**)(am + 0xB60 + 8 * k)) if (uint8_t* model = *(uint8_t**)(inst + 0x108)) {
        const float* b = ((const float* (*)(void*))0x140570560)(model); n += snprintf(line + n, sizeof line - n, " | %d %p type %d, %.2f %.2f %.2f to %.2f %.2f %.2f", k, model, ((unsigned short (*)(void*))0x140869A70)(model), b[0], b[1], b[2], b[3], b[4], b[5]);
    } else n += snprintf(line + n, sizeof line - n, " | %d NO MODEL", k);
    LogLine("mesh %p:%s", who, line);
    uint8_t* prod = *(uint8_t**)(*(uint8_t**)(who + 0x1C30) + 0x88); uint8_t** pose = *(uint8_t***)(prod + 0x38); const int bones = *(int*)(pose[0] + 0x30);
    const float* q = (const float*)pose[3]; float lo[3] = { 9e9f, 9e9f, 9e9f }, hi[3] = { -9e9f, -9e9f, -9e9f }; int bad = 0;
    for (int i = 0; i < bones && i < 400; i++) for (int k = 0; k < 3; k++) { const float x = q[12 * i + k]; if (!(fabsf(x) < 1e4f)) { bad++; continue; } lo[k] = fminf(lo[k], x); hi[k] = fmaxf(hi[k], x); }
    LogLine("body %p: state %p, %d bones from %.2f %.2f %.2f to %.2f %.2f %.2f, %d bad", who, prod, bones, lo[0], lo[1], lo[2], hi[0], hi[1], hi[2], bad);
    static uint8_t* done[6]; static int dones; for (int i = 0; i < dones; i++) if (done[i] == who) return; if (dones == 6) return;
    static ULONGLONG first; static uint8_t* of; if (of != who) { of = who; first = GetTickCount64(); return; } if (GetTickCount64() - first < 1500) return;      // not in his first moment
    done[dones++] = who;
    for (int i = 0; i < bones && i < 400; i += 4) { n = 0; for (int k = i; k < i + 4 && k < bones; k++) { const float* b = q + 12 * k; n += snprintf(line + n, sizeof line - n, " ; %d %.3f %.3f %.3f %.4f %.4f %.4f %.4f", k, b[0], b[1], b[2], b[4], b[5], b[6], b[7]); } LogLine("bones %p%s", who, line); }
}
// tests (GOG): who drives each car the AI has: where he is in its frame, is he shown, which parts of his body there are ('+' shown, '-' hidden, '.' none)
static void DriverLog() {
    static ULONGLONG next; const ULONGLONG now = GetTickCount64(); if (now < next || !paint::A || paint::A->stamp != 0x566520B2) return; next = now + 2000;
    __try {
        const uint8_t* m = *(const uint8_t* const*)paint::A->Cars; if (!m) return;
        uint8_t* const* list = *(uint8_t* const* const*)(m + 0x2A0); const int n = *(const int*)(m + 0x2A8); int said = 0;
        for (int i = 0; list && i < n && i < 1024 && said < 4; i++) {
            uint8_t* car = list[i]; if (!car || !((bool (*)(void*))paint::A->IsAI)(car)) continue;
            void* sp[2] = {}; ((void* (*)(void*, void*, bool))0x1405A7B20)(car, sp, false);                 // CVehicle::GetDriver
            if (sp[1]) InterlockedDecrement((volatile long*)((uint8_t*)sp[1] + 8));
            const uint8_t* who = (const uint8_t*)sp[0]; if (!who) continue;
            const float *c = (const float*)(car + 0x208), *q = (const float*)(who + 0x1D8); const float d[3] = { q[12] - c[12], q[13] - c[13], q[14] - c[14] }; float at[3];
            for (int k = 0; k < 3; k++) at[k] = d[0] * c[4 * k] + d[1] * c[4 * k + 1] + d[2] * c[4 * k + 2];
            char parts[17] = {}; const uint8_t* am = who + 0x1B20; for (int k = 0; k < 16; k++) parts[k] = !*(void* const*)(am + 0xB60 + 8 * k) ? '.' : am[0xBE0 + k] ? '+' : '-';
            LogLine("driver: car %p%s, his %p at %.2f %.2f %.2f of it, flags %02X, parts %s", car, moto::Of(car) && moto::Of(car)->is == 1 ? " (MOTORCYCLE)" : "", who, at[0], at[1], at[2], who[0x430], parts); said++; BodyLog((uint8_t*)who);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { LogLine("driver: fault"); next = ~0ull; }
}
#endif
#if EA_ROADTEST
// how big the territories are (Pablo, 2026-12-26): one letter for each 200 m of -14 .. 14 km, once, 30 s after the start
static void AreaLog() {
    static bool done; static ULONGLONG first; if (done || !paint::A) return; if (!first) first = GetTickCount64(); if (GetTickCount64() - first < 30000) return; done = true;
    static uint32_t ids[26]; int n = 0;
    __try { for (int z = -14000; z <= 14000; z += 200) { char line[160]; int c = 0; for (int x = -14000; x <= 14000; x += 200) { const float p[3] = { (float)x, 400.f, (float)z }; const uint32_t t = paint::Territory(p); int i = 0; while (i < n && ids[i] != t) i++; if (i == n && n < 26) ids[n++] = t; line[c++] = i < 26 ? (char)('A' + i) : '?'; } line[c] = 0; LogLine("area %d %s", z, line); }
        for (int i = 0; i < n; i++) LogLine("area %c = %08X", 'A' + i, ids[i]); } __except (EXCEPTION_EXECUTE_HANDLER) { LogLine("area: fault"); }
}
#endif
static void EveryFrame() {
#if EA_PERF
    perf::Frame(LogLine);
#endif
    { PERF(HORN); horn::Frame(); }
    { PERF(TANKER); tanker::Frame(); again::Frame(moto::g_max); }
    { PERF(BIKES); moto::Each([](uint8_t* v) { paint::Seen(v); }); }
    { PERF(PAINT); paint::Frame(); }
    road::Frame();
#if PAINT_LOG
    paint::Map();
#endif
#if EA_ROADTEST
    road::TestFrame();
    DriverLog();
#endif
}
static void InstallHorn() {
    const int key = IniKey("Horn", "H");
    if (!key || !moto::A) { LogLine("horn: off (%s)", moto::A ? "no key in EnhancedArchangels.ini" : "unknown game version"); return; }
    horn::g_key = key;
    horn::Init(LogLine, moto::A->PlayerVehicle);
}
static void InstallPaint() {
    char path[MAX_PATH]; GameFolder(path, "scripts\\EnhancedArchangels.ini");
    paint::Init(LogLine, Jenkins, moto::A ? moto::A->stamp : 0, IniKey("Paint", "P"), path);
    paint::Screen(Jenkins);
}
static void InstallTanker() {
    char path[MAX_PATH]; GameFolder(path, "dropzone\\editor\\entities\\a00\\exported\\a00_vehicle_empty_wartanker.ee");
    tanker::Init(LogLine, Jenkins, IniKey("Tanker", "T"), path);
    char ini[MAX_PATH]; GameFolder(ini, "scripts\\EnhancedArchangels.ini");
    tanker::g_convoyTank = GetPrivateProfileIntA("Tanker", "Convoys", 1, ini) != 0; LogLine("tanker: in convoys %s", tanker::g_convoyTank ? "yes" : "no");
}

#if EA_ROADTEST
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")
// tests (GOG): the pose update's crash of enemybike1, whose animation it was; then a small dump beside the logs
static LONG CALLBACK PoseCrash(EXCEPTION_POINTERS* e) {
    static LONG once; const CONTEXT& c = *e->ContextRecord;
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || c.Rip < 0x1407D0410 || c.Rip > 0x1407D0790 || InterlockedExchange(&once, 1)) return EXCEPTION_CONTINUE_SEARCH;
    __try {
        const uint64_t* sp = (const uint64_t*)c.Rsp; const uint8_t* producer = (const uint8_t*)sp[0xD0 / 8];
        LogLine("pose crash: producer %p, control %p, binding %p, animation %p, layer at %llX, control %llu of %llu", producer, (void*)c.R12, (void*)c.R13, (void*)c.Rsi, sp[0x38 / 8], c.Rbp, c.R15);
        const uint64_t* q = (const uint64_t*)c.R13; LogLine("pose crash: binding %llX %llX %llX %llX %llX %llX", q[0], q[1], q[2], q[3], q[4], q[5]);
        q = (const uint64_t*)c.Rsi; LogLine("pose crash: animation %llX %llX %llX %llX %llX %llX", q[0], q[1], q[2], q[3], q[4], q[5]);
        const uint8_t* pose = *(const uint8_t* const*)(producer + 0x38); LogLine("pose crash: skeleton %.40s, %d bones", *(const char* const*)(*(const uint8_t* const*)pose + 0x10), *(const int*)(*(const uint8_t* const*)pose + 0x20));
    } __except (EXCEPTION_EXECUTE_HANDLER) { LogLine("pose crash: no more to read"); }
    char path[MAX_PATH]; GameFolder(path, "scripts\\EnhancedArchangels_pose.dmp");
    HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION x = { GetCurrentThreadId(), e, FALSE };
        const BOOL ok = MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), f, (MINIDUMP_TYPE)(MiniDumpWithIndirectlyReferencedMemory | MiniDumpWithDataSegs), &x, nullptr, nullptr);
        CloseHandle(f); LogLine("pose crash: dump %s", ok ? "written" : "failed");
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif
static bool IsOwnContainer(const char* container);       // is it in g_cars
static void InstallRoad() {
#if EA_ROADTEST
    AddVectoredExceptionHandler(1, PoseCrash);
    if (moto::A && moto::A->stamp == 0x566520B2) {
        MH_STATUS a = MH_CreateHook((LPVOID)0x140718A70, (LPVOID)CreateByHash_hook, (LPVOID*)&CreateByHash_orig), b = MH_CreateHook((LPVOID)0x140718AE0, (LPVOID)CreateByName_hook, (LPVOID*)&CreateByName_orig);
        if (a == MH_OK) a = MH_EnableHook((LPVOID)0x140718A70); if (b == MH_OK) b = MH_EnableHook((LPVOID)0x140718AE0); LogLine("model names: %s, %s", MH_StatusToString(a), MH_StatusToString(b));
    } else LogLine("model names: no");
#endif
    char ini[MAX_PATH], folder[MAX_PATH]; GameFolder(ini, "scripts\\EnhancedArchangels.ini"); GameFolder(folder, "");
    road::g_people = GetPrivateProfileIntA("Convoys", "People", 20, ini);
#if EA_ROADTEST
    road::g_usualFirst = GetPrivateProfileIntA("Tests", "UsualPeople", 0, ini);
#endif
    road::Init(LogLine, Jenkins, g_sigs[SIG_ROADCARS].resolved, g_sigs[SIG_CARFILE].resolved, GetPrivateProfileIntA("Road", "Trucks", 1, ini) != 0,
        EA_ROADTEST ? GetPrivateProfileIntA("Road", "Test", 0, ini) : 0, folder, IsOwnContainer,
        road::FindGame(moto::A ? moto::A->stamp : 0),                      // ResolveConvoysCompositionCritical
        GetPrivateProfileIntA("Motorcycles", "Convoys", 0, ini) != 0, GetPrivateProfileIntA("Motorcycles", "Road", 25, ini), GetPrivateProfileIntA("Tests", "ConvoyLeader", 0, ini),
        GetPrivateProfileIntA("Convoys", "Trucks", 1, ini) != 0, g_sigs[SIG_CARNEEDS].resolved);
    paint::g_enemys = road::LeaderPaint;
    again::Init(LogLine, moto::A ? moto::A->stamp : 0, GetPrivateProfileIntA("Tests", "ConvoyAgain", -1, ini));
}

// ------------------------------------------------------------ text table --
struct ModText { const char* key; const char* text; uint32_t id; };
static ModText g_texts[] = {
    { "gui_archangel_crusader_of_torments_name", "Crusader of Torments", 0 },
    { "gui_archangel_crusader_of_torments_desc",
      "Behold the Crusader of Torments! Rammer and plate from grille to tail, she marches on the heathen convoys "
      "and they break against her like dust against the Angel. No boarder dares her, no blade reaches her.", 0 },
    { "gui_archangel_skull_collector_name", "Skull Collector", 0 },
    { "gui_archangel_skull_collector_desc",
      "Swifter than a dying scream, the Skull Collector swallows the long road in one breath and leaves only trophies "
      "behind. None climbs aboard her... but mind the curves, for she forgives none.", 0 },
    { "gui_archangel_noble_vagrant_name", "Noble Vagrant", 0 },
    { "gui_archangel_noble_vagrant_desc",
      "The Noble Vagrant wanders where no road dares. Sand, rock or ruin, she dances over it all with the grace of "
      "the blessed, humble of engine yet sure of every step.", 0 },
    { "gui_archangel_penitent_stalker_name", "Penitent Stalker", 0 },
    { "gui_archangel_penitent_stalker_desc",
      "The Penitent Stalker hides her holy shape beneath the colors of the waste. Up on her tall springs she creeps "
      "through dune and scrub, waits in silence, then strikes like thunder with a heart full of faith.", 0 },
    // Stank Gum's war party cars in the vehicle collection (race_trophies.xlsc). Model 001 of each class keeps the
    // vanilla tag as its trophy id; model 002 gets its own id through the GetRaceTrophyId hook below.
    { "gastown_light_name", "Tweak Rod", 0 },
    { "gastown_light_desc",
      "Tweak Rods roam the Wasteland in small groups looking for scavenging opportunities. "
      "\"Tweaks, go in and stick 'em with your rods!\" A light vehicle, but tougher than most.", 0 },
    { "gastown_scutterbug_name", "Scutterbug", 0 },
    { "gastown_scutterbug_desc",
      "Scutterbugs roam the Wasteland in small groups looking for scavenging opportunities. They are fast but easy to defeat. "
      "\"Bugs, creep away and bring me their skin!\"", 0 },
    { "gastown_medium_name", "Hardbody", 0 },
    { "gastown_medium_desc",
      "The Hardbody is a medium-sized assault vehicle unique to Stank Gum's war party. "
      "\"Crack down Hardbodies, crack every bone! Grind all to dust and scatter them about the Wasteland!\"", 0 },
    { "gastown_killcart_name", "Killcart", 0 },
    { "gastown_killcart_desc",
      "The Killcart is a medium-sized assault vehicle unique to Stank Gum's war party. Fast and deadly, but lightly armored. "
      "\"Take them to the bloodied deathbed and peel their very eyelids!\"", 0 },
    { "gastown_heavy_name", "Intruder", 0 },
    { "gastown_heavy_desc",
      "The Intruder is a feared heavy assault vehicle unique to Stank Gum's war party. "
      "\"Intruder, intrude. Force yourself inside and destroy all you see!\"", 0 },
    { "gastown_processor_name", "Processor", 0 },
    { "gastown_processor_desc",
      "The Processor is a feared heavy assault vehicle unique to Stank Gum's war party. It packs a heavy punch, but has no armor. "
      "\"Processor, mangle them and spit them out.\"", 0 },
    // The Grime Reaper in the vehicle collection (race_trophies.xlsc row grime_reaper).
    { "grime_reaper_name", "Grime Reaper", 0 },
    { "grime_reaper_desc",
      "A bone-white relic of the old world, dug out of the sand and fitted for the end of it. Twin burners in its nose spit "
      "fire at whatever stands in its way. They say it smells of grave dust and guzzoline.", 0 },
    // Stank Gum's own car, whole, in the vehicle collection (row big_chief_chariot); the crashed one stays the game's.
    { "big_chief_chariot_name", "Big Chief Chariot", 0 },
    { "big_chief_chariot_desc",
      "The chariot Stank Gum rode into the Gastown races, whole again and painted for war. Fire spits from its flanks and "
      "mines roll off its tail for whoever dares to follow.", 0 },
    // Scrotus's Land Mover in the vehicle collection (row land_mover), from the game's own drivable debug spawn.
    { "land_mover_name", "Land Mover", 0 },
    { "land_mover_desc",
      "Scrotus's rolling fortress: sixty tons of iron, plough and tanks, a throne on top and a car for a hood ornament. "
      "Nothing on the road is too heavy to push aside.", 0 },
    // the truck wreck (backlog 38) on the garage's Dune Vessel Carrier with a third axle
    { "wreck_truck_name", "Rustlung", 0 },
    { "wreck_truck_desc", "Dug out of the sand that buried her, six wheels under a dead truck's bones. She coughs black smoke and rust, "
      "but she still breathes.", 0 },
    { "war_rig_name", "War R.I.P.", 0 },
    { "war_rig_desc", "Here lies the War Rig. Rest In Guzzoline. Three V8s, a plough for a jaw, blades on all six wheels and fire from both flanks.", 0 },
    // the game's unused motorcycle, ridden (moto/moto.h)
    { "motorcycle_name", "Vicious Cycle", 0 },
    { "motorcycle_desc", "Two wheels, no doors and nothing to hide behind. She throws you off, you climb back on, she throws you off again. "
      "Round and round it goes.", 0 },
    // the cab-over truck (tools/carbodies/build_canal.py)
    { "canal_truck_name", "Skullbox", 0 },
    { "canal_truck_desc", "A box of bone and iron on six wheels. Flat face, a V8 forced through her grille and a slot cut in the back of her skull to shoot whoever follows. "
      "She does not cut the wind, she beats it flat.", 0 },
};
static const int TEXT_COUNT = sizeof(g_texts) / sizeof(g_texts[0]);
static volatile LONG g_textHits[TEXT_COUNT];

typedef const char* (*LocRawFn)(void* locator, uint32_t id);
static LocRawFn LocRaw_orig = nullptr;

// The collection's hint box shows the text "<trophy id>_hint" of a car not collected yet; Stank Gum's cars have none in the game's
// texts (an empty box). They get the Scrapulance's, "Find and return this vehicle to a Stronghold...", in the game's language.
static const char* const HINT_CARS[] = { "gastown_light_hint", "gastown_scutterbug_hint", "gastown_medium_hint", "gastown_killcart_hint",
                                         "gastown_heavy_hint", "gastown_processor_hint" };
static const int HINT_COUNT = sizeof(HINT_CARS) / sizeof(HINT_CARS[0]);
static uint32_t g_hintIds[HINT_COUNT], g_hintLike;
static volatile LONG g_hintHits[HINT_COUNT];

static const char* LocRaw_hook(void* locator, uint32_t id) {
    char* room; const char* colour; uint32_t car;
    { PERF(TEXT); car = paint::NameOf(id, &room, &colour); }
    if (car) { paint::Join(room, LocRaw_hook(locator, car), colour); return room; }      // the selection screen: name - colour
    for (int i = 0; i < HINT_COUNT; i++) {
        if (g_hintIds[i] != id || !g_hintLike) continue;
        const char* t = LocRaw_orig(locator, g_hintLike);
        if (InterlockedIncrement(&g_hintHits[i]) == 1) LogLine("text served: %s = \"%s\"", HINT_CARS[i], t ? t : "(null)");
        return t;
    }
    for (int i = 0; i < TEXT_COUNT; i++) {
        if (g_texts[i].id == id) {
            if (InterlockedIncrement(&g_textHits[i]) == 1) LogLine("text served: %s", g_texts[i].key);
            return g_texts[i].text;
        }
    }
    return LocRaw_orig(locator, id);
}

// ------------------------------------------------- garage screen limit --
// CGarageState keeps the Archangels in a std::vector<SArchetype> (0x64 bytes
// each, begin/end at +0x148/+0x150) -- that part grows fine -- but the garage
// screen's copy is a FIXED array SGuiArchetype[16] (0xA0 each) at +0x170.
// FUN_140272090, the upgrade menu's GUI update, sets the menu count to the
// vector size and calls SetArchetypeGuiData for every entry with no clamp, so
// entries 17+ overwrite +0xB70 (the selected-archetype pointer, dereferenced
// right after) and +0xB80: a crash as soon as the garage opens with more than
// 16 Archangels. Checked in Ghidra (2026-09-24): no other code writes that
// array -- CForceArchetype::HandleEvent and CVehicleModule::GetNrArchetypes
// only search/count the vector, CGarageState::UpdateGuiData only reads +0xB70.
//
// The GUI scripts of the garage and of the Collectibles page do not read the
// vector: their Game.GetNrArchetypes / GetArchetype(i) read the GUI data block
// this function fills (count byte at +0x3709, SGuiArchetype* at +0x3710). And
// they run INSIDE this function, so 0.2.0's trick (shortening the vector for
// the whole call) also hid the new Archangels from both screens.
//
// Fix (0.3.0): replace the fill block in place (0x1402723DE-0x140272468:
// count, array pointer, selected entry, SetArchetypeGuiData loop) with a call
// to FillArchangelGui, which fills a bigger array of our own when there are
// more than 16 Archangels, points the GUI block at it, and keeps the stock
// array (the first 16) up to date for any code that still reads it.
static const int GUI_ARCHANGEL_SLOTS = 16, ARCHETYPE_SIZE = 0x64, GUI_ARCHETYPE_SIZE = 0xA0, MAX_ARCHANGELS = 64;
static void** g_garageStateVar = nullptr;
typedef void (*SetArchetypeGuiDataFn)(void* garageState, const void* archetype, void* guiArchetype);
static SetArchetypeGuiDataFn SetArchetypeGuiData = nullptr;
static uint8_t g_guiArchetypes[MAX_ARCHANGELS * GUI_ARCHETYPE_SIZE];
static volatile LONG g_bigListLogged = 0;

static bool g_bonusReady = false;
static void UpdateArchangelBonus();

static void FillArchangelGui(uint8_t* gui) {
    if (g_bonusReady) UpdateArchangelBonus();   // the pause menu stops UpdatePostSim, the garage screen still fills
    uint8_t* gs = (uint8_t*)*g_garageStateVar;          // non-null: checked by the game just before
    uint8_t* begin = *(uint8_t**)(gs + 0x148);
    uint8_t* end = *(uint8_t**)(gs + 0x150);
    int n = begin ? (int)((end - begin) / ARCHETYPE_SIZE) : 0;
    if (n > MAX_ARCHANGELS) n = MAX_ARCHANGELS;
    for (int i = 0; i < n && i < GUI_ARCHANGEL_SLOTS; i++)
        SetArchetypeGuiData(gs, begin + i * ARCHETYPE_SIZE, gs + 0x170 + i * GUI_ARCHETYPE_SIZE);
    uint8_t* list = gs + 0x170;
    if (n > GUI_ARCHANGEL_SLOTS) {
        for (int i = 0; i < n; i++)
            SetArchetypeGuiData(gs, begin + i * ARCHETYPE_SIZE, g_guiArchetypes + i * GUI_ARCHETYPE_SIZE);
        list = g_guiArchetypes;
        if (InterlockedIncrement(&g_bigListLogged) == 1)
            LogLine("garage/collectibles screens: %d Archangels, served from the extended list", n);
    }
    gui[0x3709] = (uint8_t)n;
    *(uint8_t**)(gui + 0x3710) = list;
    *(uint8_t**)(gui + 0x3718) = *(void**)(gs + 0xB70) ? gs + 0xB80 : nullptr;
}

// Offsets from the g_GarageState load (0x1402723A2) in the GOG build. The call to SetArchetypeGuiData (followed by inc edi) and
// the loop's end (jl back, then mov rcx,[rip+x]) are looked for: GOG +0xB3 / +0xC7, Steam +0xBE / +0xD2.
static const int FILL_START = 0x3C;
static const int FILL_MAX = 0x100;
static int FILL_CALL = 0, FILL_END = 0;

static bool InstallGuiFillPatch(uintptr_t site) {
    static const uint8_t countWrite[] = { 0x41, 0x88, 0x94, 0x24, 0x09, 0x37, 0x00, 0x00 };   // mov [r12+3709h],dl
    static const uint8_t afterLoop[] = { 0x48, 0x8B, 0x0D };                                  // mov rcx,[rip+x]
    uint8_t* p = (uint8_t*)site;
    for (int k = FILL_START; k < FILL_MAX - 7 && !FILL_CALL; k++)
        if (p[k] == 0xE8 && p[k + 5] == 0xFF && p[k + 6] == 0xC7) FILL_CALL = k;                // call ...; inc edi
    for (int k = FILL_CALL; FILL_CALL && k < FILL_MAX - 5 && !FILL_END; k++)
        if (p[k] == 0x7C && memcmp(p + k + 2, afterLoop, sizeof(afterLoop)) == 0) FILL_END = k + 2;   // jl loop
    if (memcmp(p + FILL_START, countWrite, sizeof(countWrite)) != 0 || !FILL_CALL || !FILL_END || FILL_END - FILL_START > 0xA0) {
        LogLine("  fill block does not look as expected, not patched");
        return false;
    }
    SetArchetypeGuiData = (SetArchetypeGuiDataFn)(site + FILL_CALL + 5 + *(int32_t*)(p + FILL_CALL + 1));
    uint8_t code[0xA0];
    const int size = FILL_END - FILL_START;
    memset(code, 0xCC, sizeof(code));
    int k = 0;
    const uint8_t pre[] = { 0x49, 0x8B, 0xCC,              // mov rcx, r12
                            0x48, 0x83, 0xEC, 0x20,        // sub rsp, 20h (rsp stays 16-aligned)
                            0x48, 0xB8 };                  // mov rax, imm64
    memcpy(code + k, pre, sizeof(pre)); k += sizeof(pre);
    uint64_t fn = (uint64_t)&FillArchangelGui; memcpy(code + k, &fn, 8); k += 8;
    const uint8_t post[] = { 0xFF, 0xD0,                   // call rax
                             0x48, 0x83, 0xC4, 0x20,       // add rsp, 20h
                             0xE9 };                       // jmp rel32 -> end of the old loop
    memcpy(code + k, post, sizeof(post)); k += sizeof(post);
    int32_t rel = (int32_t)((site + FILL_END) - (site + FILL_START + k + 4)); memcpy(code + k, &rel, 4); k += 4;
    DWORD old;
    if (!VirtualProtect(p + FILL_START, size, PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(p + FILL_START, code, size);
    VirtualProtect(p + FILL_START, size, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p + FILL_START, size);
    return true;
}

// ------------------------------------------------------------ script log --
// The game's scripts (GUI screens included) have a `dbgout` instruction that
// prints through xvm_ava_win_print(fmt, ...) -- in the retail build it only
// reaches OutputDebugString -- and runtime errors go through
// XvmRaiseException(state, EXvmException, message). Both are copied here, as
// "[script]" and "[script error]" lines, so a GUI script that hangs can be
// diagnosed from the log. Repeats of the same line are folded, and the total
// is capped so a chatty script cannot flood the file.
static const int SCRIPT_LOG_MAX = 3000;
static CRITICAL_SECTION g_scriptLogLock;
static int g_scriptLines = 0, g_scriptRepeat = 0;
static char g_scriptLast[512] = "";
typedef void (*XvmPrintFn)(const char* fmt, ...);
typedef void (*XvmRaiseFn)(void* state, int exception, const char* message);
typedef const char* (*XvmExcStrFn)(int exception);
static XvmPrintFn ScriptPrint_orig = nullptr;
static XvmRaiseFn ScriptRaise_orig = nullptr;
static XvmExcStrFn XvmExceptionToString = nullptr;

static void ScriptLog(const char* kind, const char* text) {
    EnterCriticalSection(&g_scriptLogLock);
    if (strcmp(text, g_scriptLast) == 0) {
        g_scriptRepeat++;
    } else {
        if (g_scriptRepeat) LogLine("  (previous line repeated %d more times)", g_scriptRepeat);
        g_scriptRepeat = 0;
        strncpy_s(g_scriptLast, text, _TRUNCATE);
        if (g_scriptLines < SCRIPT_LOG_MAX) LogLine("%s %s", kind, text);
        else if (g_scriptLines == SCRIPT_LOG_MAX) LogLine("[script] log cap of %d lines reached, further script output dropped", SCRIPT_LOG_MAX);
        g_scriptLines++;
    }
    LeaveCriticalSection(&g_scriptLogLock);
}

static void ScriptPrint_hook(const char* fmt, ...) {
    char buf[512];
    va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt ? fmt : "(null)", ap); va_end(ap);
    for (char* c = buf; *c; c++) if (*c == '\n' || *c == '\r') *c = ' ';
    ScriptLog("[script]", buf);
}

static void ScriptRaise_hook(void* state, int exception, const char* message) {
    char buf[512];
    const char* name = XvmExceptionToString ? XvmExceptionToString(exception) : nullptr;
    snprintf(buf, sizeof(buf), "%s (%d): %s", name ? name : "exception", exception, message ? message : "");
    ScriptLog("[script error]", buf);
    ScriptRaise_orig(state, exception, message);
}

static void InstallScriptLog() {
    InitializeCriticalSection(&g_scriptLogLock);
    if (g_sigs[SIG_XVMEXCSTR].matches == 1) XvmExceptionToString = (XvmExcStrFn)g_sigs[SIG_XVMEXCSTR].resolved;
    MH_STATUS a = MH_ERROR_FUNCTION_NOT_FOUND, b = MH_ERROR_FUNCTION_NOT_FOUND;
    if (g_sigs[SIG_XVMPRINT].matches == 1) {
        a = MH_CreateHook((LPVOID)g_sigs[SIG_XVMPRINT].resolved, (LPVOID)ScriptPrint_hook, (LPVOID*)&ScriptPrint_orig);
        if (a == MH_OK) a = MH_EnableHook((LPVOID)g_sigs[SIG_XVMPRINT].resolved);
    }
    if (g_sigs[SIG_XVMRAISE].matches == 1) {
        b = MH_CreateHook((LPVOID)g_sigs[SIG_XVMRAISE].resolved, (LPVOID)ScriptRaise_hook, (LPVOID*)&ScriptRaise_orig);
        if (b == MH_OK) b = MH_EnableHook((LPVOID)g_sigs[SIG_XVMRAISE].resolved);
    }
    LogLine("script log: dbgout %s, exceptions %s", MH_StatusToString(a), MH_StatusToString(b));
}

// The GUI screens' scripts do not run in the exe's VM but in a copy of it
// inside GuiXvmFragments_F.dll (loaded at run time). Same functions there,
// plus one difference that matters: dbgout only prints when the shared
// state's print flag (+0x91) is set, which it is not in the retail game, so
// that check is skipped (2-byte je -> nop). Found by pattern inside the DLL.
static XvmPrintFn GuiPrint_orig = nullptr;
static XvmRaiseFn GuiRaise_orig = nullptr;
static XvmExcStrFn GuiExceptionToString = nullptr;

static uintptr_t ScanModule(HMODULE mod, const char* pattern, int* matches) {
    unsigned char bytes[256]; bool wild[256]; int len = 0;
    for (const char* c = pattern; *c && len < 256; ) {
        while (*c == ' ') c++;
        if (!*c) break;
        if (c[0] == '?') { wild[len] = true; bytes[len] = 0; len++; c += 2; continue; }
        unsigned int v = 0; sscanf_s(c, "%2x", &v); bytes[len] = (unsigned char)v; wild[len] = false; len++; c += 2;
    }
    uintptr_t base = (uintptr_t)mod, found = 0;
    if (mod == GetModuleHandleA(NULL)) {
        *matches = ScanAll(bytes, wild, len, &found, 1);
        return *matches == 1 ? found : 0;
    }
    const IMAGE_NT_HEADERS64* nt = (const IMAGE_NT_HEADERS64*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew);
    const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    *matches = 0;
    for (int k = 0; k < nt->FileHeader.NumberOfSections; k++, sec++) {
        if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        const unsigned char* p = (const unsigned char*)(base + sec->VirtualAddress);
        const unsigned char* end = p + sec->Misc.VirtualSize - len;
        for (; p <= end; p++) {
            int i = 0;
            for (; i < len; i++) if (!wild[i] && p[i] != bytes[i]) break;
            if (i == len && ++*matches == 1) found = (uintptr_t)p;
        }
    }
    return *matches == 1 ? found : 0;
}

// dbgout prints each argument with its own call and then a newline, so the
// pieces are collected into one line and logged at the newline.
static char g_guiLine[512] = "";
static bool ScanModuleAt(uintptr_t at, const char* pattern) {
    const unsigned char* p = (const unsigned char*)at;
    for (const char* c = pattern; *c; ) {
        while (*c == ' ') c++;
        if (!*c) break;
        if (c[0] == '?') { p++; c += 2; continue; }
        unsigned int v = 0; sscanf_s(c, "%2x", &v);
        if (*p != (unsigned char)v) return false;
        p++; c += 2;
    }
    return true;
}

static void GuiPrint_hook(const char* fmt, ...) {
    char buf[512];
    va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt ? fmt : "(null)", ap); va_end(ap);
    bool eol = false;
    for (char* c = buf; *c; c++) if (*c == '\n' || *c == '\r') { *c = 0; eol = true; break; }
    if (buf[0]) {
        if (g_guiLine[0]) strcat_s(g_guiLine, " ");
        strncat_s(g_guiLine, buf, _TRUNCATE);
    }
    if (eol || strlen(g_guiLine) > 400) {
        if (g_guiLine[0]) ScriptLog("[gui script]", g_guiLine);
        g_guiLine[0] = 0;
    }
}

static void GuiRaise_hook(void* state, int exception, const char* message) {
    char buf[512];
    const char* name = GuiExceptionToString ? GuiExceptionToString(exception) : nullptr;
    snprintf(buf, sizeof(buf), "%s (%d): %s", name ? name : "exception", exception, message ? message : "");
    ScriptLog("[gui script error]", buf);
    GuiRaise_orig(state, exception, message);
}

static DWORD WINAPI GuiScriptLogThread(LPVOID) {
    HMODULE dll = nullptr;
    for (int i = 0; i < 1200 && !(dll = GetModuleHandleA("GuiXvmFragments_F.dll")); i++) Sleep(100);
    if (!dll) { LogLine("gui script log: GuiXvmFragments_F.dll never loaded"); return 0; }
    int mp, mr, me, mg;
    uintptr_t print = ScanModule(dll, "48 89 4C 24 08 48 89 54 24 10 4C 89 44 24 18 4C 89 4C 24 20 53 57 48 81 EC 38 04 00 00", &mp);
    uintptr_t raise = ScanModule(dll, "48 89 5C 24 08 57 48 83 EC 20 49 8B C0 8B FA 48 8B D9 4D 85 C0 74 ?? 48 81 C1 B0 01 00 00", &mr);
    uintptr_t excs  = ScanModule(dll, "83 F9 14 0F 87 ?? ?? ?? ?? 48 8D 15 ?? ?? ?? ?? 48 63 C1 8B 8C 82 ?? ?? ?? ??", &me);
    uintptr_t gate  = ScanModule(dll, "41 D1 EC 80 B8 91 00 00 00 00 74 ??", &mg);
    GuiExceptionToString = (XvmExcStrFn)excs;
    MH_STATUS a = MH_ERROR_FUNCTION_NOT_FOUND, b = MH_ERROR_FUNCTION_NOT_FOUND;
    if (print && (a = MH_CreateHook((LPVOID)print, (LPVOID)GuiPrint_hook, (LPVOID*)&GuiPrint_orig)) == MH_OK) a = MH_EnableHook((LPVOID)print);
    if (raise && (b = MH_CreateHook((LPVOID)raise, (LPVOID)GuiRaise_hook, (LPVOID*)&GuiRaise_orig)) == MH_OK) b = MH_EnableHook((LPVOID)raise);
    bool gated = false;
    if (gate) {
        DWORD old; uint8_t* je = (uint8_t*)gate + 10;
        if (VirtualProtect(je, 2, PAGE_EXECUTE_READWRITE, &old)) { je[0] = 0x90; je[1] = 0x90; VirtualProtect(je, 2, old, &old); FlushInstructionCache(GetCurrentProcess(), je, 2); gated = true; }
    }
    LogLine("gui script log: dbgout %s (matches %d), print flag bypass %s (matches %d), exceptions %s (matches %d)",
        MH_StatusToString(a), mp, gated ? "ok" : "FAILED", mg, MH_StatusToString(b), mr);
    return 0;
}

// ------------------------------------ InstallArchetype graph node (T flow) --
// Picking an Archangel from a stronghold's "Choose Vehicle" screen runs the
// graph death_run_equip_archangel, whose InstallArchetype node
// (NGSONodes::InstallArchetype) finds the Archangel's index in the vector and
// then -- unless the node is forced -- checks its "can be installed" flag
// straight in the FIXED GUI array: byte [gs + 0x170 + i*0xA0 + 0x97]. For
// i >= 16 that reads past the array, the check fails, the node takes its
// "failed" exit ("failed to install archangel!") and the screen stays black.
// The pause-menu garage installs by name and never hits this.
// Fix: that check (26 bytes at 0x1402D6B27) jumps to a small stub that asks
// ArchetypeCanInstall(i), which builds the GUI entry for index i in a scratch
// buffer with the game's own SetArchetypeGuiData and returns its +0x97 flag.
static volatile LONG g_installChecksLogged = 0;
static bool ArchetypeCanInstall(int index) {
    uint8_t* gs = g_garageStateVar ? (uint8_t*)*g_garageStateVar : nullptr;
    if (!gs || !SetArchetypeGuiData) return false;
    uint8_t* begin = *(uint8_t**)(gs + 0x148);
    uint8_t* end = *(uint8_t**)(gs + 0x150);
    int n = begin ? (int)((end - begin) / ARCHETYPE_SIZE) : 0;
    if (index < 0 || index >= n) return false;
    uint8_t entry[GUI_ARCHETYPE_SIZE] = {};
    SetArchetypeGuiData(gs, begin + index * ARCHETYPE_SIZE, entry);
    bool ok = entry[0x97] != 0;
    if (index >= GUI_ARCHANGEL_SLOTS && InterlockedIncrement(&g_installChecksLogged) <= 10)
        LogLine("install node: Archangel #%d can be installed: %s", index + 1, ok ? "yes" : "no");
    return ok;
}

static bool InstallInstallNodePatch() {
    static const uint8_t site_bytes[] = { 0x45,0x84,0xF6,0x75,0x15,0x48,0x63,0xC6,0x48,0x8D,0x14,0x80,0x48,0xC1,0xE2,0x05,
                                          0x46,0x38,0xB4,0x0A,0x07,0x02,0x00,0x00,0x74 };
    int matches = 0;
    char pat[26 * 3 + 1] = ""; for (int i = 0; i < 25; i++) sprintf_s(pat + i * 3, 4, "%02X ", site_bytes[i]);
    strcat_s(pat, "??");
    uint8_t* site = (uint8_t*)ScanModule(GetModuleHandleA(NULL), pat, &matches);
    if (!site) { LogLine("install node fix: site not found (matches %d)", matches); return false; }
    uintptr_t ok = (uintptr_t)site + 26, fail = (uintptr_t)site + 26 + (int8_t)site[25];      // GOG site + 0x33
    uint8_t* cave = (uint8_t*)VirtualAlloc(nullptr, 128, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!cave) return false;
    uint8_t* c = cave;
    auto emit = [&](std::initializer_list<uint8_t> b) { for (uint8_t x : b) *c++ = x; };
    auto emit64 = [&](uint64_t v) { memcpy(c, &v, 8); c += 8; };
    emit({ 0x45, 0x84, 0xF6 });                 // test r14b, r14b   (forced install: skip the check)
    emit({ 0x75, 0x1E });                       // jnz ok (skips the 30 bytes up to "ok")
    emit({ 0x41, 0x51 });                       // push r9           (g_GarageState, used right after)
    emit({ 0x48, 0x83, 0xEC, 0x28 });           // sub rsp, 28h      (keeps rsp 16-aligned for the call)
    emit({ 0x8B, 0xCE });                       // mov ecx, esi      (archetype index)
    emit({ 0x48, 0xB8 }); emit64((uint64_t)&ArchetypeCanInstall);
    emit({ 0xFF, 0xD0 });                       // call rax
    emit({ 0x48, 0x83, 0xC4, 0x28 });           // add rsp, 28h
    emit({ 0x41, 0x59 });                       // pop r9
    emit({ 0x84, 0xC0 });                       // test al, al
    emit({ 0x74, 0x0C });                       // jz fail
    emit({ 0x48, 0xB8 }); emit64(ok); emit({ 0xFF, 0xE0 });     // ok:   jmp site+26
    emit({ 0x48, 0xB8 }); emit64(fail); emit({ 0xFF, 0xE0 });   // fail: jmp site+0x33
    FlushInstructionCache(GetCurrentProcess(), cave, c - cave);
    uint8_t jump[26]; memset(jump, 0xCC, sizeof(jump));
    jump[0] = 0x48; jump[1] = 0xB8; uint64_t target = (uint64_t)cave; memcpy(jump + 2, &target, 8);
    jump[10] = 0xFF; jump[11] = 0xE0;           // mov rax, cave ; jmp rax
    DWORD old;
    if (!VirtualProtect(site, sizeof(jump), PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(site, jump, sizeof(jump));
    VirtualProtect(site, sizeof(jump), old, &old);
    FlushInstructionCache(GetCurrentProcess(), site, sizeof(jump));
    LogLine("install node fix: patched at %p (stub %p)", site, cave);
    return true;
}

// ------------------------------------------------------- Archangel bonus --
// Every Archangel gets the bonus of one hood ornament of the group that fits
// its build best (strongest of ramming, armor+spikes, grip+suspension,
// exhaust+engine; "Weapons" when none reaches half): the same effects the
// game applies for an ornament (lib_hoodornament Activate<Group>Upgrades:
// grip, top speed/acceleration, fire resistance, ramming collision, harpoon
// reload...) plus one "+" on the stat. Neither ornament slot is touched: the
// plugin runs the front ornament's upgrade script itself --
// ActivateEnhacementLevel(level, false) / DeactivateEnhacementLevel -- with
// a level of the wanted group, exactly the call CVehicleUpgradeManager makes
// (XvmCall on the attribute's script module), but without changing the
// attribute or sending its model events. A real ornament of the same group
// stacks on top ("++").
// Checked twice a second from CVehicleUpgradeManager::UpdatePostSim: which
// Archangel is installed (CGarageState::ArchetypeIsInstalled) and on which
// signature vehicle; the bonus follows both.
struct HXvmObject { uint64_t type, value; };
typedef void  (*UpdatePostSimFn)(void* mgr, void* ctx);
typedef void* (*GetSignatureVehicleFn)();
typedef bool  (*ArchetypeIsInstalledFn)(void* garageState, const uint32_t* id);
typedef void  (*ScriptStateCtorFn)(void** state);
typedef void  (*ScriptStateDtorFn)(void** state);
typedef int   (*ResourceCacheGetPointerFn)(void* handle, void** out);
typedef int   (*XvmCall2Fn)(void* state, void* module, void* self, uint32_t fn, uint32_t argc, HXvmObject a, HXvmObject b);
typedef void  (*HandleXvmReturnStatusFn)(int result, void* module, void* state, void* state2);
static UpdatePostSimFn UpdatePostSim_orig = nullptr;
static GetSignatureVehicleFn GetSignatureVehicle = nullptr;
static ArchetypeIsInstalledFn ArchetypeIsInstalled = nullptr;
static ScriptStateCtorFn ScriptStateCtor = nullptr;
static ScriptStateDtorFn ScriptStateDtor = nullptr;
static ResourceCacheGetPointerFn ResourceCacheGetPointer = nullptr;
static XvmCall2Fn XvmCall2 = nullptr;
static HandleXvmReturnStatusFn HandleXvmReturnStatus = nullptr;

enum { GROUP_NONE = 0, GROUP_ENGINE = 1, GROUP_RAMMING = 2, GROUP_WEAPONS = 3, GROUP_TRACTION = 4, GROUP_ARMOR = 5 };
static const char* GroupName(int g) {
    switch (g) { case GROUP_ENGINE: return "Engine"; case GROUP_RAMMING: return "Ramming"; case GROUP_WEAPONS: return "Weapons";
                 case GROUP_TRACTION: return "Traction"; case GROUP_ARMOR: return "Armor"; default: return "none"; }
}
// The group number is also a front hood ornament level of that group
// (lib_hoodornament DetermineUpgradeGroup: 1 Engine, 2 Ramming, 3 Weapons,
// 4 Traction, 5 Armor), which is what the ornament script takes.
static struct { const char* id; int group; uint32_t hash; } g_bonus[] = {
    { "archangel_jack", GROUP_WEAPONS }, { "archangel_pinky_finger", GROUP_WEAPONS }, { "archangel_bare_bones", GROUP_WEAPONS },
    { "archangel_pumpkin_eater", GROUP_ARMOR }, { "archangel_kill_box", GROUP_RAMMING }, { "archangel_mr_spikes", GROUP_ARMOR },
    { "archangel_speed_demon", GROUP_ENGINE }, { "archangel_fire_eater", GROUP_ENGINE }, { "archangel_golden_flower", GROUP_TRACTION },
    { "archangel_bomber", GROUP_ENGINE }, { "archangel_ops", GROUP_TRACTION }, { "archangel_off_roadster", GROUP_TRACTION },
    { "archangel_side_grinder", GROUP_ENGINE }, { "archangel_battling_ram", GROUP_RAMMING }, { "archangel_jugger_tank", GROUP_RAMMING },
    { "archangel_speed_freak", GROUP_ENGINE }, { "archangel_crusader_of_torments", GROUP_RAMMING }, { "archangel_skull_collector", GROUP_ENGINE },
    { "archangel_noble_vagrant", GROUP_TRACTION }, { "archangel_penitent_stalker", GROUP_TRACTION },
};
static const int BONUS_COUNT = sizeof(g_bonus) / sizeof(g_bonus[0]);
static uint32_t g_hoodAttrHash = 0, g_activateHash = 0, g_deactivateHash = 0;
static void* g_bonusVehicle = nullptr;
static int g_bonusGroup = GROUP_NONE, g_bonusIndex = -1;
static ULONGLONG g_bonusNextCheck = 0;

// Runs hood_ornament.xvmc's Activate/DeactivateEnhacementLevel(level, false).
static bool RunOrnamentScript(uint8_t* gs, bool activate, int level) {
    uint8_t* a = *(uint8_t**)(gs + 0x128);
    uint8_t* e = *(uint8_t**)(gs + 0x130);
    uint8_t* attr = nullptr;
    for (; a && a < e; a += 0x60) if (*(uint32_t*)(a + 8) == g_hoodAttrHash) { attr = a; break; }
    if (!attr || !*(void**)attr) { LogLine("bonus: hood ornament attribute/script not found"); return false; }
    void* module = nullptr;
    if (ResourceCacheGetPointer(*(void**)attr, &module) != 0 || !module) { LogLine("bonus: hood ornament script not loaded"); return false; }
    void* st = nullptr;
    ScriptStateCtor(&st);
    if (!st) { LogLine("bonus: no script state"); return false; }
    float f = (float)level; uint32_t bits; memcpy(&bits, &f, 4);
    HXvmObject lv = { 0x30000, bits }, keepBuff = { 0x10000, 0 };
    int r = XvmCall2(st, module, nullptr, activate ? g_activateHash : g_deactivateHash, 2, lv, keepBuff);
    if (HandleXvmReturnStatus) HandleXvmReturnStatus(r, module, st, nullptr);
    ScriptStateDtor(&st);
    if (r != 0) LogLine("bonus: script call returned %d", r);
    return r == 0;
}

static void UndoPreviewBuff();
static void BumpBuff(int group, int delta);
static void EndStalePreview();
static void LogBuffs(const char* when);
static bool g_bonusCounted = false;     // our "+" is in the game's counter now (a save load zeroes the counters)

static void UpdateArchangelBonus() {
    uint8_t* gs = g_garageStateVar ? (uint8_t*)*g_garageStateVar : nullptr;
    void* veh = GetSignatureVehicle ? GetSignatureVehicle() : nullptr;
    if (!gs || !veh) return;
    EndStalePreview();
    int index = -1, group = GROUP_NONE;
    for (int i = 0; i < BONUS_COUNT; i++)
        if (ArchetypeIsInstalled(gs, &g_bonus[i].hash)) { index = i; group = g_bonus[i].group; break; }
    if (veh != g_bonusVehicle) {            // a new signature vehicle: its upgrades were set up fresh, without our bonus
        if (g_bonusVehicle && g_bonusGroup != GROUP_NONE) {
            // the old car took its effects with it, but the "+" counters are global
            UndoPreviewBuff();
            if (g_bonusCounted) BumpBuff(g_bonusGroup, -1);
            LogLine("bonus: vehicle changed, %s \"+\" cleared", GroupName(g_bonusGroup));
        }
        g_bonusVehicle = veh;
        g_bonusGroup = GROUP_NONE; g_bonusIndex = -1; g_bonusCounted = false;
    }
    if (g_bonusGroup != GROUP_NONE && !g_bonusCounted) {   // counters zeroed by a save load, the effects are still on this car
        BumpBuff(g_bonusGroup, +1);
        g_bonusCounted = true;
        LogBuffs("\"+\" put back after a save load");
    }
    if (group == g_bonusGroup && index == g_bonusIndex) return;
    UndoPreviewBuff();
    if (g_bonusGroup != GROUP_NONE) {
        RunOrnamentScript(gs, false, g_bonusGroup);
        LogLine("bonus: %s removed (%s)", GroupName(g_bonusGroup), g_bonusIndex >= 0 ? g_bonus[g_bonusIndex].id : "?");
    }
    g_bonusGroup = GROUP_NONE; g_bonusIndex = index; g_bonusCounted = false;
    if (group != GROUP_NONE && RunOrnamentScript(gs, true, group)) {
        g_bonusGroup = group; g_bonusCounted = true;
        LogLine("bonus: %s applied for %s", GroupName(group), g_bonus[index].id);
    }
    LogBuffs("installed Archangel changed");
}

// The Archangels screen previews each Archangel's stats, but the "+" icons
// come from one buff counter per stat that only knows the installed car. While
// an Archangel is previewed (CVehicleUpgradeManager::SetArchAngelPreview) its
// group's "+" is shown instead of the installed one's -- only the counter
// moves, not the effects -- and ClearPreviewModel puts it back.
// The garage GUI ends an Archangel preview only when it goes back from the
// list to the main page. Closing the whole screen from the list
// (fe_ingame_hide_upgrades -> exit_to_game) sends nothing for it, so the "+"
// of the previewed Archangel stayed: Weapons most of the time, the list opens
// on Jack. EndStalePreview ends it once CGuiGarage says the screen has closed.
typedef void (*SetArchAngelPreviewFn)(void* mgr, const uint32_t* id);
typedef void (*ClearPreviewModelFn)(void* mgr);
typedef void (*ChangeStatBuffValueFn)(void* mgr, const uint32_t* stat, int delta);
static SetArchAngelPreviewFn SetArchAngelPreview_orig = nullptr;
static ClearPreviewModelFn ClearPreviewModel_orig = nullptr;
static ChangeStatBuffValueFn ChangeStatBuffValue = nullptr;
static int g_previewAdded = GROUP_NONE, g_previewRemoved = GROUP_NONE;
typedef void (*ClearBuffStatValuesFn)(void* mgr);
static ClearBuffStatValuesFn ClearBuffStatValues_orig = nullptr;
static const uint8_t* g_garageScreenOpen = nullptr;     // CGuiGarage::UpdateRender copies its "open" byte here every frame
static bool g_previewSawGarage = false;                 // the screen was seen open during this preview
// stat whose "+" each group raises (lib_hoodornament Activate<Group>Upgrades)
static uint32_t GroupStat(int g) {
    switch (g) { case GROUP_ENGINE: return 0x555B281B; case GROUP_TRACTION: return 0x29169278; case GROUP_RAMMING: return 0x0BBCBB37;
                 case GROUP_WEAPONS: return 0x9E433D2D; case GROUP_ARMOR: return 0x358D358A; default: return 0; }
}
static void BumpBuff(int group, int delta) {
    uint32_t stat = GroupStat(group);
    if (stat && ChangeStatBuffValue) ChangeStatBuffValue(nullptr, &stat, delta);
}
static void UndoPreviewBuff() {
    if (g_previewAdded) BumpBuff(g_previewAdded, -1);
    if (g_previewRemoved) BumpBuff(g_previewRemoved, +1);
    g_previewAdded = g_previewRemoved = GROUP_NONE;
}
// CVehicleUpgradeManager::m_AggregateStats, 10 x 0x10 { stat hash, u8 "+" count }: read from ChangeStatBuffValue's lea.
static void LogBuffs(const char* when) {
    if (!ChangeStatBuffValue) return;
    const uint8_t* f = (const uint8_t*)ChangeStatBuffValue;
    const uint8_t* table = f + 10 + *(const int32_t*)(f + 6);
    int n[6] = {};
    for (int g = GROUP_ENGINE; g <= GROUP_ARMOR; g++)
        for (int i = 0; i < 10; i++) if (*(const uint32_t*)(table + i * 0x10) == GroupStat(g)) n[g] = table[i * 0x10 + 4];
    LogLine("bonus: %s; \"+\" now: Engine %d, Ramming %d, Weapons %d, Traction %d, Armor %d", when, n[1], n[2], n[3], n[4], n[5]);
}
static void EndStalePreview() {
    if (!g_previewAdded || !g_garageScreenOpen) return;
    if (*g_garageScreenOpen) { g_previewSawGarage = true; return; }
    if (!g_previewSawGarage) return;                    // flag not used by this screen: leave the preview to the GUI
    int left = g_previewAdded;
    UndoPreviewBuff();
    char when[96]; sprintf_s(when, "garage closed while previewing, %s \"+\" taken back", GroupName(left));
    LogBuffs(when);
}
// CGarageState::Load (every save load) zeroes all counters: nothing of ours is in them any more.
static void ClearBuffStatValues_hook(void* mgr) {
    ClearBuffStatValues_orig(mgr);
    g_previewAdded = g_previewRemoved = GROUP_NONE;
    g_bonusCounted = false;
    LogLine("bonus: save load zeroed the \"+\" counters");
}
static void SetArchAngelPreview_hook(void* mgr, const uint32_t* id) {
    SetArchAngelPreview_orig(mgr, id);
    UndoPreviewBuff();
    int group = GROUP_NONE;
    for (int i = 0; id && i < BONUS_COUNT; i++) if (g_bonus[i].hash == *id) { group = g_bonus[i].group; break; }
    if (group == GROUP_NONE || group == g_bonusGroup) return;
    if (g_bonusGroup != GROUP_NONE && g_bonusCounted) { BumpBuff(g_bonusGroup, -1); g_previewRemoved = g_bonusGroup; }
    BumpBuff(group, +1); g_previewAdded = group;
    g_previewSawGarage = g_garageScreenOpen && *g_garageScreenOpen;
    static bool logged = false;
    if (!logged) { logged = true; LogLine("bonus preview: first one, %s, garage screen flag %d", GroupName(group), g_previewSawGarage ? 1 : 0); }
}
static void ClearPreviewModel_hook(void* mgr) {
    UndoPreviewBuff();
    ClearPreviewModel_orig(mgr);
}

static void UpdatePostSim_hook(void* mgr, void* ctx) {
    UpdatePostSim_orig(mgr, ctx);
    ULONGLONG now = GetTickCount64();
    if (now < g_bonusNextCheck) return;
    g_bonusNextCheck = now + 500;
    UpdateArchangelBonus();
}

// GetSignatureVehicle and GetSignatureVehicleCompanion have the same code,
// each reading its own static weak_ptr (lea rcx,[rip+x] at +15). The vehicle's
// static (s_SignatureVehicle) sits 0x10 above the companion's in the GOG
// build; take the getter whose static is the higher one.
static uintptr_t PickSignatureVehicleGetter(const char* pattern) {
    uintptr_t found[2] = { 0, 0 };
    if (ScanAllPattern(pattern, found, 2) != 2) return 0;
    auto target = [](uintptr_t f) { return f + 22 + *(int32_t*)(f + 18); };  // lea rcx,[rip+disp32] at +15
    uintptr_t pick = target(found[0]) > target(found[1]) ? found[0] : found[1];
    LogLine("bonus: GetSignatureVehicle candidates %p (static %p) / %p (static %p), using %p",
        (void*)found[0], (void*)target(found[0]), (void*)found[1], (void*)target(found[1]), (void*)pick);
    return pick;
}

static void InstallArchangelBonus() {
    uintptr_t garageRender = 0;
    // the Steam forms (second pattern; nullptr = the GOG form matches there as it is), checked on the 2026-11-26 Steam dump
    struct { const char* name; const char* pat; void** out; bool required; const char* steam; } s[] = {
        { "UpgradeManager::UpdatePostSim", "48 83 EC 28 F3 0F 10 81 0C 01 00 00 0F 57 C9 0F 2F C1 76 ?? 80 B9 0A 01 00 00 00 75 ?? F3 0F 5C 02 0F 2F C1 F3 0F 11 81 0C 01 00 00 73 ?? 66 C7 81 08 01 00 00 00 00 E8 ?? ?? ?? ?? 48 83 C4 28 C3 CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC 4C 8B 81 F0 00 00 00", nullptr, true, nullptr },
        { "UpgradeManager::GetSignatureVehicle (twin-aware, see below)", "48 89 5C 24 10 57 48 83 EC 30 48 8D 54 24 20 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B 7C 24 28 48 8B 18 48 85 FF 74 ?? F0 FF 4F 08 48 89 74 24 40 75 ?? 48 8B 17 48 8B CF FF 52 08 F0 FF 4F 0C 75 ?? 48 8B 17 48 8B CF FF 52 10 48 8B C3 48 8B 74 24 40 48 8B 5C 24 48 48 83 C4 30 5F C3", (void**)&GetSignatureVehicle, true, "48 89 5C 24 10 57 48 83 EC 30 48 8D 54 24 20 48 8D 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B 7C 24 28 48 8B 18 48 85 FF 74 ?? F0 FF 4F 08 48 89 74 24 40 75 ?? 48 8B 17 48 89 F9 FF 52 08 F0 FF 4F 0C 75 ?? 48 8B 17 48 89 F9 FF 52 10 48 89 D8 48 8B 74 24 40 48 8B 5C 24 48 48 83 C4 30 5F C3" },
        { "GarageState::ArchetypeIsInstalled", "40 53 4C 8B 81 50 01 00 00 48 8B 81 48 01 00 00 49 3B C0 74 ?? 8B 12 39 10 74 ?? 48 83 C0 64 49 3B C0 75 ?? 32 C0 5B C3 48 89 74 24 10 48 89 7C 24 18 0F B6 78 5E 45 33 C9 85 FF 7E ?? 48 8B B1 28 01 00 00 48 8B 89 30 01 00 00 4C 8D 58 50 4C 8D 50 18 4C 8B C6 48 3B F1 74 ?? 41 8B 02 66 90 41 39 40 08 74 ?? 49 83 C0 60 4C 3B C1 75 ?? 4C 8B C6 41 0F B6 03 48 8D 14 C0 49 8B 40 38 48 03 D2 83 BC D0 84 00 00 00 02 75", (void**)&ArchetypeIsInstalled, true, "53 4C 8B 81 50 01 00 00 48 8B 81 48 01 00 00 4C 39 C0 74 ?? 8B 12 39 10 74 ?? 48 83 C0 64 4C 39 C0 75 ?? 30 C0 5B C3 48 89 74 24 10 48 89 7C 24 18 0F B6 78 5E 45 31 C9 85 FF 7E ?? 48 8B B1 28 01 00 00 48 8B 89 30 01 00 00 4C 8D 58 50 4C 8D 50 18 49 89 F0 48 39 CE 74 ??" },
        { "XvmScriptState ctor", "40 53 48 83 EC 20 48 8B D9 E8 ?? ?? ?? ?? 48 89 03 48 8B C3 48 83 C4 20 5B C3 CC CC CC CC CC CC 40 53", (void**)&ScriptStateCtor, true, "53 48 83 EC 20 48 89 CB E8 ?? ?? ?? ?? 48 89 03 48 89 D8 48 83 C4 20 5B C3 ?? ?? ?? ?? ?? ?? ?? 53 48 83 EC 20 48 89 CB 48 8B 09" },
        { "XvmScriptState dtor", "40 53 48 83 EC 20 48 8B D9 48 8B 09 48 85 C9 74 ?? E8 ?? ?? ?? ?? 48 C7 03 00 00 00 00 48 83 C4 20 5B C3 CC CC CC CC CC CC CC CC CC CC CC CC CC 40 53 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 8B D9 B9 40 00 00 00", (void**)&ScriptStateDtor, true, "53 48 83 EC 20 48 89 CB 48 8B 09 48 85 C9 74 0C E8 ?? ?? ?? ?? 48 C7 03 00 00 00 00 48 83 C4 20 5B C3 ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 53 48 83 EC 30 48 C7 44 24 20 FE FF FF FF 48 89 CB B9" },
        { "ResourceCacheGetPointer", "0F B7 01 4C 8D 04 80 48 8B 41 08 48 8B 40 58 4A 8B 04 C0 48 89 02 33 C0", (void**)&ResourceCacheGetPointer, true, "0F B7 01 4C 8D 04 80 48 8B 41 08 48 8B 40 58 4A 8B 04 C0 48 89 02 31 C0" },
        { "XvmCall (2 args)", "48 83 EC 58 4C 8B 94 24 88 00 00 00 49 8B 02 48 89 44 24 30 49 8B 42 08", (void**)&XvmCall2, true, nullptr },
        { "HandleXvmReturnStatus", "48 89 5C 24 08 48 89 74 24 20 57 48 81 EC 10 02 00 00 48 8B 05", (void**)&HandleXvmReturnStatus, false, nullptr },
        { "UpgradeManager::ChangeStatBuffValue", "45 33 C9 48 8D 0D ?? ?? ?? ?? 66 0F 1F 44 00 00 8B 02 39 01 75 ?? 0F B6 41 04", (void**)&ChangeStatBuffValue, false, "45 31 C9 48 8D 0D ?? ?? ?? ?? 8B 02 39 01 75 ?? 0F B6 41 04 44 01 C0 78" },
        { "UpgradeManager::SetArchAngelPreview", "40 53 55 48 81 EC 88 00 00 00 48 83 3D ?? ?? ?? ?? 00 48 8B DA 48 8B E9", (void**)&SetArchAngelPreview_orig, false, "53 55 48 81 EC 88 00 00 00 48 83 3D ?? ?? ?? ?? 00 48 89 D3 48 89 CD" },
        { "UpgradeManager::ClearPreviewModel", "48 89 74 24 10 57 48 83 EC 40 83 B9 E0 00 00 00 00 48 8B F9 0F 84 ?? ?? ?? ??", (void**)&ClearPreviewModel_orig, false, "48 89 74 24 10 57 48 83 EC 40 83 B9 E0 00 00 00 00 48 89 CF 0F 84 ?? ?? ?? ??" },
        { "UpgradeManager::ClearBuffStatValues", "C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 C6 05 ?? ?? ?? ?? 00 C3", (void**)&ClearBuffStatValues_orig, false, nullptr },
        { "GuiGarage open flag (in UpdateRender)", "0F B6 81 A1 00 00 00 88 05 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 80 B9 A0 00 00 00 00", (void**)&garageRender, false, nullptr },
    };
    uintptr_t updatePostSim = 0; bool ok = true;
    for (auto& e : s) {
        const char* pat = e.pat;
        int m = 0; uintptr_t a = ScanModule(GetModuleHandleA(NULL), pat, &m);
        if (m == 0 && e.steam && g_steamFormsAllowed) { pat = e.steam; a = ScanModule(GetModuleHandleA(NULL), pat, &m); }
        if (e.out == (void**)&GetSignatureVehicle && m == 2) a = PickSignatureVehicleGetter(pat);
        if (!a) { LogLine("bonus: %s not found (matches %d)", e.name, m); if (e.required) ok = false; continue; }
        if (e.out) *e.out = (void*)a; else updatePostSim = a;
    }
    if (!ok || !updatePostSim) { LogLine("bonus: disabled"); return; }
    g_hoodAttrHash = Jenkins("veh_attribute_hood_ornament");
    g_activateHash = Jenkins("ActivateEnhacementLevel");
    g_deactivateHash = Jenkins("DeactivateEnhacementLevel");
    for (int i = 0; i < BONUS_COUNT; i++) g_bonus[i].hash = Jenkins(g_bonus[i].id);
    MH_STATUS c = MH_CreateHook((LPVOID)updatePostSim, (LPVOID)UpdatePostSim_hook, (LPVOID*)&UpdatePostSim_orig);
    MH_STATUS e = (c == MH_OK) ? MH_EnableHook((LPVOID)updatePostSim) : c;
    LogLine("bonus: %s (%d Archangels mapped)", MH_StatusToString(e), BONUS_COUNT);
    g_bonusReady = (e == MH_OK);
    // preview "+" (optional: without it the "+" just stays on the installed car's stat)
    if (ChangeStatBuffValue && SetArchAngelPreview_orig && ClearPreviewModel_orig) {
        void* sp = (void*)SetArchAngelPreview_orig; void* cp = (void*)ClearPreviewModel_orig;
        MH_STATUS a = MH_CreateHook(sp, (LPVOID)SetArchAngelPreview_hook, (LPVOID*)&SetArchAngelPreview_orig);
        if (a == MH_OK) a = MH_EnableHook(sp);
        MH_STATUS b = MH_CreateHook(cp, (LPVOID)ClearPreviewModel_hook, (LPVOID*)&ClearPreviewModel_orig);
        if (b == MH_OK) b = MH_EnableHook(cp);
        LogLine("bonus preview: SetArchAngelPreview %s, ClearPreviewModel %s", MH_StatusToString(a), MH_StatusToString(b));
        if (garageRender) g_garageScreenOpen = (const uint8_t*)(garageRender + 13 + *(int32_t*)(garageRender + 9));   // mov [rip+x],al
        MH_STATUS d = MH_ERROR_NOT_INITIALIZED;
        if (void* cb = (void*)ClearBuffStatValues_orig) {
            d = MH_CreateHook(cb, (LPVOID)ClearBuffStatValues_hook, (LPVOID*)&ClearBuffStatValues_orig);
            if (d == MH_OK) d = MH_EnableHook(cb);
        }
        LogLine("bonus preview: garage screen flag %p, ClearBuffStatValues %s", (void*)g_garageScreenOpen, MH_StatusToString(d));
    }
}

// Rows in a dropzone Archangel table, or -1 if there is none. Used to warn
// when a >16 table is installed but the screen fix could not be.
static int DropzoneArchangelRows() {
    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, MAX_PATH);
    char* slash = strrchr(path, '\\'); if (slash) slash[1] = 0;
    strcat_s(path, "dropzone\\vehicles\\archetypes.xlsc");
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f) return -1;
    static uint8_t buf[256 * 1024];
    size_t n = fread(buf, 1, sizeof(buf), f); fclose(f);
    if (n < 0x40 || memcmp(buf, " FDA", 4) != 0) return -1;
    uint32_t instTable = *(uint32_t*)(buf + 12);
    if (instTable + 16 > n) return -1;
    uint32_t data = *(uint32_t*)(buf + instTable + 8);
    if (data + 16 > n) return -1;
    uint32_t sheets = *(uint32_t*)(buf + data);                 // XLSBook.Sheet.offset
    if (data + sheets + 8 > n) return -1;
    return (int)*(uint32_t*)(buf + data + sheets + 4) - 1;     // first sheet rows minus the header row
}

// ------------------------------------------------------------- startup --
// Test switch: MADMAX_MODS_DEFER=1 in the environment, or a file
// scripts\force_steam_path.txt, forces the deferred (Steam) startup path on a
// build whose code is readable at load time.
static bool g_forcePollOnly = false;
static bool ForceDefer() {
    char v[8];
    if (GetEnvironmentVariableA("MADMAX_MODS_DEFER", v, sizeof(v)) > 0 && v[0] == '1') return true;
    char path[MAX_PATH];                             // or a marker file: <game>\scripts\force_steam_path.txt
    GetModuleFileNameA(NULL, path, MAX_PATH);
    char* slash = strrchr(path, '\\'); if (slash) slash[1] = 0;
    strcat_s(path, "scripts\\force_steam_path.txt");
    FILE* f = nullptr;
    if (fopen_s(&f, path, "r") != 0 || !f) return false;
    char text[8] = { 0 };
    fread(text, 1, 4, f); fclose(f);
    g_forcePollOnly = strncmp(text, "poll", 4) == 0;   // "poll": skip the GetStartupInfoW trigger
    return true;
}

// Compiled code is full of int3 (CC) padding between functions; encrypted code
// (Steam's DRM before the game starts) has almost none. Counts CC CC CC CC runs
// in the first executable section.
// (Steam: the section holding BaseOfCode, .bss.)
static int TextPaddingRuns() {
    auto base = (uintptr_t)GetModuleHandleA(nullptr);
    auto nt = (const IMAGE_NT_HEADERS*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew);
    const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    DWORD boc = nt->OptionalHeader.BaseOfCode;
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++)
        if ((sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) || (boc >= sec[i].VirtualAddress && boc < sec[i].VirtualAddress + sec[i].Misc.VirtualSize))
            return SectionPaddingRuns(base, sec + i);
    return -1;
}

// What kind of executable this is: Steam's DRM wraps the game in a ".bind"
// section; a different build shows a different timestamp and size.
static void LogExeInfo() {
    auto base = (const uint8_t*)GetModuleHandleA(nullptr);
    auto nt = (const IMAGE_NT_HEADERS*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew);
    char sections[256] = { 0 };
    const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        char name[9] = { 0 }; memcpy(name, sec[i].Name, 8);
        char item[48]; snprintf(item, sizeof(item), "%s%s(%X)", i ? " " : "", name, (unsigned)sec[i].Misc.VirtualSize);
        strcat_s(sections, item);
    }
    LogLine("executable: timestamp 0x%08X, image size 0x%X, entry +0x%X, sections: %s", (unsigned)nt->FileHeader.TimeDateStamp,
        (unsigned)nt->OptionalHeader.SizeOfImage, (unsigned)nt->OptionalHeader.AddressOfEntryPoint, sections);
    LogLine("code padding runs: %d (thousands = readable code; near 0 = still encrypted)", TextPaddingRuns());
}

static void InstallMod();
static volatile LONG g_installed = 0;
typedef void (WINAPI* GetStartupInfoWFn)(LPSTARTUPINFOW info, uintptr_t chain);
static GetStartupInfoWFn GetStartupInfoW_orig = nullptr;

// True when the executable's code can be read: the first signature matches. On a build without .text (Steam), only once the
// code section's int3 count has stayed the same, in the thousands, for four checks in a row (decrypted, as Wasteland Storms does).
static int g_lastRuns = -1, g_stableChecks = 0;
static bool GameCodeReady() {
    if (!FindCodeRegions()) return false;
    if (!g_hasText) {
        int runs = TextPaddingRuns();
        g_stableChecks = (runs >= 1000 && runs == g_lastRuns) ? g_stableChecks + 1 : 0;
        g_lastRuns = runs;
        if (g_stableChecks < 4) return false;
    }
    GameSignature probe = g_sigs[SIG_LOCRAW];
    return ScanPattern(probe, SteamFormOf(SIG_LOCRAW));
}

// The second argument is not part of GetStartupInfoW; mm_sdk-based plugins
// pass a marker through it to each other, so it is forwarded untouched.
// Both triggers below install at most once.
static CRITICAL_SECTION g_installLock;
static bool TryInstall(const char* how) {
    EnterCriticalSection(&g_installLock);
    bool done = g_installed != 0;
    if (!done && GameCodeReady()) {
        g_installed = 1;
        LogLine("game code ready (%s), installing", how);
        InstallMod();
        done = true;
    }
    LeaveCriticalSection(&g_installLock);
    return done;
}

static void WINAPI GetStartupInfoW_hook(LPSTARTUPINFOW info, uintptr_t chain) {
    GetStartupInfoW_orig(info, chain);
    if (!g_installed) TryInstall("C runtime startup");
}

// Fallback for when GetStartupInfoW is never called after this plugin loads
// (the plugin loader may come in after the game's C runtime startup): look
// again every 250 ms for up to 3 minutes.
static DWORD WINAPI WaitForGameCode(LPVOID) {
    for (int i = 0; i < 720 && !g_installed; i++) {
        Sleep(250);
        if (TryInstall("found while waiting")) return 0;
    }
    if (!g_installed)
        LogLine("code padding runs now: %d (thousands = the code is readable, so the functions really are not there)", TextPaddingRuns());
    if (!g_installed)
        LogLine("gave up after 3 minutes: the game functions were not found. If the executable line above shows no .bind section, "
                "this is a different game build than the ones supported -- please send this log to the mod author.");
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_DETACH) {
        LogLine("session end");
        return TRUE;
    }
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(hModule);
    InitLog(hModule);
    LogLine("Enhanced Archangels %s", EA_VERSION);
    {
        auto base = (uintptr_t)GetModuleHandleA(nullptr);
        auto nt = (const IMAGE_NT_HEADERS*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew);
        char dir[MAX_PATH], path[MAX_PATH];
        GetModuleFileNameA(NULL, dir, MAX_PATH);
        char* slash = strrchr(dir, '\\'); if (slash) slash[1] = 0;
        // The GOG and Steam packages carry different game data (containers built from each one's archives). On the Steam build
        // the mod runs only with the Steam package's marker, scripts\EnhancedArchangels_steam.txt; scripts\steam_try.txt
        // allows the Steam forms on any build (tests).
        snprintf(path, MAX_PATH, "%sscripts\\steam_try.txt", dir);
        bool tryFile = GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
        snprintf(path, MAX_PATH, "%sscripts\\EnhancedArchangels_steam.txt", dir);
        bool steamPackage = GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
        bool steamExe = nt->FileHeader.TimeDateStamp == STEAM_EXE_TIMESTAMP;
        g_steamFormsAllowed = tryFile || (steamExe && steamPackage);
        if (steamExe && !g_steamFormsAllowed) {
            LogLine("this is the Steam version of the game, but the GOG package of the mod is installed: the mod stays off. "
                    "Install the Steam package (it has scripts\\EnhancedArchangels_steam.txt and its own dropzone files).");
            return TRUE;
        }
    }
    MH_Initialize();
    InitializeCriticalSection(&g_installLock);
    LogExeInfo();
    bool defer = ForceDefer();
    if (GameCodeReady() && !defer) {
        g_installed = 1;
        InstallMod();
    } else {
        // Steam: the executable is wrapped by Steam's DRM and its code is still
        // encrypted while plugins load, so no signature can match yet. The
        // game's C runtime startup calls GetStartupInfoW once the real code is
        // running; install from there (the way gigaHours' mm_sdk does).
        MH_STATUS e = MH_ERROR_DISABLED;
        if (!g_forcePollOnly) {
            LPVOID gsi = (LPVOID)GetProcAddress(GetModuleHandleA("kernel32.dll"), "GetStartupInfoW");
            MH_STATUS c = gsi ? MH_CreateHook(gsi, (LPVOID)GetStartupInfoW_hook, (LPVOID*)&GetStartupInfoW_orig) : MH_ERROR_FUNCTION_NOT_FOUND;
            e = (c == MH_OK) ? MH_EnableHook(gsi) : c;
        }
        LogLine("game code not readable yet (Steam DRM?), installing at game startup: %s; also checking again every 250 ms", MH_StatusToString(e));
        HANDLE th = CreateThread(nullptr, 0, WaitForGameCode, nullptr, 0, nullptr);
        if (th) CloseHandle(th);
    }
    return TRUE;
}

// ------------------------------------------------ Stank Gum cars collection --
// The graph node GetRaceTrophyId (stronghold delivery, collectable prompt) answers the first tag of the vehicle that is a
// race trophy. Each Gastown class is one spawn type that picks one of two models (spawning/spawn_types: gastown001/002
// light/medium/heavy) with the same tags, so model 002 cannot be told apart by its tags. During the node call the class
// tag of a model-002 car is swapped for the 002 trophy id, then restored. CVehicle layout (from the node and from
// CVehicleModule::GetGameObjectVehicleIdentifier): tags u32* at +0x10, tag count u8 at +0x18, VehicleIdentifier
// std::string at +0x470; the game object handed to the graph is the CVehicle + 8.
typedef int (*GetRaceTrophyIdFn)(void* processor, const void* node, uint32_t pin);
typedef void* (*GetGameObjectFn)(void* processor, const void* node, uint32_t pin);
typedef bool (*IsTypeFn)(void* object, const uint32_t* classHash);
static GetRaceTrophyIdFn GetRaceTrophyId_orig = nullptr;
static GetGameObjectFn GetGraphGameObject = nullptr;
static uint32_t g_vehicleClassHash = 0;
// The model of a delivered car comes from the spawn system, not from its tags: user test 2026-10-17, a captured Processor carried the
// tags FD071103 (the entity's "_02" = armoured variant, NOT model 002) + gastown_medium + common, and CVehicle's +0x470 string was
// 's000'. CVehicleModule::GetSpawnVehicleIdentifier (0x14051DEB0) asks the vehicle three virtuals (+0x180 uchar, +0x188 uchar,
// +0x190 char) and passes them to SpawnSystemGetSpawnVehicleIdentifier (0x1404F7690) = the spawn type's VehicleIdentifier
// ("gastown002heavy"...). The trophy follows the model; the class tag in the car's tag list is replaced by that trophy's id.
typedef const char* (*SpawnIdentFn)(unsigned char a, unsigned int b, char c);
typedef uint8_t (*VehU8Fn)(void* self);
// It and its twin (field +0 of the same record instead of +8; GOG 0x1404F7610) start alike: the one reading +8 is taken.
static uintptr_t A_SpawnVehicleIdent = 0;
static void FindSpawnVehicleIdent() {
    uintptr_t hit[4] = { 0 };
    int n = ScanAllPattern("80 3D ?? ?? ?? ?? 00 45 0F B6 C8", hit, 4);
    static const uint8_t field8[] = { 0x48, 0x6B, 0xC9, 0x38, 0x48, 0x8B, 0x44, 0x01, 0x08 };   // imul rcx,rcx,38h; mov rax,[rcx+rax+8]
    for (int i = 0; i < n && i < 4; i++)
        for (int k = 0; k < 0x80; k++)
            if (memcmp((const uint8_t*)hit[i] + k, field8, sizeof(field8)) == 0) { A_SpawnVehicleIdent = hit[i]; break; }
}
static struct { const char* model; const char* classTag; const char* trophy; uint32_t classHash, trophyHash; volatile LONG logged; } g_model2[] = {
    { "gastown001light", "gastown_light", "gastown_light", 0, 0, 0 },
    { "gastown002light", "gastown_light", "gastown_scutterbug", 0, 0, 0 },
    { "gastown001medium", "gastown_medium", "gastown_medium", 0, 0, 0 },
    { "gastown002medium", "gastown_medium", "gastown_killcart", 0, 0, 0 },
    { "gastown001heavy", "gastown_heavy", "gastown_heavy", 0, 0, 0 },
    { "gastown002heavy", "gastown_heavy", "gastown_processor", 0, 0, 0 },
};
static __declspec(thread) bool t_inOwnIdentLookup = false;     // set while this plugin asks the spawn system itself (not counted by the statistics hook)
static const char* VehicleSpawnIdent(uint8_t* veh) {
    if (!A_SpawnVehicleIdent) return nullptr;
    void** vt = *(void***)veh;
    uint8_t a = ((VehU8Fn)vt[0x180 / 8])(veh);
    uint8_t c = ((VehU8Fn)vt[0x188 / 8])(veh);
    int8_t b = (int8_t)((VehU8Fn)vt[0x190 / 8])(veh);
    t_inOwnIdentLookup = true;
    const char* r = ((SpawnIdentFn)A_SpawnVehicleIdent)(a, (unsigned)(int)b, (char)c);
    t_inOwnIdentLookup = false;
    return r;
}

static volatile LONG g_diagNull, g_diagType, g_diagExc, g_diagSeen;
static unsigned g_diagKeys[48];
static uint32_t* Model2TagSlot(void* processor, const void* node, uint32_t* newValue) {
    __try {
        uint8_t* obj = (uint8_t*)GetGraphGameObject(processor, node, 0xF239941E);
        if (!obj) { if (InterlockedIncrement(&g_diagNull) == 1) LogLine("collection: node called without a vehicle object"); return nullptr; }
        void** vt = *(void***)obj;
        if (!((IsTypeFn)vt[2])(obj, &g_vehicleClassHash)) { if (InterlockedIncrement(&g_diagType) <= 3) LogLine("collection: node object is not a CVehicle (vtable %p)", (void*)vt); return nullptr; }
        uint8_t* veh = obj - 8;
        const char* ident = nullptr;
        __try { ident = VehicleSpawnIdent(veh); } __except (EXCEPTION_EXECUTE_HANDLER) { ident = nullptr; }
        uint32_t* tags = *(uint32_t**)(veh + 0x10);
        int n = *(uint8_t*)(veh + 0x18);
        {   // once per distinct identifier + tag set
            char idb[40] = { 0 };
            __try { if (ident) strncpy_s(idb, sizeof idb, ident, 32); else strcpy_s(idb, "(none)"); } __except (EXCEPTION_EXECUTE_HANDLER) { strcpy_s(idb, "?"); }
            unsigned key = Jenkins(idb); for (int k = 0; tags && k < n && k < 12; k++) key = key * 31u + tags[k];
            bool seen = false; LONG cnt = g_diagSeen;
            for (LONG q = 0; q < cnt && q < 48; q++) if (g_diagKeys[q] == key) seen = true;
            if (!seen && cnt < 48) {
                g_diagKeys[cnt] = key; InterlockedIncrement(&g_diagSeen);
                char tb[160] = { 0 }; int pos = 0;
                for (int k = 0; tags && k < n && k < 12; k++) pos += sprintf_s(tb + pos, sizeof tb - pos, "%08X ", tags[k]);
                LogLine("collection: node vehicle spawn identifier '%s', %d tags: %s", idb, n, tb);
            }
        }
        if (!ident || strncmp(ident, "gastown00", 9) != 0) return nullptr;
        for (auto& m : g_model2) {
            if (strcmp(ident, m.model) != 0) continue;
            for (int k = 0; tags && k < n; k++) {
                bool isClassTag = false;
                for (auto& q : g_model2) if (tags[k] == q.classHash) isClassTag = true;
                if (!isClassTag) continue;
                if (tags[k] == m.trophyHash) return nullptr;                      // already the right id
                if (InterlockedIncrement(&m.logged) == 1) LogLine("collection: %s delivered/checked as %s", m.model, m.trophy);
                *newValue = m.trophyHash;
                return &tags[k];
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { if (InterlockedIncrement(&g_diagExc) <= 3) LogLine("collection: exception while reading the delivered vehicle"); }
    return nullptr;
}

static int GetRaceTrophyId_hook(void* processor, const void* node, uint32_t pin) {
    uint32_t* slot = nullptr; uint32_t value = 0, saved = 0;
    if (pin == 0xC94BA74A && GetGraphGameObject) slot = Model2TagSlot(processor, node, &value);
    if (slot) { saved = *slot; *slot = value; }
    int r = GetRaceTrophyId_orig(processor, node, pin);
    if (slot) *slot = saved;
    return r;
}

// ---- Gastown spawn statistics (2026-10-17: which model/colour does the game spawn?) -------------------------------------------
// CSpawnedEntityHandler::GetVehicleVariationIndex (0x1404F7140; this, uchar spawn type, uint team) runs once per vehicle spawn: the
// team index chosen by the requester picks the team of the spawn type's set (for Gastown: team 0 = model 001, team 1 = model 002),
// the set's counter picks the vehicle inside the team. After the original runs, the spawn identifier is looked up and logged.
// (gastown5/6 hooked GetVehicleVariationIndex 0x1404F7140: it has no direct caller and never fired, user session 2026-10-18.)
// CVehicle::GetSpawnModelIdentifier (0x140501A00, this = CVehicle) returns the spawn type's VehicleIdentifier ("gastown002medium"...) from the
// vehicle's own spawn type / team / variation; HUD, AI and graphs ask it for any car near the player. Each distinct Gastown vehicle object is
// logged once, with the game time of day, so the colours (001 = purple/pink, 002 = yellow) and the hours they show up at can be counted.
// time of day: CGameModule::GetTimeOfDay (0x140497680) reads a float at +0x28 of the object in the global at 0x141711BB0 (CWorldTime)
static float GameTimeOfDay() {
    __try {
        const uint8_t* f = (const uint8_t*)0x140497686;
        if (!(f[0] == 0x48 && f[1] == 0x8B && f[2] == 0x05)) return -1.f;
        const uint8_t* wt = *(const uint8_t* const*)0x141711BB0;
        return wt ? *(const float*)(wt + 0x28) : -1.f;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1.f; }
}
// gastown5-7 hooked GetVehicleVariationIndex (0x1404F7140) and CVehicle::GetSpawnModelIdentifier (0x140501A00): neither has a caller in
// normal play, the log stayed empty (user sessions 2026-10-18). The scripts do ask for a car's model: veh_shotgun_anim_loader and the
// name getter go through CVehicleModule::GetSpawnVehicleIdentifier -> SpawnSystemGetSpawnVehicleIdentifier (0x1404F7690), so that leaf is
// hooked. A call is logged when its model was last logged more than 20 s ago (the scripts ask repeatedly), with the game time of day:
// it shows which Gastown models are around the player and at what hour, not how many cars there are.
typedef const char* (*SpawnIdentFn2)(unsigned char a, unsigned int b, char c);
static SpawnIdentFn2 SpawnIdent_orig = nullptr;
static volatile LONG g_spawnLines;
static volatile LONG g_spawnCalls[7];
static DWORD g_spawnLast[7];
static const char* SpawnIdent_hook(unsigned char a, unsigned int b, char c) {
    const char* id = SpawnIdent_orig(a, b, c);
    if (t_inOwnIdentLookup) return id;
    __try {
        if (id && strncmp(id, "gastown00", 9) == 0) {
            int slot = 6;
            for (int k = 0; k < 6; k++) if (strcmp(id, g_model2[k].model) == 0) slot = k;
            InterlockedIncrement(&g_spawnCalls[slot]);
            DWORD now = GetTickCount();
            if (now - g_spawnLast[slot] > 20000 || g_spawnLast[slot] == 0) {
                g_spawnLast[slot] = now;
                if (InterlockedIncrement(&g_spawnLines) <= 800)
                    LogLine("SPAWNSTAT %s around the player (type %u team %u var %d) tod %.2f | calls 001 l/m/h = %ld/%ld/%ld, 002 l/m/h = %ld/%ld/%ld", id,
                        (unsigned)a, b, (int)c, GameTimeOfDay(), g_spawnCalls[0], g_spawnCalls[2], g_spawnCalls[4], g_spawnCalls[1], g_spawnCalls[3], g_spawnCalls[5]);
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return id;
}
static void InstallSpawnStatHook() {
    if (!A_SpawnVehicleIdent) { LogLine("Gastown spawn statistics: not installed (function not found)"); return; }
    MH_STATUS a = MH_CreateHook((LPVOID)A_SpawnVehicleIdent, (LPVOID)SpawnIdent_hook, (LPVOID*)&SpawnIdent_orig);
    if (a == MH_OK) a = MH_EnableHook((LPVOID)A_SpawnVehicleIdent);
    LogLine("Gastown spawn statistics hook (SpawnSystemGetSpawnVehicleIdentifier): %s", MH_StatusToString(a));
}

static void InstallRaceTrophyHook() {
    uintptr_t f = g_sigs[SIG_RACETROPHYID].resolved;
    if (!f || g_sigs[SIG_RACETROPHYID].alreadyHooked) { LogLine("Stank Gum collection hook: not installed (node not found)"); return; }
    // call NExternalObjectResolvers::GetGameObject: the first call after the pin check's jne (GOG +0x39, Steam +0x3F)
    uintptr_t call = 0;
    const uint8_t* q = (const uint8_t*)f;
    for (int k = 0x20; k < 0x40 && !call; k++)
        if (q[k] == 0x41 && q[k + 1] == 0x81 && q[k + 2] == 0xF8 && q[k + 7] == 0x0F && q[k + 8] == 0x85)
            for (int j = k + 13; j < k + 40 && !call; j++) if (q[j] == 0xE8) call = f + j;
    if (!call) { LogLine("Stank Gum collection hook: unexpected code after the pin check, not installed"); return; }
    GetGraphGameObject = (GetGameObjectFn)(call + 5 + *(int32_t*)(call + 1));
    g_vehicleClassHash = Jenkins("CVehicle");
    for (auto& m : g_model2) { m.classHash = Jenkins(m.classTag); m.trophyHash = Jenkins(m.trophy); }
    MH_STATUS a = MH_CreateHook((LPVOID)f, (LPVOID)GetRaceTrophyId_hook, (LPVOID*)&GetRaceTrophyId_orig);
    if (a == MH_OK) a = MH_EnableHook((LPVOID)f);
    LogLine("Stank Gum collection hook (GetRaceTrophyId at %p): %s", (void*)f, MH_StatusToString(a));
    FindSpawnVehicleIdent();
    LogLine("Stank Gum model lookup (SpawnSystemGetSpawnVehicleIdentifier): %s", A_SpawnVehicleIdent ? "found" : "NOT found -- the second model of each class is collected as the first");
#if EA_DEV
    InstallSpawnStatHook();
#endif
}

// ------------------------------------------------------------- own cars --
// Each of these cars is a whole entity container in the dropzone, in place of one the archives list and no game file spawns (a
// container from a path no archive lists crashes): the Grime Reaper in a00_vehicle_empty_highvalue_mm3020.ee (a The Twelve for
// mission mm3020), the Big Chief Chariot in a00_vehicle_empty_scrotus_fueler.ee (a fuel truck). A dropzone file has revision
// 1 and the game's archives 0: CResourceLoader::UpdateResourceIfCached(loader, revision, ext, name, data, size) re-creates every
// member already in the cache when the revision is higher, also physics, effects and scripts that live cars of the same kind
// still use (crash, 2026-11-30). For this container the game is given revision 0, so a member already cached stays and only the
// new ones (the car's own models and textures) are created. Its name: CResourceLoader::GetFilename is `lea rax,[rcx+8]; ret`.
struct OwnCar {
    const char* name;           // for the log
    const char* container;      // the .ee it takes over
    const char* trophy;         // its race_trophies.xlsc row; null: not a car of the collection
    uint32_t trophyId;
    volatile LONG loads, kept, unlocks;
};
static OwnCar g_cars[] = {
    { "Grime Reaper", "a00_vehicle_empty_highvalue_mm3020.ee", "grime_reaper" },
    { "Big Chief Chariot", "a00_vehicle_empty_scrotus_fueler.ee", "big_chief_chariot" },
    // a container under a name no archive lists (landmover1 / newname1, 2026-12-16: it loads as well, given this hook)
    { "Land Mover", "a00_vehicle_empty_landmover.ee", "land_mover" },
    // the truck wreck (backlog 38) on the garage's Dune Vessel Carrier with a third axle
    { "Rustlung", "a00_vehicle_empty_wrecktruck.ee", "wreck_truck" },
    // the wreck of mission sm4010's tunnel on the same six-wheel chassis
    { "War Rig", "a00_vehicle_empty_warrig.ee", "war_rig" },
    // the game's unused debug-spawn motorcycle (moto/moto.h)
    { "motorcycle", "a00_vehicle_empty_moto.ee", "motorcycle" },
    // the cab-over truck (tools/carbodies/build_canal.py)
    { "Skullbox", "a00_vehicle_empty_canaltruck.ee", "canal_truck" },
    // pulled by the War Rig (hitch/tanker.h)
    { "tanker", "a00_vehicle_empty_wartanker.ee", nullptr },
    // an enemy convoy's leader with the War Rig's body (tools/carbodies/build_convoy_leader.py)
    { "convoy War Rig", "a00_ac_convoy_leader_warrip.ee", nullptr },
    { "convoy Rustlung", "a00_ac_convoy_leader_convoytruck.ee", nullptr },
    // in the driving Scrapulance's place (convoy/road.h)
    { "road Rustlung with scrap", "a00_en_road_scrotus_rustlung_scrap.ee", nullptr },
    { "road Skullbox with scrap", "a00_en_road_scrotus_skullbox_scrap.ee", nullptr },
    // the motorcycle with an enemy on it (tools/carbodies/build_moto_enemy.py)
    { "enemy motorcycle", "a00_en_road_scrotus_moto.ee", nullptr },
    { "Roadkill motorcycle", "a00_en_road_roadkill_moto.ee", nullptr },
    { "Buzzards motorcycle", "a00_en_road_buzzards_moto.ee", nullptr },
    { "Stank Gum motorcycle", "a00_en_road_gastown_moto.ee", nullptr },
    { "convoy motorcycle", "scrotus_moto_1boarder.ee", nullptr },
    { "convoy Skullbox", "a00_ac_convoy_leader_skullbox.ee", nullptr },
    { "convoy Rustlung with fuel", "a00_ac_convoy_leader_rustlung.ee", nullptr },
    { "convoy Land Mover", "a00_ac_convoy_leader_landmover.ee", nullptr },
    { "convoy Big Chief Chariot", "a00_ac_convoy_leader_bigchief.ee", nullptr },
};
static bool IsOwnContainer(const char* container) {
    for (const OwnCar& c : g_cars) if (!_stricmp(c.container, container)) return true;
    return false;
}
typedef bool (*UpdateCachedFn)(void* loader, unsigned revision, unsigned ext, const char* name, const unsigned char* data, unsigned size);
static UpdateCachedFn UpdateCached_orig = nullptr;

static OwnCar* OwnCarLoading(const void* loader) {
    __try {
        const char* fn = (const char*)loader + 8;
        size_t n = strnlen(fn, 260);
        if (n >= 260) return nullptr;
        for (OwnCar& c : g_cars) {
            size_t m = strlen(c.container);
            if (n >= m && _stricmp(fn + n - m, c.container) == 0) return &c;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return nullptr;
}

static bool UpdateCached_hook(void* loader, unsigned revision, unsigned ext, const char* name, const unsigned char* data, unsigned size) {
#if EA_PERF
    perf::Load perfLoad((const char*)loader + 8, size);
#endif
    OwnCar* c = revision ? OwnCarLoading(loader) : nullptr;
    if (!c) return UpdateCached_orig(loader, revision, ext, name, data, size);
    if (InterlockedIncrement(&c->loads) == 1) LogLine("%s: its container is loading from the dropzone (revision %u)", c->name, revision);
    bool cached = UpdateCached_orig(loader, 0, ext, name, data, size);
    if (cached) {
        LONG n = InterlockedIncrement(&c->kept);
        if (n == 1 || n % 100 == 0) LogLine("%s: %ld members already cached, kept", c->name, n);
    }
    return cached;
}

// Unlocked in the vehicle collection (Pablo 2026-12-14: "deixe ele desbloqueado"; grime1 showed it as not collected). A trophy's
// flags live in the save: loading clears them all (CGameWorld::ResetGameData -> CRaceTrophies::Reset), then CRaceTrophies::Load
// sets those the save lists, so a row a save does not know stays not collected (AvailableFromStart is the Death Run's, not the
// car's). After Reset (a new game) and after Load the game's own CRaceTrophies::EnableRaceTrophy marks each own car collected
// (byte +0x2F of its SRaceTrophy, GUI data dirty); from then on the save carries it.
typedef void (*TrophiesFn)(void* self, const void* save);
typedef void (*EnableTrophyFn)(void* self, const uint32_t* id);
static TrophiesFn TrophiesLoad_orig = nullptr, TrophiesReset_orig = nullptr;
static EnableTrophyFn EnableTrophy = nullptr;
static void UnlockOwnCars(void* trophies, const char* when) {
    for (OwnCar& c : g_cars) {
        if (!c.trophy) continue;
        __try { EnableTrophy(trophies, &c.trophyId); }
        __except (EXCEPTION_EXECUTE_HANDLER) { LogLine("%s: exception while unlocking it (%s)", c.name, when); continue; }
        if (InterlockedIncrement(&c.unlocks) <= 20) LogLine("%s: unlocked in the vehicle collection (%s)", c.name, when);
    }
}
static void TrophiesLoad_hook(void* self, const void* save) { TrophiesLoad_orig(self, save); UnlockOwnCars(self, "save loaded"); }
static void TrophiesReset_hook(void* self, const void* unused) { TrophiesReset_orig(self, unused); UnlockOwnCars(self, "trophies reset"); }

// The Big Chief Chariot's mines (Stank Gum's mine layer; EA_MINEDIAG builds minediag1-5, 2026-12-15). A mine is a clone made when
// it is dropped; its parts ask CPhysicsSystem::CreatePfx for their collisions by name, without the data, and CPfxFactory finds a
// collision only while its .pfxc resource lives (IPfxInstance::CreateResource registers it with a weak_ptr). Nothing in the car
// holds the mine's collisions, so out of the garage they were freed before the first mine was dropped (a mine without its parts:
// crash in CDestructionPartManager::ApplyHardKeyFrame, then in NDeployWreckingBall::ReleaseWreckingBall). One more strong
// reference (boost sp_counted_base: use count at +8) is kept on each of them for the session.
// The mine's model has the same weak registration (NModelSystem::CModel::CreateResource; minediag7): when it was freed,
// CModelManager::GetModelInstance found no model and built the mine on its empty fallback model (+0xA0 of the manager), so the
// mine fell, sounded and hit nothing visible. It is held the same way.
static const char MINE_COLLISIONS[] = "stankgumracecar/drop/";
typedef void** (*PfxResourceFn)(void** ret, const void* name, int a, void* data, unsigned size, unsigned b);
static PfxResourceFn PfxResource_orig = nullptr, ModelResource_orig = nullptr;
static volatile LONG g_mineHeld, g_mineModelsHeld;

static const char* StdStringChars(const void* str) {    // MSVC std::string: the buffer is inline while the capacity is < 16
    const uint8_t* p = (const uint8_t*)str;
    return *(const size_t*)(p + 0x18) >= 16 ? *(const char* const*)p : (const char*)p;
}

static void HoldMineResource(void** ret, const void* name, volatile LONG* count, const char* what) {
    __try {
        const char* n = StdStringChars(name);
        if (n && strstr(n, MINE_COLLISIONS) && ret && ret[0] && ret[1]) {
            InterlockedIncrement((volatile LONG*)((uint8_t*)ret[1] + 8));
            if (InterlockedIncrement(count) <= 10) LogLine("Big Chief Chariot: mine %s kept loaded (%s)", what, n);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static void** PfxResource_hook(void** ret, const void* name, int a, void* data, unsigned size, unsigned b) {
    void** r = PfxResource_orig(ret, name, a, data, size, b);
    HoldMineResource(ret, name, &g_mineHeld, "collision");
    return r;
}
static void** ModelResource_hook(void** ret, const void* name, int a, void* data, unsigned size, unsigned b) {
    void** r = ModelResource_orig(ret, name, a, data, size, b);
    HoldMineResource(ret, name, &g_mineModelsHeld, "model");
    paint::Hold(ret, (const uint8_t*)name);                 // the trucks' other colours (paint/paint.h)
    paint::Keep((const uint8_t*)name, a, data, size, b);    // the enemies' cars: their second paint is made from these
    return r;
}

static uintptr_t SigEither(int gog, int steam) { return g_sigs[gog].resolved ? g_sigs[gog].resolved : g_sigs[steam].resolved; }

static void InstallOwnCarHooks() {
    uintptr_t f = SigEither(SIG_UPDATECACHED, SIG_UPDATECACHED_STEAM);
    if (!f) { LogLine("own cars container hook: not installed (UpdateResourceIfCached not found) -- the cars may crash the game"); return; }
    MH_STATUS a = MH_CreateHook((LPVOID)f, (LPVOID)UpdateCached_hook, (LPVOID*)&UpdateCached_orig);
    if (a == MH_OK) a = MH_EnableHook((LPVOID)f);
    if (uintptr_t pr = g_sigs[SIG_PFXRESOURCE].resolved) {
        MH_STATUS h = MH_CreateHook((LPVOID)pr, (LPVOID)PfxResource_hook, (LPVOID*)&PfxResource_orig);
        if (h == MH_OK) h = MH_EnableHook((LPVOID)pr);
        LogLine("Big Chief Chariot mine collisions hook (IPfxInstance::CreateResource at %p): %s", (void*)pr, MH_StatusToString(h));
    } else LogLine("Big Chief Chariot mine collisions hook: not installed (IPfxInstance::CreateResource not found) -- its mines may crash the game");
    if (uintptr_t mr = g_sigs[SIG_MODELRESOURCE].resolved) {
        MH_STATUS h = MH_CreateHook((LPVOID)mr, (LPVOID)ModelResource_hook, (LPVOID*)&ModelResource_orig);
        if (h == MH_OK) h = MH_EnableHook((LPVOID)mr);
        paint::Create = (paint::CreateFn)ModelResource_orig;
        LogLine("Big Chief Chariot mine models hook (NModelSystem::CModel::CreateResource at %p): %s", (void*)mr, MH_StatusToString(h));
    } else LogLine("Big Chief Chariot mine models hook: not installed (CModel::CreateResource not found) -- its mines may be invisible");
    LogLine("own cars container hook (UpdateResourceIfCached at %p%s): %s", (void*)f, g_sigs[SIG_UPDATECACHED].resolved ? "" : ", Steam form",
        MH_StatusToString(a));
    uintptr_t load = SigEither(SIG_TROPHYLOAD, SIG_TROPHYLOAD_STEAM), reset = SigEither(SIG_TROPHYRESET, SIG_TROPHYRESET_STEAM);
    EnableTrophy = (EnableTrophyFn)SigEither(SIG_ENABLETROPHY, SIG_ENABLETROPHY_STEAM);
    if (!load || !reset || !EnableTrophy) { LogLine("own cars unlock: not installed (collection functions not found)"); return; }
    for (OwnCar& c : g_cars) if (c.trophy) c.trophyId = Jenkins(c.trophy);
    MH_STATUS l = MH_CreateHook((LPVOID)load, (LPVOID)TrophiesLoad_hook, (LPVOID*)&TrophiesLoad_orig);
    if (l == MH_OK) l = MH_EnableHook((LPVOID)load);
    MH_STATUS r = MH_CreateHook((LPVOID)reset, (LPVOID)TrophiesReset_hook, (LPVOID*)&TrophiesReset_orig);
    if (r == MH_OK) r = MH_EnableHook((LPVOID)reset);
    LogLine("own cars unlock (CRaceTrophies::Load %s, ::Reset %s, EnableRaceTrophy at %p)", MH_StatusToString(l), MH_StatusToString(r),
        (void*)EnableTrophy);
}

#if EA_MINEDIAG
// ------------------------------------------------------- mine diagnostics --
// CDestructibleObject::LoadPart(name, SDestructionPartCInfo&, bool, CMatrix4f const&, motion type): a model instance from the
// part's model (CModelInstanceManager::CreateInstance(std::string const&, ...)), then the physics part
// (CDestructionPartManager::LoadPart(info, transform)); false if either is missing. CDestructibleObjectKeyframed::UpdatePreSim
// keyframes its part(s): +0x23C state (1 = keyframed), +0x238 bit 0 = several parts (hkArray at +0x200: data, int size), else the
// single part at +0x230.
typedef bool (*DestrLoadPartFn)(void* self, const char* name, void* info, bool b, const void* mtx, int motion);
typedef void* (*CreateInstanceFn)(void* self, const void* name, const void* mtx, bool a, bool b, int c, bool d, int e);
typedef void* (*DpmLoadPartFn)(void* self, const void* info, const void* xf);
typedef void (*PreSimFn)(uint8_t* self, void* ctx);
static DestrLoadPartFn DestrLoadPart_orig;
static CreateInstanceFn CreateInstance_orig;
static DpmLoadPartFn DpmLoadPart_orig;
static PreSimFn KfPreSim_orig;
static thread_local int t_watch;                    // inside a watched CDestructibleObject::LoadPart
static volatile LONG g_mineLines, g_mineSkips, g_minePartFailed;

static bool Watched(const char* s) {
    __try { return s && (strstr(s, "stankgumracecar") || strstr(s, "/drop/")); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static const char* StdStr(const void* str) {         // MSVC std::string: buffer inline when capacity < 16
    __try {
        const uint8_t* p = (const uint8_t*)str;
        return *(const size_t*)(p + 0x18) >= 16 ? *(const char* const*)p : (const char*)p;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
#define MINELOG(...) do { if (InterlockedIncrement(&g_mineLines) <= 200) LogLine(__VA_ARGS__); } while (0)

static bool DestrLoadPart_hook(void* self, const char* name, void* info, bool b, const void* mtx, int motion) {
    bool w = Watched(name);
    if (w) { t_watch++; MINELOG("MINEDIAG LoadPart %p '%s' motion %d ...", self, name, motion); }
    bool r = DestrLoadPart_orig(self, name, info, b, mtx, motion);
    if (w) { t_watch--; MINELOG("MINEDIAG LoadPart %p '%s' -> %s", self, name, r ? "loaded" : "FAILED"); if (!r) g_minePartFailed = 1; }
    return r;
}
static void* CreateInstance_hook(void* self, const void* name, const void* mtx, bool a, bool b, int c, bool d, int e) {
    void* r = CreateInstance_orig(self, name, mtx, a, b, c, d, e);
    if (t_watch) MINELOG("MINEDIAG   model instance '%s' -> %p", StdStr(name), r);
    return r;
}
typedef void* (*PfxCreateFn)(void* self, void** ret, const void* name, const void* mtx, int id, bool b, void* stream, uint64_t extra);
static PfxCreateFn PfxCreate_orig;
static void* PfxCreate_hook(void* self, void** ret, const void* name, const void* mtx, int id, bool b, void* stream, uint64_t extra) {
    void* r = PfxCreate_orig(self, ret, name, mtx, id, b, stream, extra);
    if (t_watch || Watched(StdStr(name))) {
        void* inst = nullptr;
        __try { inst = ret ? ret[0] : nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) {}
        MINELOG("MINEDIAG     CPfxFactory::Create '%s' id %d stream %p -> %p", StdStr(name), id, stream, inst);
    }
    return r;
}
static void* DpmLoadPart_hook(void* self, const void* info, const void* xf) {
    if (t_watch) {                                   // SDestructionPartCInfo: +0 pfx name (char*), +8 must be set
        const char* pfx = nullptr; void* p8 = nullptr;
        __try { pfx = *(const char* const*)info; p8 = *(void* const*)((const uint8_t*)info + 8); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        MINELOG("MINEDIAG   physics part: info pfx '%s', info+8 %p", pfx ? pfx : "(null)", p8);
    }
    void* r = DpmLoadPart_orig(self, info, xf);
    if (t_watch) MINELOG("MINEDIAG   physics part -> %p", r);
    return r;
}
static void KfPreSim_hook(uint8_t* self, void* ctx) {
    bool skip = false;
    __try {
        if (*(int*)(self + 0x23C) == 1) {
            if (*(self + 0x238) & 1) {
                void** data = *(void***)(self + 0x200);
                int n = *(int*)(self + 0x208);
                for (int i = 0; i < n && i < 4096; i++) if (!data[i]) { skip = true; break; }
            } else if (!*(void**)(self + 0x230)) skip = true;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    if (skip) {
        if (InterlockedIncrement(&g_mineSkips) <= 20)
            LogLine("MINEDIAG keyframed destructible %p has a missing part: update skipped (would have crashed)", self);
        return;
    }
    KfPreSim_orig(self, ctx);
}

// minediag1 (Pablo, garage spawn): with the guard above the game went on, then a mine was released without a body:
// NDeployWreckingBall::ReleaseWreckingBall -> hkpEntity::activate(this = NULL). Skipped here instead.
typedef void (*HkActivateFn)(void* self);
static HkActivateFn HkActivate_orig;
static volatile LONG g_nullActivates;
static void HkActivate_hook(void* self) {
    if (!self) {
        if (InterlockedIncrement(&g_nullActivates) <= 20) LogLine("MINEDIAG hkpEntity::activate on a NULL body: skipped (would have crashed)");
        return;
    }
    HkActivate_orig(self);
}

// minediag3: with both guards the game fell one line later in NDeployWreckingBall::ReleaseWreckingBall (the mine's unbroken body
// is NULL). Once a mine part failed to load in this session, releasing a mine is skipped (all drop-kicker cars, dev only).
static volatile LONG g_releaseSkips;
typedef void (*ReleaseBallFn)(void* obj, const void* props);
static ReleaseBallFn ReleaseBall_orig;
typedef void** (*GetModelFn)(void* self, void** ret, const void* name, void* data, unsigned size, int x);
static GetModelFn GetModel_orig;
static volatile LONG g_getModelOk, g_getModelMissing;
static void** GetModel_hook(void* self, void** ret, const void* name, void* data, unsigned size, int x) {
    void** r = GetModel_orig(self, ret, name, data, size, x);
    const char* n = StdStr(name);
    if (!data && n && strstr(n, MINE_COLLISIONS)) {
        void* m = nullptr;
        __try { m = ret ? ret[0] : nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) {}
        if (m ? InterlockedIncrement(&g_getModelOk) <= 6 : InterlockedIncrement(&g_getModelMissing) <= 30)
            LogLine("MINEDIAG   GetModel '%s' -> %p%s", n, m, m ? "" : " -- NOT LOADED: the mine gets the empty fallback model (invisible)");
    }
    return r;
}
static volatile LONG g_releases;
static void ReleaseBall_hook(void* obj, const void* props) {
    LONG n = InterlockedIncrement(&g_releases);
    if (n <= 60) LogLine("MINEDIAG mine release #%ld (object %p)%s", n, obj, g_minePartFailed ? " -- a mine part failed: skipped" : "");
    if (g_minePartFailed) {
        if (InterlockedIncrement(&g_releaseSkips) <= 20) LogLine("MINEDIAG mine release skipped (a mine part failed to load)");
        return;
    }
    ReleaseBall_orig(obj, props);
}

static void InstallMineDiag() {
    struct { int sig; void* hook; void** orig; } h[] = {
        { SIG_DESTRLOADPART, (void*)DestrLoadPart_hook, (void**)&DestrLoadPart_orig },
        { SIG_CREATEINSTANCE, (void*)CreateInstance_hook, (void**)&CreateInstance_orig },
        { SIG_DPMLOADPART, (void*)DpmLoadPart_hook, (void**)&DpmLoadPart_orig },
        { SIG_KFPRESIM, (void*)KfPreSim_hook, (void**)&KfPreSim_orig },
        { SIG_PFXCREATE, (void*)PfxCreate_hook, (void**)&PfxCreate_orig },
        { SIG_HKACTIVATE, (void*)HkActivate_hook, (void**)&HkActivate_orig },
        { SIG_RELEASEBALL, (void*)ReleaseBall_hook, (void**)&ReleaseBall_orig },
        { SIG_GETMODEL, (void*)GetModel_hook, (void**)&GetModel_orig },
    };
    for (auto& x : h) {
        uintptr_t f = g_sigs[x.sig].resolved;
        MH_STATUS st = MH_ERROR_NOT_EXECUTABLE;
        if (f) { st = MH_CreateHook((LPVOID)f, x.hook, x.orig); if (st == MH_OK) st = MH_EnableHook((LPVOID)f); }
        LogLine("MINEDIAG hook %s: %s", g_sigs[x.sig].name, f ? MH_StatusToString(st) : "not found");
    }
}
#endif

#if EA_DOORDIAG
static ULONGLONG g_doorStart;
static volatile LONG g_doorLines;
#define DOORLOG(...) do { if (InterlockedIncrement(&g_doorLines) <= 4000) LogLine(__VA_ARGS__); } while (0)
static bool DoorWindow() { return g_doorStart && GetTickCount64() - g_doorStart < 7000; }
static uint32_t H32(const void* p) {
    __try { return p ? *(const uint32_t*)p : 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return 0xFFFFFFFF; }
}
static void DoorModifier(void* rules, uint32_t h, int type) {
    if (DoorWindow()) DOORLOG("DOORDIAG   modifier %08X type %d on rules %p (+%llu ms)", h, type, rules, GetTickCount64() - g_doorStart);
}
#endif

// ------------------------------------------------------- full vehicle entry --
// The Dune Vessel Carrier (and any vehicle made the same way) has a cut entry instead of the climb into the seat (Pablo,
// 2026-12-15; EA_ENTERDIAG builds cutentry1-6). Two things in its entity make it:
// - its seats graph's entries, nodes and exits carry the animation modifier MOD_CUT_ENTRY, which CInteractionUserProxy::EnterGraph
//   / EnterNode / EnterExit set on Max (CCharacter::SetModifier -> CAnimationRuleSystem::SetModifier): the enter animation is cut.
//   The modifier is refused (no other use of it was seen);
// - the graph's player enter events (property E9AE11FE, read by CInteractionGraph::RegisterTraversalEvents) send 0xA71B18D9, which
//   starts the CTimeTrigger chain and CFadeScreen (0.5 s out, 0.75 s in) of global/global_cameras.blo and the camera
//   CameraInVehicleExplorationCUTVERSION. A normal car's graph sends 0x6B8F6152 directly, the event that chain sends in the black
//   (vehicle_camera_coordinator.xpy). The id is changed in the entity's loaded data before the graph registers it.
// CRuntimeContainer: +0 data base, +8 node (u32 +4 = offset of its properties, u16 +8 = their count); a property is 9 bytes (u32 name
// hash, u32 value or offset, u8 type); type 0x0E = events: at the offset a u32 count, then count 8-byte event ids (u32 hash first).
static uint32_t g_hCutEntryModifier;
static const uint32_t CUT_CAMERA_EVENT = 0xA71B18D9, DRIVING_CAMERA_EVENT = 0x6B8F6152;
typedef void (*RuleSetModFn)(void* rules, const uint32_t* name, int type);
static RuleSetModFn RuleSetMod_orig;
static void RuleSetMod_hook(void* rules, const uint32_t* name, int type) {
    uint32_t h = 0;
    __try { h = *name; } __except (EXCEPTION_EXECUTE_HANDLER) {}
#if EA_DOORDIAG
    DoorModifier(rules, h, type);
#endif
    if (h && h == g_hCutEntryModifier) return;
    RuleSetMod_orig(rules, name, type);
}
typedef bool (*TraversalFn)(void* graph, void* container, uint64_t key);
static TraversalFn Traversal_orig;
static bool Traversal_hook(void* graph, void* container, uint64_t key) {
    __try {
        uint8_t* base = *(uint8_t**)container;
        uint8_t* node = *(uint8_t**)((uint8_t*)container + 8);
        if (base && node) {
            uint8_t* prop = base + *(uint32_t*)(node + 4);
            unsigned n = *(uint16_t*)(node + 8);
            for (unsigned i = 0; i < n; i++, prop += 9) {
                if (*(uint32_t*)prop != 0xE9AE11FE || prop[8] != 0x0E) continue;
                uint32_t* ev = (uint32_t*)(base + *(uint32_t*)(prop + 4));
                for (uint32_t k = 0, cnt = ev[0]; k < cnt && k < 64; k++) {
                    uint32_t* id = ev + 1 + 2 * k;
                    DWORD old;
                    if (*id == CUT_CAMERA_EVENT && VirtualProtect(id, 4, PAGE_READWRITE, &old)) *id = DRIVING_CAMERA_EVENT;
                }
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return Traversal_orig(graph, container, key);
}
#if EA_DOORDIAG
typedef void (*DoorEnterFn)(void* proxy, void* x);
typedef bool (*DoAct2Fn)(void* model, const uint32_t* a, const uint32_t* b);
typedef bool (*DoAct1Fn)(void* model, const uint32_t* a);
typedef bool (*DoActMod3Fn)(void* model, const uint32_t* a, const uint32_t* b, const uint32_t* c);
typedef bool (*DoActionFn)(void* rules, const uint32_t* a);
static DoorEnterFn DoorGraph_orig, DoorExit_orig, DoorNode_orig;
static DoAct2Fn DoAct2_orig, DoActMod2_orig;
static DoAct1Fn DoAct1_orig;
static DoActMod3Fn DoActMod3_orig;
static DoActionFn DoAction_orig;
static void DoorGraph_hook(void* proxy, void* entry) {
    g_doorStart = GetTickCount64();
    DOORLOG("DOORDIAG ENTER GRAPH entry %p state %08X name %08X", entry, H32((uint8_t*)entry + 0x24), H32((uint8_t*)entry + 0x2C));
    DoorGraph_orig(proxy, entry);
}
static void DoorExit_hook(void* proxy, void* ex) {
    g_doorStart = GetTickCount64();
    DOORLOG("DOORDIAG EXIT exit %p state %08X name %08X", ex, H32((uint8_t*)ex + 0x24), H32((uint8_t*)ex + 0x2C));
    DoorExit_orig(proxy, ex);
}
static void DoorNode_hook(void* proxy, void* node) {
    if (DoorWindow()) DOORLOG("DOORDIAG   node %p name %08X (+%llu ms)", node, H32((uint8_t*)node + 8), GetTickCount64() - g_doorStart);
    DoorNode_orig(proxy, node);
}
static bool DoAct2_hook(void* m, const uint32_t* a, const uint32_t* b) {
    bool r = DoAct2_orig(m, a, b);
    if (DoorWindow()) DOORLOG("DOORDIAG   DoAct %08X, %08X on model %p -> %d (+%llu ms)", H32(a), H32(b), m, r, GetTickCount64() - g_doorStart);
    return r;
}
static bool DoAct1_hook(void* m, const uint32_t* a) {
    bool r = DoAct1_orig(m, a);
    if (DoorWindow()) DOORLOG("DOORDIAG   DoAct %08X on model %p -> %d (+%llu ms)", H32(a), m, r, GetTickCount64() - g_doorStart);
    return r;
}
static bool DoActMod3_hook(void* m, const uint32_t* a, const uint32_t* b, const uint32_t* c) {
    bool r = DoActMod3_orig(m, a, b, c);
    if (DoorWindow()) DOORLOG("DOORDIAG   DoActAndModify %08X, %08X, %08X on model %p -> %d (+%llu ms)", H32(a), H32(b), H32(c), m, r, GetTickCount64() - g_doorStart);
    return r;
}
static bool DoActMod2_hook(void* m, const uint32_t* a, const uint32_t* b) {
    bool r = DoActMod2_orig(m, a, b);
    if (DoorWindow()) DOORLOG("DOORDIAG   DoActAndModify %08X, %08X on model %p -> %d (+%llu ms)", H32(a), H32(b), m, r, GetTickCount64() - g_doorStart);
    return r;
}
static bool DoAction_hook(void* rules, const uint32_t* a) {
    bool r = DoAction_orig(rules, a);
    if (DoorWindow()) DOORLOG("DOORDIAG   DoAction %08X on rules %p -> %d (+%llu ms)", H32(a), rules, r, GetTickCount64() - g_doorStart);
    return r;
}
// CVehiclePart: +0x224 name hash, +0x231 state, +0x22d..+0x230 flags (+0x22f bit 0 auto lock, bit 1 hinge enabled when unlocked),
// +0x1e8 CPhysicsHinge*, +0x1fc / +0x200 unlocked min / max angle, +0x68 matrix (translation +0x98)
typedef void (*PartSetStateFn)(void* part, int state);
typedef void (*PartVoidFn)(void* part);
typedef void (*PartUnlockFn)(void* part, bool b, void* v);
typedef void (*PartPreSimFn)(void* part, float dt);
typedef float (*FloatOfFn)(void* o);
typedef bool (*BoolOfFn)(void* o);
static PartSetStateFn PartSetState_orig;
static PartVoidFn PartLock_orig;
static PartUnlockFn PartUnlock_orig;
static PartPreSimFn PartPreSim_orig;
static const FloatOfFn HingeGetAngle = (FloatOfFn)0x140848710, HingeMin = (FloatOfFn)0x14083FDE0, HingeMax = (FloatOfFn)0x14083FDF0,
                       AnimHingeAngle = (FloatOfFn)0x1405E0670;
static const BoolOfFn HingeEnabled = (BoolOfFn)0x140848610;
static uint32_t g_hDoorL, g_hDoorR;
static volatile LONG g_partLines;
#define PARTLOG(...) do { if (InterlockedIncrement(&g_partLines) <= 20000) LogLine(__VA_ARGS__); } while (0)
static const char* DoorSide(void* part) {             // the Land Mover's doors only: their bind matrix (+0xa8) is > 2.5 m up
    uint32_t h = H32((uint8_t*)part + 0x224);
    if (h != g_hDoorL && h != g_hDoorR) return nullptr;
    float y = 0;
    __try { y = *(float*)((uint8_t*)part + 0xa8 + 0x34); } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
    if (y < 2.5f) return nullptr;
    return h == g_hDoorL ? "LEFT " : "RIGHT";
}
static void PartSetState_hook(void* part, int state) {
    const char* side = DoorSide(part);
    uint8_t before = 0xFF;
    __try { before = *((uint8_t*)part + 0x231); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    PartSetState_orig(part, state);
    if (side) {
        uint8_t after = 0xFF;
        __try { after = *((uint8_t*)part + 0x231); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        PARTLOG("PARTDIAG %s door %p SetState(%d): %u -> %u, from %p", side, part, state, before, after, _ReturnAddress());
    }
}
static void PartLock_hook(void* part) {
    if (const char* side = DoorSide(part)) PARTLOG("PARTDIAG %s door %p LockPart, from %p", side, part, _ReturnAddress());
    PartLock_orig(part);
}
static void PartUnlock_hook(void* part, bool b, void* v) {
    if (const char* side = DoorSide(part)) PARTLOG("PARTDIAG %s door %p UnlockPart(%d), from %p", side, part, b, _ReturnAddress());
    PartUnlock_orig(part, b, v);
}
struct DoorSeen { void* part; int state; uint32_t flags; float angle, anim; ULONGLONG t; };
static DoorSeen g_seen[8];
static void PartPreSim_hook(void* part, float dt) {
    PartPreSim_orig(part, dt);
    const char* side = DoorSide(part);
    if (!side) return;
    __try {
        uint8_t* b = (uint8_t*)part;
        int state = b[0x231];
        uint32_t flags = *(uint32_t*)(b + 0x22c);
        void* hinge = *(void**)(b + 0x1e8);
        float angle = hinge ? HingeGetAngle(hinge) : -99.f, mn = hinge ? HingeMin(hinge) : 0, mx = hinge ? HingeMax(hinge) : 0;
        bool en = hinge ? HingeEnabled(hinge) : false;
        float anim = AnimHingeAngle(part);
        DoorSeen* d = nullptr;
        for (auto& x : g_seen) if (x.part == part) { d = &x; break; }
        if (!d) for (auto& x : g_seen) if (!x.part) { x.part = part; x.state = -1; d = &x; break; }
        if (!d) return;
        ULONGLONG now = GetTickCount64();
        bool changed = state != d->state || flags != d->flags || fabsf(angle - d->angle) > 0.08f || fabsf(anim - d->anim) > 0.08f;
        if (!changed || (now - d->t < 250 && state == d->state && flags == d->flags)) return;
        PARTLOG("PARTDIAG %s door %p state %d flags %08X hinge %p enabled %d angle %.3f (min %.3f max %.3f) anim angle %.3f at %.2f %.2f %.2f",
            side, part, state, flags, hinge, en, angle, mn, mx, anim, *(float*)(b + 0x98), *(float*)(b + 0x9c), *(float*)(b + 0xa0));
        d->state = state; d->flags = flags; d->angle = angle; d->anim = anim; d->t = now;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static void InstallPartDiag() {
    const IMAGE_NT_HEADERS* nt = (const IMAGE_NT_HEADERS*)((uint8_t*)GetModuleHandleA(nullptr) +
        ((IMAGE_DOS_HEADER*)GetModuleHandleA(nullptr))->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != 0x566520B2) { LogLine("PARTDIAG: not the GOG build, off"); return; }
    g_hDoorL = Jenkins("vpart_door_l"); g_hDoorR = Jenkins("vpart_door_r");
    struct { uintptr_t f; void* hook; void** orig; const char* name; } h[] = {
        { 0x1405E8140, (void*)PartSetState_hook, (void**)&PartSetState_orig, "CVehiclePart::SetState" },
        { 0x1405E0A60, (void*)PartLock_hook, (void**)&PartLock_orig, "CVehiclePart::LockPart" },
        { 0x1405E07B0, (void*)PartUnlock_hook, (void**)&PartUnlock_orig, "CVehiclePart::UnlockPart" },
        { 0x1405EAE10, (void*)PartPreSim_hook, (void**)&PartPreSim_orig, "CVehiclePart::UpdatePreSim" },
    };
    for (auto& x : h) {
        MH_STATUS st = MH_CreateHook((LPVOID)x.f, x.hook, x.orig);
        if (st == MH_OK) st = MH_EnableHook((LPVOID)x.f);
        LogLine("PARTDIAG hook %s: %s", x.name, MH_StatusToString(st));
    }
}
static void InstallDoorDiag() {
    InstallPartDiag();
    struct { int sig; void* hook; void** orig; } h[] = {
        { SIG_ENTERGRAPH, (void*)DoorGraph_hook, (void**)&DoorGraph_orig },
        { SIG_ENTEREXIT, (void*)DoorExit_hook, (void**)&DoorExit_orig },
        { SIG_ENTERNODE, (void*)DoorNode_hook, (void**)&DoorNode_orig },
        { SIG_DOACT2, (void*)DoAct2_hook, (void**)&DoAct2_orig },
        { SIG_DOACT1, (void*)DoAct1_hook, (void**)&DoAct1_orig },
        { SIG_DOACTMOD3, (void*)DoActMod3_hook, (void**)&DoActMod3_orig },
        { SIG_DOACTMOD2, (void*)DoActMod2_hook, (void**)&DoActMod2_orig },
        { SIG_DOACTION, (void*)DoAction_hook, (void**)&DoAction_orig },
    };
    for (auto& x : h) {
        uintptr_t f = g_sigs[x.sig].resolved;
        MH_STATUS st = MH_ERROR_NOT_EXECUTABLE;
        if (f) { st = MH_CreateHook((LPVOID)f, x.hook, x.orig); if (st == MH_OK) st = MH_EnableHook((LPVOID)f); }
        LogLine("DOORDIAG hook %s: %s", g_sigs[x.sig].name, f ? MH_StatusToString(st) : "not found");
    }
}
#endif
#if EA_STEAMDIAG
// CAnimatedModel: layer records std::vector at +0x90 / +0x98, 0x30 bytes each (+0 shared_ptr<CStateMachineInstance>, +0x20 the
// layer's name hash); rule systems at +0x30 (one per layer).
typedef void (*SetSmiFn)(void* ruleSystem, void** smi, void* arg);
typedef void (*InitRulesFn)(void* model, const uint32_t* name, void* fn, void* arg);
static SetSmiFn SetSmi_orig;
static InitRulesFn InitRules_orig;
static volatile LONG g_smiNull, g_initLogged;
static void SetSmi_hook(void* ruleSystem, void** smi, void* arg) {
    bool null = true;
    __try { null = !smi || !smi[0]; } __except (EXCEPTION_EXECUTE_HANDLER) {}
    if (null) {
        if (InterlockedIncrement(&g_smiNull) <= 60) {
            uint64_t q[6] = { 0 };
            __try { for (int k = 0; k < 6; k++) q[k] = ((uint64_t*)smi)[k]; } __except (EXCEPTION_EXECUTE_HANDLER) {}
            LogLine("STEAMDIAG layer without a state machine instance: rule system %p, record %p: %016llX %016llX %016llX %016llX "
                    "%016llX %016llX (name hash %08X), from %p -- skipped", ruleSystem, (void*)smi, q[0], q[1], q[2], q[3], q[4], q[5],
                    (unsigned)(q[4] & 0xFFFFFFFF), _ReturnAddress());
        }
        return;
    }
    SetSmi_orig(ruleSystem, smi, arg);
}
static void InitRules_hook(void* model, const uint32_t* name, void* fn, void* arg) {
    __try {
        uint8_t* m = (uint8_t*)model;
        uint8_t* b = *(uint8_t**)(m + 0x90);
        uint8_t* e = *(uint8_t**)(m + 0x98);
        int n = b ? (int)((e - b) / 0x30) : 0, missing = 0;
        for (int i = 0; i < n && i < 64; i++) if (!*(void**)(b + i * 0x30)) missing++;
        if (missing && InterlockedIncrement(&g_initLogged) <= 40) {
            LogLine("STEAMDIAG model %p (name hash %08X) initializes %d layers, %d without a state machine instance:", model,
                    name ? *name : 0, n, missing);
            for (int i = 0; i < n && i < 64; i++) {
                uint64_t* r = (uint64_t*)(b + i * 0x30);
                LogLine("STEAMDIAG   layer %d: %016llX %016llX %016llX %016llX %016llX %016llX", i, r[0], r[1], r[2], r[3], r[4], r[5]);
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { LogLine("STEAMDIAG exception reading a model's layers"); }
    InitRules_orig(model, name, fn, arg);
}
static void InstallSteamDiag() {
    auto base = (uintptr_t)GetModuleHandleA(nullptr);
    if (((const IMAGE_NT_HEADERS*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew))->FileHeader.TimeDateStamp != STEAM_EXE_TIMESTAMP) {
        LogLine("STEAMDIAG: not the Steam build, off"); return;
    }
    static const uint8_t smi[] = { 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20,
                                   0x48, 0x89, 0xCF, 0x48, 0x8B, 0x49, 0x40 };
    static const uint8_t init[] = { 0x4C, 0x89, 0x4C, 0x24, 0x20, 0x4C, 0x89, 0x44, 0x24, 0x18, 0x48, 0x89, 0x54, 0x24, 0x10, 0x53, 0x55, 0x56, 0x57 };
    struct { uintptr_t f; const uint8_t* bytes; size_t n; void* hook; void** orig; const char* name; } h[] = {
        { 0x1422A4B20, smi, sizeof(smi), (void*)SetSmi_hook, (void**)&SetSmi_orig, "CAnimationRuleSystem::SetStateMachineInstance" },
        { 0x142345DA0, init, sizeof(init), (void*)InitRules_hook, (void**)&InitRules_orig, "CAnimatedModel::InitializeRuleSystems" },
    };
    for (auto& x : h) {
        bool same = false;
        __try { same = memcmp((const void*)x.f, x.bytes, x.n) == 0; } __except (EXCEPTION_EXECUTE_HANDLER) {}
        MH_STATUS st = MH_ERROR_NOT_EXECUTABLE;
        if (same) { st = MH_CreateHook((LPVOID)x.f, x.hook, x.orig); if (st == MH_OK) st = MH_EnableHook((LPVOID)x.f); }
        LogLine("STEAMDIAG hook %s: %s", x.name, same ? MH_StatusToString(st) : "bytes differ, not hooked");
    }
}
#endif
// ---------------------------------------------------------------- more than four wheels --
// The physics chassis of every vehicle is built with SetNbWheels(4) / SetNbAxles(2) (CPhysicsVehicleChassis constructor) and nothing
// resizes it, but the vehicle's wheel parts are data (part properties D0F0B6E1 "is a wheel", 44DA2BAB "wheel index"; CVehicle +0x670
// grows to the highest index) and each wheel part writes its chassis wheel (CVehiclePart::SetPfxInstanceWheel) with no bound check;
// CVehicle::SetPropertiesPhysicsResources applies the physics file's axles only when their count equals the chassis'.
// CVehicle::SetPropertiesParts builds the chassis (inside CPfxVehicle's constructor) and then the parts, so: on its entry the
// entity's runtime container is searched for wheel parts (node = u32 name hash, u32 data offset, u16 property count, u16 child
// count; data = properties of 9 bytes (u32 hash, u32 value, u8 type, 1 = int), then the child nodes, 4-aligned); when there are more
// than four, the chassis built during the call is grown right after its constructor: wheels (0x1C0 each at +1000, count +0x481),
// then axles (0x2D0 each at +0x3F0, count +0x482; axle i takes wheels 2i, 2i+1). Game cars (four wheels) are left alone.
typedef void (*SetPartsFn)(void* vehicle, void* container);
typedef void* (*ChassisCtorFn)(void* chassis, void* pfx, void* body);
typedef void (*SetNbFn)(void* chassis, unsigned char n);
static SetPartsFn SetParts_orig;
static ChassisCtorFn ChassisCtor_orig;
static SetNbFn SetNbWheels, SetNbAxles;
static volatile LONG g_chassisGrown;
static __declspec(thread) int t_wantWheels = 0;
static __declspec(thread) void* t_chassisMade = nullptr;    // by the SetPropertiesParts call under way: the motorcycle module looks at every new vehicle

static void ScanWheelParts(const uint8_t* base, const uint8_t* node, int depth, int* maxIndex) {
    if (depth > 32) return;
    uint32_t off = *(const uint32_t*)(node + 4);
    uint16_t nprops = *(const uint16_t*)(node + 8), nkids = *(const uint16_t*)(node + 10);
    const uint8_t* props = base + off;
    bool wheel = false; int index = -1;
    for (int i = 0; i < nprops; i++) {
        const uint8_t* q = props + i * 9;
        uint32_t h = *(const uint32_t*)q, v = *(const uint32_t*)(q + 4);
        if (q[8] != 1) continue;
        if (h == 0xD0F0B6E1u) wheel = v != 0;
        else if (h == 0x44DA2BABu) index = (int)v;
    }
    if (wheel && index > *maxIndex) *maxIndex = index;
    const uint8_t* kids = (const uint8_t*)(((uintptr_t)(props + nprops * 9) + 3) & ~(uintptr_t)3);
    for (int k = 0; k < nkids; k++) ScanWheelParts(base, kids + k * 12, depth + 1, maxIndex);
}

static void SetParts_hook(void* vehicle, void* container) {
    int want = 0;
    __try {
        const uint8_t* base = *(const uint8_t* const*)container;
        const uint8_t* root = *(const uint8_t* const*)((const uint8_t*)container + 8);
        int maxIndex = -1;
        if (base && root) ScanWheelParts(base, root, 0, &maxIndex);
        if (maxIndex >= 4 && maxIndex < 16) want = maxIndex + 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) { want = 0; }
    int saved = t_wantWheels;
    void* outer = t_chassisMade;
    t_wantWheels = want; t_chassisMade = nullptr;
    SetParts_orig(vehicle, container);
#if EA_ROADTEST
    if (t_chassisMade) LogLine("vehicle made: %p, chassis %p", vehicle, t_chassisMade);
#endif
    if (t_chassisMade) { moto::Made(vehicle, t_chassisMade); tanker::Made(vehicle, t_chassisMade); }
    t_wantWheels = saved; t_chassisMade = outer;
}

// ---- tire states of wheels 4+ (see tools/carbodies/patch_ea_sixwheel4.py for the analysis; GOG addresses, bytes checked) ----
struct WheelExt { void* chassis; float work[12][7]; float sum[12][7]; ULONGLONG nextLog; };
static volatile LONG g_wheelLogLines;
static WheelExt* volatile g_wheelExt[64];
typedef void (*ChassisVoidFn)(void* chassis);
typedef void (*ApplyActionFn)(void* chassis, float dt);
typedef void (*StoreTiresFn)(void* chassis, uint8_t* state, float scale);
static ChassisVoidFn ChassisReset_orig, ChassisDtor_orig;
static ApplyActionFn ApplyAction_orig;
static StoreTiresFn StoreTires_orig;
static bool g_tireExtReady = false;
// GOG addresses; UseSteamTruckAddresses replaces them on the Steam build
static uintptr_t A_ApplyAction = 0x140862B20, A_ApplyActionCopied = 0x140862D2D, A_StoreTires = 0x14083C2E0,
                       A_ChassisReset = 0x140842700, A_ChassisDtor = 0x1408510A0;

static WheelExt* FindWheelExt(const void* chassis) {
    for (WheelExt* e : g_wheelExt) if (e && e->chassis == chassis) return e;
    return nullptr;
}
static void PointExtraTires(uint8_t* c, WheelExt* e, bool work) {
    uint8_t* wheels = *(uint8_t**)(c + 1000);
    int n = c[0x481];
    for (int i = 4; i < n && i - 4 < 12; i++) *(float**)(wheels + i * 0x1C0 + 0x140) = work ? e->work[i - 4] : e->sum[i - 4];
}
// right after applyAction copied the four-tire block to the stack and pointed the wheels at the copies (detour, rcx = chassis)
static void TiresCopied(uint8_t* c) {
    WheelExt* e = FindWheelExt(c);
    if (!e) return;
    memcpy(e->work, e->sum, sizeof(e->work));
    memset(e->sum, 0, sizeof(e->sum));
    PointExtraTires(c, e, true);
}
static void StoreTires_hook(void* chassis, uint8_t* state, float scale) {
    uint8_t* c = (uint8_t*)chassis;
    WheelExt* e = FindWheelExt(c);
    if (!e || state != c + 0x258) { StoreTires_orig(chassis, state, scale); return; }
    uint8_t* wheels = *(uint8_t**)(c + 1000);
    int n = c[0x481];
    for (int i = 0; i < n && i < 16; i++) {
        const float* src = *(const float**)(wheels + i * 0x1C0 + 0x140);
        float* dst = i < 4 ? (float*)(state + i * 0x1C) : e->sum[i - 4];
        if (!src) continue;
        for (int j = 0; j < 7; j++) dst[j] += scale * src[j];
    }
}
static void ChassisReset_hook(void* chassis) {
    ChassisReset_orig(chassis);
    if (WheelExt* e = FindWheelExt(chassis)) {
        memset(e->work, 0, sizeof(e->work));
        memset(e->sum, 0, sizeof(e->sum));
        PointExtraTires((uint8_t*)chassis, e, false);
    }
}
// sixwheel7 (Pablo: the third axle's wheels look smaller; they spun faster than the others): their radius (+0x150) stayed at the
// constructor's 0.5 (the others 0.6), so the wheel sat 10 cm low in the ground. A wheel 4+ still at that default takes the radius
// and +0x154 of the wheel two places before it (the same side, one axle forward).
static void MatchExtraWheelRadius(uint8_t* c) {
    uint8_t* wheels = *(uint8_t**)(c + 1000);
    int n = c[0x481];
    for (int i = 4; i < n; i++) {
        uint8_t* w = wheels + i * 0x1C0, * like = wheels + (i - 2) * 0x1C0;
        float r = *(float*)(like + 0x150);
        if (*(float*)(w + 0x150) == 0.5f && r > 0.05f && r != 0.5f) {
            *(float*)(w + 0x150) = r;
            *(float*)(w + 0x154) = *(float*)(like + 0x154);
        }
    }
}
static void ApplyAction_hook(void* chassis, float dt) {
    if (FindWheelExt(chassis)) MatchExtraWheelRadius((uint8_t*)chassis);
    ApplyAction_orig(chassis, dt);
    if (WheelExt* e = FindWheelExt(chassis)) {
        PointExtraTires((uint8_t*)chassis, e, false);
        // dev telemetry: every 2 s, each wheel's ground contact (+0x74), load (+0x180), spin speed (+0x168), disabled (+0x19D)
        ULONGLONG now = GetTickCount64();
        if (EA_RIGLOG && now >= e->nextLog && g_wheelLogLines < 400) {
            e->nextLog = now + 2000;
            uint8_t* c = (uint8_t*)chassis;
            uint8_t* wheels = *(uint8_t**)(c + 1000);
            char line[512] = ""; size_t used = 0;
            for (int i = 0; i < c[0x481] && i < 12; i++) {
                uint8_t* w = wheels + i * 0x1C0;
                used += _snprintf_s(line + used, sizeof(line) - used, _TRUNCATE, " w%d:%s hp %.3f,%.3f,%.3f len %.3f r %.3f load %.0f tireFz %.0f spin %.1f%s", i, w[0x74] ? "contact" : "air",
                                    // sixwheel9: the wheel stands at its local suspension hard point (+0xC0) plus the current suspension
                                    // length (+0x70) along the suspension direction (CPhysicsVehicleWheel::UpdatePosition)
                                    *(float*)(w + 0xC0), *(float*)(w + 0xC4), *(float*)(w + 0xC8), *(float*)(w + 0x70),
                                    *(float*)(w + 0x150), *(float*)(w + 0x180), *(float**)(w + 0x140) ? (*(float**)(w + 0x140))[2] : -1.0f, *(float*)(w + 0x168),
                                    w[0x19D] ? " DISABLED" : "");
            }
            InterlockedIncrement(&g_wheelLogLines);
            LogLine("WHEELS chassis %p:%s", chassis, line);
        }
    }
}
static void ChassisDtor_hook(void* chassis) {
#if EA_ROADTEST
    LogLine("vehicle gone: chassis %p", chassis);
#endif
    moto::Gone(chassis); tanker::Gone(chassis); paint::Gone(chassis);
    for (auto& slot : g_wheelExt) {
        WheelExt* e = slot;
        if (e && e->chassis == chassis && InterlockedCompareExchangePointer((PVOID volatile*)&slot, nullptr, e) == e) delete e;
    }
    ChassisDtor_orig(chassis);
}
// sixwheel5 (Pablo driving): the stack cookie broke in CVehicleModule::GetAttrPhysicsChassis (0x140504C90), the vehicle scripts'
// chassis getter (CVehicle::UpdatePreSim -> NVehicleScript::CallScript): attribute "Wheels" (hash 0x40FB78E7) builds its list in
// a stack array of four (and "Axles" too: three fit). For a grown chassis the original is given a copy of the chassis that says
// four wheels: the scripts get the first four wheel objects (the real ones); wheels 4+ (no drive) stay native only.
typedef void* (*GetAttrChassisFn)(void* ret, void* state, void* a2, uint8_t* chassis, const char* name, uint32_t hash);
static GetAttrChassisFn GetAttrChassis_orig;
static uintptr_t A_GetAttrChassis = 0x140504C90, A_RearShare = 0x1405E4501;
static void* GetAttrChassis_hook(void* ret, void* state, void* a2, uint8_t* chassis, const char* name, uint32_t hash) {
    if (hash == 0x40FB78E7u && chassis && chassis[0x481] > 4) {
        alignas(16) uint8_t fake[0x500];
        memcpy(fake, chassis, sizeof(fake));
        fake[0x481] = 4;
        return GetAttrChassis_orig(ret, state, a2, fake, name, hash);
    }
    return GetAttrChassis_orig(ret, state, a2, chassis, name, hash);
}

static bool AddWheelExt(void* chassis) {
    WheelExt* e = new WheelExt();
    memset(e, 0, sizeof(*e));
    e->chassis = chassis;
    for (auto& slot : g_wheelExt)
        if (InterlockedCompareExchangePointer((PVOID volatile*)&slot, e, nullptr) == nullptr) return true;
    delete e;
    return false;
}
// ---- rigid axles of a six-wheel vehicle ----
// CVehicle::UpdateAxleJointInfo(vehicle, axle joint, undercarriage joint, wheel a, wheel b) puts an axle joint midway between two wheels
// and turns its x along them; the game calls it for wheels 0/1 (jnt_vpart_axle_front) and 2/3 (.._rear). After the rear call, a
// vehicle whose skeleton has the War Rig's joints (tools/carbodies/build_warrig.py RIG_JOINTS) gets the same for wheels 4/5, and
// its propeller shafts and tandem springs are aimed: their z looks at the next axle, turned the shortest way from the vehicle's z.
struct RigJoint { float pos[3], quat[4], scale[3]; };       // NAnimationSystem::CJointInfo (quat x y z w)
typedef void (*AxleJointFn)(uint8_t* vehicle, unsigned axleJoint, unsigned underJoint, unsigned char wheelA, unsigned char wheelB);
typedef void* (*GetAnimControlFn)(void* animatedModel);
typedef int (*FindBoneFn)(void* control, const uint32_t* nameHash);
typedef void (*JointFn)(void* control, int joint, RigJoint* info);
static AxleJointFn AxleJoint_orig;
static uintptr_t A_AxleJoint = 0x140583F70, A_GetAnimControl = 0x14067F2E0, A_FindBone = 0x140608AA0,
                       A_GetJoint = 0x140608F40, A_SetJoint = 0x140609020;
static const float RIG_NOSE = 0.20f, RIG_TANDEM = 1.66f;    // build_warrig.py NOSE, and the distance between its rear axles, unscaled
static uint32_t g_hRigFront, g_hRigAxle, g_hRigProp1, g_hRigProp2, g_hRigLeaf;
static volatile LONG g_rigLogged;

static void AimJoint(void* ctrl, int joint, const float* at, const float* to) {     // at: null = where it is
    if (joint <= 0) return;
    RigJoint j = {};
    ((JointFn)A_GetJoint)(ctrl, joint, &j);
    if (at) memcpy(j.pos, at, sizeof(j.pos));
    float d[3] = { to[0] - j.pos[0], to[1] - j.pos[1], to[2] - j.pos[2] };
    float n = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (!(n > 0.05f) || d[2] < 0.3f * n) return;            // no pose worth following
    float q[4] = { -d[1] / n, d[0] / n, 0.0f, 1.0f + d[2] / n };
    float m = sqrtf(q[0] * q[0] + q[1] * q[1] + q[3] * q[3]);
    for (int i = 0; i < 4; i++) j.quat[i] = q[i] / m;
    for (float& k : j.scale) k = 1.0f;
    ((JointFn)A_SetJoint)(ctrl, joint, &j);
}

// The War Rig's wheel blades use the game's grinding (the Opus' wheel spikes): a hit car's collision_damage_handler.xvmc takes the other
// car's grindingDamageScale (set in the container) and its wheel weakspots, but Grinding_CacheWheelWeakspots drops, for any car but
// the signature one, the wheels that nothing protects (CWeakspotGameObject +0x158 null; armoured enemies have their armour there).
// The wheel itself is put there: only that script and EnableWeakspot (which returns early on it) read the field, so it is taken
// back while the weakspot is not active (+0x100).
typedef uint8_t* (*GetLinkedFn)(void* vehiclePart);
static uintptr_t A_GetLinked = 0x14033D8E0, VT_WheelWeakspot = 0x1411F39A8;
static bool g_bladesOk;
static void RigBlades(void** wheels) {
    static volatile LONG logged;
    int marked = 0;
    for (int i = 0; i < 4; i++) {
        uint8_t* w = wheels[i] ? ((GetLinkedFn)A_GetLinked)(wheels[i]) : nullptr;
        if (!w || *(uintptr_t*)w != VT_WheelWeakspot) continue;
        void** by = (void**)(w + 0x158);
        if (w[0x100] && !*by) { *by = w; marked++; }
        else if (!w[0x100] && *by == w) *by = nullptr;
    }
    if (marked && InterlockedIncrement(&logged) <= 20) LogLine("rig blades: %d wheel weakspots marked for grinding", marked);
}

// dev telemetry. HitByCollision asks this twice: of the other car's wheels, 0 1 2 3 (grinding), and of the hit car's own weakspots to
// find the one that was struck, 3 2 1 0 on the War Rig (seen landing on bare ground, phototest warrig6). A new point asked first of
// wheel 0 is therefore a car against the blades.
typedef bool (*WheelCollidesFn)(uint8_t* weakspot, const float* point);
static WheelCollidesFn WheelCollides_orig;
static const uintptr_t A_WheelCollides = 0x140379360;
static bool WheelCollides_hook(uint8_t* w, const float* point) {
    bool hit = WheelCollides_orig(w, point);
    if (*(void**)(w + 0x158) == w) {
        static thread_local float last[3];
        static thread_local bool grinding;
        static volatile LONG asked, hits;
        static volatile ULONGLONG next;
        int wheel = *(int*)(w + 0x228);
        if (memcmp(last, point, sizeof(last)) != 0) { memcpy(last, point, sizeof(last)); grinding = wheel == 0; }
        if (!grinding) return hit;
        LONG n = wheel == 0 ? InterlockedIncrement(&asked) : asked;
        if (hit) {
            LONG h = InterlockedIncrement(&hits);
            ULONGLONG now = GetTickCount64();
            if (h <= 8 || now >= next) {
                next = now + 1000;
                LogLine("rig blades: car at %.2f %.2f %.2f in reach of wheel %d (contacts %ld, in reach %ld)", point[0], point[1], point[2], wheel, n, h);
            }
        } else if (wheel == 3 && n <= 8) {
            LogLine("rig blades: car contact at %.2f %.2f %.2f (contacts %ld)", point[0], point[1], point[2], n);
        }
    }
    return hit;
}

// CVehicleManagerStatEventHandler::SendGrindingEndedEvent: a car that was being ground is free again (its script did damage)
typedef void (*GrindEndedFn)(void* stats, void* vehicle, float seconds);
static GrindEndedFn GrindEnded_orig;
static const uintptr_t A_GrindEnded = 0x14059BD80;
static void GrindEnded_hook(void* stats, void* vehicle, float seconds) {
    static volatile LONG n;
    if (InterlockedIncrement(&n) <= 200) LogLine("rig blades: vehicle %p was ground, %.2f s", vehicle, seconds);
    GrindEnded_orig(stats, vehicle, seconds);
}

// dev telemetry: the call of a car's HitByCollision script function { CVehicle*, SHitByCollisionData*, index, dt }; offsets from
// CPhysicsModule::GetAttrCollisionHit (data 0xC0 bytes each: other object +0x88, self / other approach speed +0x98 / +0x9C, contact in
// the self / other frame +0x30 / +0x40)
typedef void (*HitCallFn)(void** call);
static HitCallFn HitCall_orig;
static const uintptr_t A_HitCall = 0x1405A8B10;
static uint8_t* volatile g_rigVehicle;
static void HitCall_hook(void** call) {
    const uint8_t* h = (const uint8_t*)call[1] + *(int*)(call + 2) * 0xC0;
    uint8_t* self = (uint8_t*)call[0]; uint8_t* other = *(uint8_t**)(h + 0x88); uint8_t* rig = g_rigVehicle;
    if (rig && other && (self == rig || other == rig)) {
        static volatile LONG n[2];
        static volatile ULONGLONG next[2];
        int k = other == rig;
        LONG c = InterlockedIncrement(&n[k]);
        ULONGLONG now = GetTickCount64();
        if (c <= 5 || now >= next[k]) {
            next[k] = now + 500;
            const float* p = (const float*)(h + (k ? 0x40 : 0x30));
            LogLine("rig blades: %s, at %.2f %.2f %.2f of the rig, approach %.2f %.2f, other %p (%ld)", k ? "a car is hit by the rig" : "the rig is hit",
                    p[0], p[1], p[2], *(const float*)(h + 0x98), *(const float*)(h + 0x9C), k ? self : other, c);
        }
    }
    HitCall_orig(call);
}

// The Rustlung's crane hook (tools/carbodies/build_wrecktruck.py HOOK_JOINT, at the boom's ring): a damped pendulum in the frame of its
// pivot, driven by the vehicle's velocity (CLandVehicle::GetVelocity; differences of the position would shake with the frame time) and
// turning. The world matrix (CVehicle::GetTransform: +0x208) has the axes in rows. One slot per truck.
// A locked part reads its joint only when it is made: CVehiclePart::UpdatePostSim (GetLockedTransform 0x1405E02A0) then places it by its
// own local matrix (+0xA8, rows, over the parent part's +0x68). So the part is turned, not the joint (hook1 turned the joint: nothing moved).
// CVehiclePart (0x250 bytes): children +0x1B0 (count +0x22C), bone +0x228, state +0x231 (0 locked); the vehicle's parts +0x640 (count +0x648).
static uint8_t* PartOnBone(uint8_t* parts, int count, int bone, int depth) {
    for (int i = 0; parts && i < count; i++) {
        uint8_t* p = parts + i * 0x250;
        if (*(uint16_t*)(p + 0x228) == bone && *(void**)(p + 0x1B8)) return p;      // with a model
        if (depth < 4)
            if (uint8_t* c = PartOnBone(*(uint8_t**)(p + 0x1B0), p[0x22C], bone, depth + 1)) return c;
    }
    return nullptr;
}
struct HookState { uint8_t* volatile v; double last; float x[3], u[3], vp[3], acc[3], arm[3]; float peak; double nextLog; int warm; };
static HookState g_hooks[4];
static uint32_t g_hHook;
static bool g_hookOk;
static uintptr_t A_LandGetVelocity = 0x140580830, A_VehGetTransform = 0x1405752D0;
static const float HOOK_CONE = 0.60f;                       // cosine of the widest swing (the booms are 63 and 67 degrees off plumb)
static double Now() {
    LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)f.QuadPart;
}
static void HookSwing(uint8_t* v, void* ctrl, int joint, const float HOOK_LEN) {    // pivot to the block's middle, m
    double now = Now();
    HookState* s = nullptr;
    for (auto& h : g_hooks) if (h.v == v) { s = &h; break; }
    for (int i = 0; !s && i < 4; i++) {
        uint8_t* old = g_hooks[i].v;
        if ((!old || now - g_hooks[i].last > 2.0) && InterlockedCompareExchangePointer((PVOID volatile*)&g_hooks[i].v, v, old) == old) {
            s = &g_hooks[i]; s->last = 0; s->nextLog = 0; s->peak = 0;
        }
    }
    if (!s) return;
    RigJoint j = {};
    ((JointFn)A_GetJoint)(ctrl, joint, &j);
    uint8_t* part = PartOnBone(*(uint8_t**)(v + 0x640), v[0x648], joint, 0);
    if (!part || part[0x231] != 0) return;                  // none, or torn off: the physics has it
    const float* m = (const float*)(v + 0x208);
    float vel[4] = {}, arm[3];
    ((void (*)(void*, float*))A_LandGetVelocity)(v, vel);
    for (int k = 0; k < 3; k++) arm[k] = j.pos[0] * m[k] + j.pos[1] * m[4 + k] + j.pos[2] * m[8 + k];
    float dt = (float)(now - s->last);
    s->last = now;
    if (!(dt < 0.25f)) {                                    // new, or not updated for a while: hang plumb
        for (int k = 0; k < 3; k++) { s->x[k] = k == 1 ? -HOOK_LEN : 0.f; s->u[k] = s->acc[k] = 0.f; s->arm[k] = arm[k]; }
        s->warm = 0;
        dt = 0.f;
    }
    if (dt > 0.05f) dt = 0.05f;
    if (dt > 1e-4f) {
        float f = dt / (0.08f + dt);
        for (int k = 0; k < 3; k++) {
            float vp = vel[k] + (arm[k] - s->arm[k]) / dt, a = s->warm ? (vp - s->vp[k]) / dt : 0.f;
            a = a > 25.f ? 25.f : a < -25.f ? -25.f : a;
            s->acc[k] += (a - s->acc[k]) * f;
            s->vp[k] = vp; s->arm[k] = arm[k];
        }
        s->warm = 1;
        int n = (int)(dt * 240.f) + 1;
        float h = dt / n;
        for (int i = 0; i < n; i++) {
            float p[3], len = 0;
            for (int k = 0; k < 3; k++) {                   // gravity, the pivot's acceleration, friction, the air
                s->u[k] += ((k == 1 ? -9.81f : 0.f) - s->acc[k] - 1.4f * s->u[k] - 0.05f * (s->vp[k] + s->u[k])) * h;
                p[k] = s->x[k] + s->u[k] * h;
                len += p[k] * p[k];
            }
            len = sqrtf(len);
            if (!(len > 0.01f)) { p[0] = p[2] = 0; p[1] = -1; len = 1; }
            for (int k = 0; k < 3; k++) { p[k] *= HOOK_LEN / len; s->u[k] = (p[k] - s->x[k]) / h; s->x[k] = p[k]; }
        }
    }
    float d[3], down;
    for (int r = 0; r < 3; r++) d[r] = (s->x[0] * m[4 * r] + s->x[1] * m[4 * r + 1] + s->x[2] * m[4 * r + 2]) / HOOK_LEN;
    down = -d[1];
    if (!(down > -2.f && down < 2.f)) { s->last = 0; return; }                         // not a number: start again
    if (down < HOOK_CONE) {                                 // against the boom's end: stop at the cone
        float side = sqrtf(d[0] * d[0] + d[2] * d[2]), want = sqrtf(1 - HOOK_CONE * HOOK_CONE);
        if (side > 1e-3f) { d[0] *= want / side; d[2] *= want / side; } else { d[0] = 0; d[2] = want; }
        d[1] = -HOOK_CONE;
        for (int k = 0; k < 3; k++) {
            s->x[k] = HOOK_LEN * (d[0] * m[k] + d[1] * m[4 + k] + d[2] * m[8 + k]);
            s->u[k] *= -0.2f;
        }
        down = HOOK_CONE;
    }
    // the part's axes at rest (the prop's x backwards, z to the left) turned as straight down turns to d
    float q[4] = { -d[2], 0.f, d[0], 1.f + down }, n = sqrtf(q[0] * q[0] + q[2] * q[2] + q[3] * q[3]);
    for (float& c : q) c /= n;
    static const float rest[3][3] = { { 0, 0, 1 }, { 0, 1, 0 }, { -1, 0, 0 } };
    float* local = (float*)(part + 0xA8);
    float first[4] = { local[0], local[2], local[5], local[8] };
    const float* world = (const float*)(part + 0x68);       // as the game placed it last: what is on the screen
    float shown = acosf(fmaxf(-1.f, fminf(1.f, world[4] * m[4] + world[5] * m[5] + world[6] * m[6]))) * 57.29578f;
    for (int r = 0; r < 3; r++) {
        const float* a = rest[r];                           // a + 2w (q x a) + 2 q x (q x a)
        float t[3] = { 2 * (q[1] * a[2] - q[2] * a[1]), 2 * (q[2] * a[0] - q[0] * a[2]), 2 * (q[0] * a[1] - q[1] * a[0]) };
        local[4 * r] = a[0] + q[3] * t[0] + q[1] * t[2] - q[2] * t[1];
        local[4 * r + 1] = a[1] + q[3] * t[1] + q[2] * t[0] - q[0] * t[2];
        local[4 * r + 2] = a[2] + q[3] * t[2] + q[0] * t[1] - q[1] * t[0];
    }
    float deg = acosf(down > 1.f ? 1.f : down) * 57.29578f;
    if (deg > s->peak) s->peak = deg;
    if (EA_RIGLOG && now >= s->nextLog) {                   // dev telemetry
        LogLine("hook %p: joint %d at %.2f %.2f %.2f (part axes %.2f %.2f %.2f %.2f), on screen %.1f deg, swing %.1f deg (x %.2f z %.2f), widest %.1f, speed %.1f m/s, dt %.4f", v, joint,
                j.pos[0], j.pos[1], j.pos[2], first[0], first[1], first[2], first[3], shown, deg, d[0], d[2], s->peak,
                sqrtf(vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2]), dt);
        s->nextLog = now + 1.0; s->peak = 0;
    }
}

// A locked part is drawn by its own local matrix (see PartOnBone), not by its joint: put the joint's pose there. Local = the joint in the
// frame of the part it hangs on; that one's place on the vehicle is its own local matrix (and so on up), so nothing waits for a frame.
static void PartFollowsJoint(uint8_t* v, void* ctrl, int joint) {
    if (joint <= 0) return;
    uint8_t* part = PartOnBone(*(uint8_t**)(v + 0x640), v[0x648], joint, 0);
    if (!part || part[0x231] != 0 || (part[0x22D] & 0x11)) return;      // none, torn off, or a wheel / steering part
    RigJoint j = {};
    ((JointFn)A_GetJoint)(ctrl, joint, &j);
    float n = j.quat[0] * j.quat[0] + j.quat[1] * j.quat[1] + j.quat[2] * j.quat[2] + j.quat[3] * j.quat[3];
    if (!(n > 0.9f && n < 1.1f) || !(fabsf(j.pos[0]) < 20 && fabsf(j.pos[1]) < 20 && fabsf(j.pos[2]) < 20)) return;
    float x = j.quat[0], y = j.quat[1], z = j.quat[2], w = j.quat[3];
    float m[4][3] = { { 1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w) },     // the axes in rows, then the place
                      { 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w) },
                      { 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y) }, { j.pos[0], j.pos[1], j.pos[2] } };
    uint8_t* up[4]; int ups = 0;
    for (uint8_t* p = *(uint8_t**)(part + 0x1A8); p; p = *(uint8_t**)(p + 0x1A8)) {
        if (ups == 4 || p[0x231] != 0 || (p[0x22D] & 0x11)) return;     // hangs on something that moves by itself
        up[ups++] = p;
    }
    while (ups--) {                                         // from the vehicle down to the part: times each one's inverse (no scale in them)
        const float* l = (const float*)(up[ups] + 0xA8);
        for (int r = 0; r < 4; r++) {
            float a[3];
            for (int k = 0; k < 3; k++) a[k] = m[r][k] - (r == 3 ? l[12 + k] : 0.f);
            for (int c = 0; c < 3; c++) m[r][c] = a[0] * l[4 * c] + a[1] * l[4 * c + 1] + a[2] * l[4 * c + 2];
        }
    }
    float* local = (float*)(part + 0xA8);
    for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) local[4 * r + c] = m[r][c];
}

// dev telemetry: where the rig's part on a joint is drawn (its world matrix +0x68 in the vehicle's frame) against the joint
static void LogRigPart(uint8_t* v, void* ctrl, const char* name, int joint) {
    RigJoint j = {};
    ((JointFn)A_GetJoint)(ctrl, joint, &j);
    uint8_t* part = PartOnBone(*(uint8_t**)(v + 0x640), v[0x648], joint, 0);
    if (!part) { LogLine("rig part %s: none on joint %d", name, joint); return; }
    const float *m = (const float*)(v + 0x208), *w = (const float*)(part + 0x68);
    float at[3], x[3], z[3];
    for (int i = 0; i < 3; i++) {
        const float* r = m + 4 * i;
        at[i] = (w[12] - m[12]) * r[0] + (w[13] - m[13]) * r[1] + (w[14] - m[14]) * r[2];
        x[i] = w[0] * r[0] + w[1] * r[1] + w[2] * r[2];
        z[i] = w[8] * r[0] + w[9] * r[1] + w[10] * r[2];
    }
    LogLine("rig part %s: joint %.3f %.3f %.3f quat %.3f %.3f %.3f, drawn %.3f %.3f %.3f x-tilt %.3f z-tilt %.3f, state %d flags %02X %02X", name,
            j.pos[0], j.pos[1], j.pos[2], j.quat[0], j.quat[1], j.quat[2], at[0], at[1], at[2], x[1], z[1], part[0x231], part[0x22D], part[0x22F]);
}

static void AxleJoint_hook(uint8_t* v, unsigned axleJoint, unsigned underJoint, unsigned char a, unsigned char b) {
    AxleJoint_orig(v, axleJoint, underJoint, a, b);
    if (a == 0) { PERF(CARS); paint::Car(v); }              // the collection's cars with a second paint (paint/paint.h)
    if (a != 2 || b != 3 || !axleJoint) return;
    void** wheels = *(void***)(v + 0x670);
    if (!wheels || *(void***)(v + 0x678) - wheels < 6 || !wheels[4] || !wheels[5]) return;
    PERF(RIG);
    void* ctrl = ((GetAnimControlFn)A_GetAnimControl)(v + 0x6B0);
    if (!ctrl) return;
    paint::Seen(v);                                         // the trucks with painted models change colour (paint/paint.h)
    int hook = g_hookOk ? ((FindBoneFn)A_FindBone)(ctrl, &g_hHook) : 0;
    int axle = ((FindBoneFn)A_FindBone)(ctrl, &g_hRigAxle);
    if (hook > 0) HookSwing(v, ctrl, hook, 0.50f);
    if (axle <= 0) { tanker::SeenTruck(v); return; }        // another six-wheel vehicle (Rustlung)
    if (((FindBoneFn)A_FindBone)(ctrl, &g_hHook) <= 0) {    // the War Rig (the canal truck has no blades)
        g_rigVehicle = v; tanker::SeenRig(v);
        if (g_bladesOk) RigBlades(wheels);
    } else tanker::SeenTruck(v);                            // Skullbox: its escorts' places, if it leads a convoy
    AxleJoint_orig(v, (unsigned)axle, 0, 4, 5);
    RigJoint c1 = {}, c2 = {};
    ((JointFn)A_GetJoint)(ctrl, (int)axleJoint, &c1);
    ((JointFn)A_GetJoint)(ctrl, axle, &c2);
    float nose = RIG_NOSE * (c2.pos[2] - c1.pos[2]) / RIG_TANDEM;
    if (!(nose > 0.02f && nose < 1.0f)) return;
    float in1[3] = { c1.pos[0], c1.pos[1], c1.pos[2] - nose }, out1[3] = { c1.pos[0], c1.pos[1], c1.pos[2] + nose },
          in2[3] = { c2.pos[0], c2.pos[1], c2.pos[2] - nose }, mid[3];
    for (int i = 0; i < 3; i++) mid[i] = (c1.pos[i] + c2.pos[i]) / 2;
    int p1 = ((FindBoneFn)A_FindBone)(ctrl, &g_hRigProp1), p2 = ((FindBoneFn)A_FindBone)(ctrl, &g_hRigProp2),
        leaf = ((FindBoneFn)A_FindBone)(ctrl, &g_hRigLeaf);
    AimJoint(ctrl, p1, nullptr, in1);
    AimJoint(ctrl, p2, out1, in2);
    AimJoint(ctrl, leaf, mid, c2.pos);
    int front = ((FindBoneFn)A_FindBone)(ctrl, &g_hRigFront);
    const struct { const char* name; int joint; } moved[] = { { "axle_0", front }, { "axle_1", (int)axleJoint }, { "axle_2", axle },
                                                              { "prop_1", p1 }, { "prop_2", p2 }, { "tandem", leaf } };
    static volatile LONG calls;
    LONG call = InterlockedIncrement(&calls);
    for (auto& k : moved) {
        if (EA_RIGLOG && (call % 300 == 0 || (call < 3000 && call % 20 == 0))) LogRigPart(v, ctrl, k.name, k.joint);   // as drawn last, before this frame's
        PartFollowsJoint(v, ctrl, k.joint);
    }
    LONG n = InterlockedIncrement(&g_rigLogged);
    if (EA_RIGLOG && (n <= 3 || (n < 12000 && n % 30 == 0) || n % 3600 == 0)) {    // dev telemetry: the axles' places against their wheels'
        const float* w[4];
        for (int i = 0; i < 4; i++) w[i] = (const float*)((uint8_t*)wheels[i + 2] + 0x160);
        LogLine("rig axles %p: joints %u/%d/%d/%d/%d, axle 1 y %.3f z %.3f (wheels part y %.3f %.3f), axle 2 y %.3f z %.3f (%.3f %.3f) tilt %.3f", v,
                axleJoint, axle, p1, p2, leaf, c1.pos[1], c1.pos[2], w[0][1], w[1][1], c2.pos[1], c2.pos[2], w[2][1], w[3][1], c2.quat[2] * 2.0f);
    }
}

static bool g_truckSteam;
// The same functions in the Steam executable (0x5628A448): matched by their instructions against the 2026-11-26 dump, one hit each,
// and the structure offsets they use compared with the GOG ones (2026-12-23, analysis/steam/truck_functions.py).
static void UseSteamTruckAddresses() {
    g_truckSteam = true;
    A_ApplyAction = 0x14254A220; A_ApplyActionCopied = 0x14254A42D; A_StoreTires = 0x142521020; A_ChassisReset = 0x142527C30;
    A_ChassisDtor = 0x1425379D0; A_GetAttrChassis = 0x1421263E0; A_RearShare = 0x14221CA42;
    A_AxleJoint = 0x1421B42A0; A_GetAnimControl = 0x141EEBCE0; A_FindBone = 0x142246AB0; A_GetJoint = 0x142246F90;
    A_SetJoint = 0x142247070; A_GetLinked = 0x141F1D2E0; VT_WheelWeakspot = 0x141287668; A_LandGetVelocity = 0x1421B0460;
    A_VehGetTransform = 0x1421A15D0;
}

static void TankerBlades(uint8_t* v) { void** wheels = *(void***)(v + 0x670); if (g_bladesOk && wheels && *(void***)(v + 0x678) - wheels >= 4) RigBlades(wheels); }
static void InstallRigAxles() {                             // fixed addresses (the caller checked the build), first bytes checked
    const struct { uintptr_t at; uint8_t b[8]; } want[] = {
        { A_AxleJoint, { 0x85, 0xD2, 0x0F, 0x84, (uint8_t)(g_truckSteam ? 0xCE : 0xCC), 0x04, 0x00, 0x00 } }, { A_FindBone, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83 } },
        { A_GetJoint, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C } }, { A_SetJoint, { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74 } },
        { A_GetAnimControl, { 0x48, 0x8B, 0x81, 0x10, 0x01, 0x00, 0x00, 0xC3 } } };
    for (auto& w : want)
        if (memcmp((const void*)w.at, w.b, sizeof(w.b)) != 0) { LogLine("rig axles: code differs at %llX, off", (unsigned long long)w.at); return; }
    static const uint8_t linked[] = { 0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x30 };
    g_bladesOk = memcmp((const void*)A_GetLinked, linked, sizeof(linked)) == 0;
    tanker::g_blades = TankerBlades; tanker::g_ordered = paint::WithTanker;
    static const uint8_t collides[] = { 0x4C, 0x8B, 0xDC, 0x49, 0x89, 0x5B, 0x08, 0x57 };
    MH_STATUS bc = MH_ERROR_NOT_EXECUTABLE;
    if (EA_RIGLOG && g_bladesOk && !g_truckSteam && memcmp((const void*)A_WheelCollides, collides, sizeof(collides)) == 0) {
        bc = MH_CreateHook((LPVOID)A_WheelCollides, (LPVOID)WheelCollides_hook, (LPVOID*)&WheelCollides_orig);
        if (bc == MH_OK) bc = MH_EnableHook((LPVOID)A_WheelCollides);
    }
    static const uint8_t ended[] = { 0x40, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x48, 0xC7 };
    MH_STATUS ge = MH_ERROR_NOT_EXECUTABLE;
    if (EA_RIGLOG && !g_truckSteam && memcmp((const void*)A_GrindEnded, ended, sizeof(ended)) == 0) {
        ge = MH_CreateHook((LPVOID)A_GrindEnded, (LPVOID)GrindEnded_hook, (LPVOID*)&GrindEnded_orig);
        if (ge == MH_OK) ge = MH_EnableHook((LPVOID)A_GrindEnded);
    }
    static const uint8_t hitCall[] = { 0x48, 0x8B, 0xC4, 0x55, 0x48, 0x8D, 0x68, 0xA1, 0x48, 0x81, 0xEC, 0xC0 };
    MH_STATUS hc = MH_ERROR_NOT_EXECUTABLE;
    if (EA_RIGLOG && !g_truckSteam && memcmp((const void*)A_HitCall, hitCall, sizeof(hitCall)) == 0) {
        hc = MH_CreateHook((LPVOID)A_HitCall, (LPVOID)HitCall_hook, (LPVOID*)&HitCall_orig);
        if (hc == MH_OK) hc = MH_EnableHook((LPVOID)A_HitCall);
    }
    if (EA_RIGLOG) LogLine("rig blades: contact telemetry %s, grinding event %s, hits %s", MH_StatusToString(bc), MH_StatusToString(ge), MH_StatusToString(hc));
    LogLine("rig blades: %s", g_bladesOk ? "on" : "code differs, off");
    g_hRigFront = Jenkins("jnt_vpart_axle_front"); g_hRigAxle = Jenkins("jnt_rig_axle_2"); g_hRigProp1 = Jenkins("jnt_rig_prop_1");
    g_hRigProp2 = Jenkins("jnt_rig_prop_2"); g_hRigLeaf = Jenkins("jnt_rig_leaf");
    g_hHook = Jenkins("jnt_rl_hook");
    static const uint8_t getVel[] = { 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x89, 0x20, 0x34, 0x00, 0x00, 0x48, 0x85, 0xC9, 0x74, 0x06 };
    static const uint8_t getMat[] = { 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0xC1, 0x48, 0x8B, 0xCA, 0x41, 0xB8, 0x40, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x90, 0x00, 0x02, 0x00, 0x00 };
    static const uint8_t getMatSteam[] = { 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xC8, 0x48, 0x89, 0xD1 };
    g_hookOk = memcmp((const void*)A_LandGetVelocity, getVel, sizeof(getVel)) == 0 && (g_truckSteam ?
        memcmp((const void*)A_VehGetTransform, getMatSteam, sizeof(getMatSteam)) : memcmp((const void*)A_VehGetTransform, getMat, sizeof(getMat))) == 0;
    LogLine("crane hook: %s", g_hookOk ? "on" : "code differs, off");
    MH_STATUS a = MH_CreateHook((LPVOID)A_AxleJoint, (LPVOID)AxleJoint_hook, (LPVOID*)&AxleJoint_orig);
    if (a == MH_OK) a = MH_EnableHook((LPVOID)A_AxleJoint);
    LogLine("rig axles: UpdateAxleJointInfo %s", MH_StatusToString(a));
}

static void InstallTireExt() {
    auto b = (uintptr_t)GetModuleHandleA(nullptr);
    unsigned stamp = ((const IMAGE_NT_HEADERS*)(b + ((const IMAGE_DOS_HEADER*)b)->e_lfanew))->FileHeader.TimeDateStamp;
    if (stamp == STEAM_EXE_TIMESTAMP && g_steamFormsAllowed) UseSteamTruckAddresses();
    else if (stamp != 0x566520B2) { LogLine("tire states of wheels 4+: unknown game build, off"); return; }
    InstallRigAxles();
    static const uint8_t copied[] = { 0x48, 0x89, 0xB3, 0x58, 0x02, 0x00, 0x00, 0x48, 0x89, 0xB3, 0x60, 0x02, 0x00, 0x00 };
    if (memcmp((const void*)A_ApplyActionCopied, copied, sizeof(copied)) != 0) { LogLine("tire states of wheels 4+: applyAction differs, off"); return; }
    // the detour: save the volatile registers, TiresCopied(rbx), restore, the two replaced stores, back
    uint8_t* cave = (uint8_t*)VirtualAlloc(nullptr, 128, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!cave) return;
    uint8_t* q = cave;
    auto emit = [&](std::initializer_list<uint8_t> v) { for (uint8_t x : v) *q++ = x; };
    auto emit64 = [&](uint64_t v) { memcpy(q, &v, 8); q += 8; };
    emit({ 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52, 0x41, 0x53 });   // push rax rcx rdx r8 r9 r10 r11
    emit({ 0x48, 0x83, 0xEC, 0x28 });                                             // sub rsp, 28h (16-aligned again)
    emit({ 0x48, 0x89, 0xD9 });                                                   // mov rcx, rbx (the chassis)
    emit({ 0x48, 0xB8 }); emit64((uint64_t)&TiresCopied);                        // mov rax, TiresCopied
    emit({ 0xFF, 0xD0 });                                                         // call rax
    emit({ 0x48, 0x83, 0xC4, 0x28 });                                             // add rsp, 28h
    emit({ 0x41, 0x5B, 0x41, 0x5A, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x58 });   // pop r11 r10 r9 r8 rdx rcx rax
    for (uint8_t x : copied) *q++ = x;                                            // mov [rbx+258h], rsi ; mov [rbx+260h], rsi
    emit({ 0xFF, 0x25, 0, 0, 0, 0 }); emit64(A_ApplyActionCopied + sizeof(copied)); // jmp back
    FlushInstructionCache(GetCurrentProcess(), cave, q - cave);
    MH_STATUS a = MH_CreateHook((LPVOID)A_ApplyAction, (LPVOID)ApplyAction_hook, (LPVOID*)&ApplyAction_orig);
    if (a == MH_OK) a = MH_EnableHook((LPVOID)A_ApplyAction);
    MH_STATUS st = MH_CreateHook((LPVOID)A_StoreTires, (LPVOID)StoreTires_hook, (LPVOID*)&StoreTires_orig);
    if (st == MH_OK) st = MH_EnableHook((LPVOID)A_StoreTires);
    MH_STATUS r = MH_CreateHook((LPVOID)A_ChassisReset, (LPVOID)ChassisReset_hook, (LPVOID*)&ChassisReset_orig);
    if (r == MH_OK) r = MH_EnableHook((LPVOID)A_ChassisReset);
    MH_STATUS d = MH_CreateHook((LPVOID)A_ChassisDtor, (LPVOID)ChassisDtor_hook, (LPVOID*)&ChassisDtor_orig);
    if (d == MH_OK) d = MH_EnableHook((LPVOID)A_ChassisDtor);
    static const uint8_t attrStart[] = { 0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x48, 0x8D, 0xAC, 0x24, 0x20, 0xFF, 0xFF, 0xFF };
    MH_STATUS ga = MH_ERROR_NOT_EXECUTABLE;
    const int skip = g_truckSteam ? 1 : 0;                  // the Steam prologue has no 40 prefix
    if (memcmp((const void*)A_GetAttrChassis, attrStart + skip, sizeof(attrStart) - skip) == 0) {
        ga = MH_CreateHook((LPVOID)A_GetAttrChassis, (LPVOID)GetAttrChassis_hook, (LPVOID*)&GetAttrChassis_orig);
        if (ga == MH_OK) ga = MH_EnableHook((LPVOID)A_GetAttrChassis);
    }
    LogLine("tire states of wheels 4+: script chassis getter (Wheels list) %s", MH_StatusToString(ga));
    // sixwheel6 (Pablo): the third axle's wheels carried load but never spun nor left tracks. NVehicleScript::UpdateTireState
    // (0x1405E4310) gives each tire a nominal load from its axle's index: 0 front share, 1 rear share, anything else 0 -> tire load
    // (state +8) 0 -> CPhysicsVehicleWheel::UpdateTireForces computes no force at all. The `jne` after `cmp [axle+2C7h], 1`
    // becomes `jb`: axles 1 and up take the rear share (no game vehicle has an axle 2).
    static const uint8_t rearShare[] = { 0x80, 0xB9, 0xC7, 0x02, 0x00, 0x00, 0x01, 0x75, 0x15 };
    bool shared = false;
    if (memcmp((const void*)A_RearShare, rearShare, sizeof(rearShare)) == 0) {
        DWORD old;
        if (VirtualProtect((LPVOID)(A_RearShare + 7), 1, PAGE_EXECUTE_READWRITE, &old)) {
            *(uint8_t*)(A_RearShare + 7) = 0x72;
            VirtualProtect((LPVOID)(A_RearShare + 7), 1, old, &old);
            FlushInstructionCache(GetCurrentProcess(), (LPCVOID)(A_RearShare + 7), 1);
            shared = true;
        }
    }
    LogLine("tire states of wheels 4+: axles 2+ take the rear axle's tire load share: %s", shared ? "patched" : "NOT patched");
    if (ga != MH_OK) d = ga;
    bool ok = a == MH_OK && st == MH_OK && r == MH_OK && d == MH_OK;
    if (ok) {
        uint8_t jump[14] = { 0xFF, 0x25, 0, 0, 0, 0 };
        uint64_t to = (uint64_t)cave; memcpy(jump + 6, &to, 8);
        DWORD old;
        if (VirtualProtect((LPVOID)A_ApplyActionCopied, sizeof(jump), PAGE_EXECUTE_READWRITE, &old)) {
            memcpy((void*)A_ApplyActionCopied, jump, sizeof(jump));
            VirtualProtect((LPVOID)A_ApplyActionCopied, sizeof(jump), old, &old);
            FlushInstructionCache(GetCurrentProcess(), (LPCVOID)A_ApplyActionCopied, sizeof(jump));
        } else ok = false;
    }
    g_tireExtReady = ok;
    LogLine("tire states of wheels 4+: applyAction %s, StoreTiresState %s, Reset %s, destructor %s, detour %s", MH_StatusToString(a),
            MH_StatusToString(st), MH_StatusToString(r), MH_StatusToString(d), ok ? "in place" : "NOT in place (chassis not grown)");
}

static void* ChassisCtor_hook(void* chassis, void* pfx, void* body) {
    void* r = ChassisCtor_orig(chassis, pfx, body);
    t_chassisMade = chassis;
    int want = t_wantWheels;
    if (want > 4 && !g_tireExtReady) {
        t_wantWheels = 0;
        LogLine("a vehicle with %d wheel parts: chassis NOT grown (tire states of wheels 4+ not ready)", want);
        want = 0;
    }
    if (want > 4) {
        t_wantWheels = 0;                                  // once per SetPropertiesParts call
        __try {
            uint8_t* c = (uint8_t*)chassis;
            unsigned w0 = c[0x481], a0 = c[0x482];
            SetNbWheels(chassis, (unsigned char)want);
            SetNbAxles(chassis, (unsigned char)((want + 1) / 2));
            bool ext = AddWheelExt(chassis);
            ((ChassisVoidFn)A_ChassisReset)(chassis);       // through the Reset hook: new wheels initialised, tires 4+ on their buffer
            if (!ext) LogLine("tire state table full");
            if (InterlockedIncrement(&g_chassisGrown) <= 20)
                LogLine("physics chassis %p grown from %u wheels / %u axles to %u / %u (the vehicle has %d wheel parts)", chassis, w0, a0,
                        c[0x481], c[0x482], want);
        } __except (EXCEPTION_EXECUTE_HANDLER) { LogLine("exception while growing a physics chassis"); }
    }
    return r;
}

// sixwheel2 (phototest): the six-wheel truck's chassis was grown, then the game ended with 0xC0000409 (a /GS stack cookie failure: some
// function with a per-wheel array of four on its stack). Diagnostic: __report_gsfailure (GOG 0x140FA1E84) logs the call stack (exe
// offsets) before the original ends the process; the caller of __security_check_cookie is the function that overflowed.
typedef void (*GsFailFn)(uintptr_t cookie);
static GsFailFn GsFail_orig;
static void GsFail_hook(uintptr_t cookie) {
    void* frames[16] = { 0 };
    USHORT n = RtlCaptureStackBackTrace(0, 16, frames, nullptr);
    char line[600] = "";
    size_t used = 0;
    uintptr_t base = (uintptr_t)GetModuleHandleA(nullptr);
    for (USHORT i = 0; i < n && used < sizeof(line) - 24; i++) {
        uintptr_t a = (uintptr_t)frames[i];
        used += _snprintf_s(line + used, sizeof(line) - used, _TRUNCATE, a >= base && a < base + 0x6000000 ? " exe+%llX" : " %llX",
                            (unsigned long long)(a >= base && a < base + 0x6000000 ? a - base : a));
    }
    LogLine("STACK COOKIE FAILURE (stack buffer overrun) - call stack:%s", line);
    GsFail_orig(cookie);
}

static void InstallMoreWheels() {
    {
        auto b = (uintptr_t)GetModuleHandleA(nullptr);
        if (((const IMAGE_NT_HEADERS*)(b + ((const IMAGE_DOS_HEADER*)b)->e_lfanew))->FileHeader.TimeDateStamp == 0x566520B2) {
            MH_STATUS g = MH_CreateHook((LPVOID)0x140FA1E84, (LPVOID)GsFail_hook, (LPVOID*)&GsFail_orig);
            if (g == MH_OK) g = MH_EnableHook((LPVOID)0x140FA1E84);
            LogLine("stack cookie failure logger (__report_gsfailure): %s", MH_StatusToString(g));
        }
    }
    uintptr_t parts = g_sigs[SIG_SETPARTS].resolved, ctor = g_sigs[SIG_CHASSISCTOR].resolved;
    SetNbWheels = (SetNbFn)g_sigs[SIG_SETNBWHEELS].resolved;
    SetNbAxles = (SetNbFn)g_sigs[SIG_SETNBAXLES].resolved;
    if (!parts || !ctor || !SetNbWheels || !SetNbAxles) { LogLine("more than four wheels: not installed (functions not found)"); return; }
    InstallTireExt();
    MH_STATUS a = MH_CreateHook((LPVOID)parts, (LPVOID)SetParts_hook, (LPVOID*)&SetParts_orig);
    if (a == MH_OK) a = MH_EnableHook((LPVOID)parts);
    MH_STATUS b = MH_CreateHook((LPVOID)ctor, (LPVOID)ChassisCtor_hook, (LPVOID*)&ChassisCtor_orig);
    if (b == MH_OK) b = MH_EnableHook((LPVOID)ctor);
    LogLine("more than four wheels: SetPropertiesParts %s, chassis constructor %s", MH_StatusToString(a), MH_StatusToString(b));
}

static void InstallFullEntry() {
    g_hCutEntryModifier = Jenkins("MOD_CUT_ENTRY");
    uintptr_t mod = g_sigs[SIG_RULESETMOD].resolved, trav = g_sigs[SIG_TRAVERSALEVENTS].resolved;
    if (!mod || !trav) { LogLine("full vehicle entry: not installed (functions not found)"); return; }
    MH_STATUS a = MH_CreateHook((LPVOID)mod, (LPVOID)RuleSetMod_hook, (LPVOID*)&RuleSetMod_orig);
    if (a == MH_OK) a = MH_EnableHook((LPVOID)mod);
    MH_STATUS b = MH_CreateHook((LPVOID)trav, (LPVOID)Traversal_hook, (LPVOID*)&Traversal_orig);
    if (b == MH_OK) b = MH_EnableHook((LPVOID)trav);
    LogLine("full vehicle entry (Dune Vessel Carrier): modifier %s, enter event %s", MH_StatusToString(a), MH_StatusToString(b));
}

#if EA_ENTERDIAG
// Names: CInteraction +0x20 = hash of its name; CInteractionGraphEntry / Exit +0x2C = hash of its name, +0x24 = hash of its
// animation state (S_ENTER_...): HashString = Jenkins (CInteraction::SetProperties, CInteractionGraph::SetEntryProperties /
// SetExitProperties). They are shown through the names of the Dune Vessel Carrier's and the Big Chief Chariot's interactions.
// CInteractionScriptCondition keeps its script path inline at +0x90.
static const char* const ENTER_NAMES[] = {
    "1.vehicle_speed_condition", "AL0_PullOut_Driver", "MOD_CUT_ENTRY", "MOD_DO_JUMP_TRANSITIONS", "AnimationLayer", "AnimationLayer1", "AnimationLayer2",
    "AnimationLayer3", "ClearPath At End", "ClearPath To End", "ClearPathAtAbandonPhysicsStart",
    "ClearPathAtAbandonPhysicsStartSlightlyForwardAndBehind", "ClearPathExtractedToEnd", "ClearPathForBoarder",
    "ClearPathToAbandonPhysicsStart", "ClearPathToExtracted", "Condition", "Condition1", "Condition2",
    "Extract.AnimationLayer", "Extract.InteractionGraph", "Extract.InteractionGraphPointNode1", "Extract.InteractionTrigger",
    "Extract.LinkedEconomyResource", "Pour.Interaction", "ResetModel3", "S_BOARDED_CORNER_FRONT_LEFT_JUMP_OFF_START",
    "S_BOARDED_CORNER_FRONT_RIGHT_JUMP_OFF_START", "S_BOARDED_ROOF_JUMP_OFF_START", "S_BOARD_FROM_GROUND_CORNER_FRONT_LEFT",
    "S_BOARD_FROM_GROUND_CORNER_FRONT_RIGHT", "S_BOARD_FROM_GROUND_DOOR_LEFT", "S_BOARD_FROM_GROUND_HOOD_FRONT_LEFT",
    "S_BOARD_FROM_GROUND_HOOD_FRONT_RIGHT", "S_DRIVER_ABANDON_RIGHT", "S_DRIVER_EXIT_FORWARD", "S_DRIVER_EXIT_LEFT",
    "S_DRIVER_EXIT_RIGHT", "S_DRIVE_CAR", "S_ENTER_VEHICLE_FROM_GROUND_LEFT", "S_ENTER_VEHICLE_FROM_GROUND_LEFT_NODOOR",
    "S_ENTER_VEHICLE_FROM_GROUND_RIGHT", "S_ENTER_VEHICLE_FROM_GROUND_RIGHT_NODOOR", "S_FINISH_FILL", "S_INSTANT_REFUEL",
    "S_INSTANT_REPAIR", "S_LAND_CORNER_BACK_LEFT", "S_LAND_CORNER_BACK_RIGHT", "S_LAND_CORNER_FRONT_LEFT",
    "S_LAND_CORNER_FRONT_RIGHT", "S_LAND_DOOR_LEFT", "S_LAND_DOOR_RIGHT", "S_LAND_HOOD_LEFT_FRONT", "S_LAND_HOOD_RIGHT_FRONT",
    "S_LAND_ROOF_FRONT", "S_LAND_ROOF_LEFT", "S_LAND_ROOF_RIGHT", "S_MOVE_TO_FILL", "S_PASSENGER_EXIT_LEFT",
    "S_PASSENGER_SEAT_IDLE", "S_PULL_CHARACTER_FROM_SEAT_LEFT", "S_PULL_CHARACTER_FROM_SEAT_LEFT_NODOOR",
    "S_PULL_CHARACTER_FROM_SEAT_RIGHT", "S_PULL_CHARACTER_FROM_SEAT_RIGHT_NODOOR", "SetContextFlag", "SetNodeDriverSeat",
    "allow.entry.from.ground", "economy_resource.fuel.interaction", "economy_resource.fuel.interaction_LS",
    "economy_resource.fuel.interaction_RS", "entry.corner.back.left", "entry.corner.back.right", "entry.corner.front.left",
    "entry.corner.front.left.from.ground", "entry.corner.front.right", "entry.corner.front.right.from.ground", "entry.default",
    "entry.door.left", "entry.door.left.from.ground", "entry.door.right", "entry.hijack.driver", "entry.hijack.passenger",
    "entry.hood.left.front", "entry.hood.left.front.from.ground", "entry.hood.right.front",
    "entry.hood.right.front.from.ground", "entry.nodoor.driver", "entry.nodoor.hijack.driver", "entry.nodoor.hijack.passenger",
    "entry.nodoor.passenger", "entry.pour_jerrycan", "entry.roof.front", "entry.roof.left", "entry.roof.right", "exit",
    "exit.abandon", "exit.driver", "exit.driver_forward", "exit.driver_passenger", "exit.passenger", "exit5", "exit6", "exit7",
    "fuel_not_full", "graph", "health_not_full", "interaction", "interaction.block_empty_parry",
    "interaction.board.from.ground", "interaction.entry", "interaction.exit", "interaction.fail.back.hold",
    "interaction.pull.out.driver", "interaction.refuel", "interaction.repair", "interaction.teleport.driverseat",
    "interaction.teleport.max.to.driverseat", "interaction.teleport.passengerseat", "interaction_context.boarding_targets",
    "interaction_context.repair_refuel", "interaction_context.seats", "is.door.locked", "is.entry.on.player.vehicle",
    "is_driving_enabled", "is_vehicle_unlocked_for_player", "message_start_filling", "message_stop_filling", "no_driver",
    "point.back.fail.to.hang.left", "point.back.fail.to.hang.right", "point.driver", "point.driver.hijack", "point.hood.left",
    "point.hood.right", "point.land.corner.back.left", "point.land.corner.back.right", "point.land.corner.front.left",
    "point.land.corner.front.right", "point.land.door.left", "point.land.door.right", "point.land.hood.left.front",
    "point.land.hood.right.front", "point.land.roof.front", "point.land.roof.left", "point.land.roof.right", "point.passenger",
    "point.passenger.hijack", "point.roof", "refuel_trigger", "repair_node", "repair_refuel_node", "repair_trigger",
    "transition.to.corner.front.left", "transition.to.corner.front.right", "transition.to.hood_left",
    "transition.to.hood_right", "transition.to.point.driver", "transition.to.point.passenger", "transition.to.roof",
    "trigger.corner.back.left", "trigger.corner.back.right", "trigger.corner.front.left", "trigger.corner.front.right",
    "trigger.door.left", "trigger.door.right", "trigger.driver", "trigger.hood.left.front", "trigger.hood.right.front",
    "trigger.near_car", "trigger.passenger", "trigger.roof.front", "trigger.roof.left", "trigger.roof.right",
    "upright_condition",
};
static uint32_t g_enterHash[sizeof ENTER_NAMES / sizeof *ENTER_NAMES];
static const char* HashName(uint32_t h, char* buf, size_t cap) {
    for (size_t i = 0; i < sizeof ENTER_NAMES / sizeof *ENTER_NAMES; i++)
        if (g_enterHash[i] == h) return ENTER_NAMES[i];
    _snprintf_s(buf, cap, _TRUNCATE, "#%08X", h);
    return buf;
}
static uint32_t U32At(const void* o, int off) {
    __try { return *(const uint32_t*)((const uint8_t*)o + off); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
static void EdgeName(const void* o, char* out, size_t cap) {        // entry / exit: "name [state] modifier"
    char a[16], b[16], c[16];
    uint32_t m = U32At(o, 0x28);
    _snprintf_s(out, cap, _TRUNCATE, "%s [%s]%s%s", HashName(U32At(o, 0x2C), a, sizeof a), HashName(U32At(o, 0x24), b, sizeof b),
        m ? " " : "", m ? HashName(m, c, sizeof c) : "");
}
static void ScriptName(const void* o, char* out, size_t cap) {
    out[0] = 0;
    __try {
        const char* c = (const char*)o + 0x90;
        if (!strncmp(c, "scripts/", 8)) { const char* sl = strrchr(c, '/'); strncpy_s(out, cap, sl ? sl + 1 : c, _TRUNCATE); }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static volatile LONG g_enterLines;
#define ENTERLOG(...) do { if (InterlockedIncrement(&g_enterLines) <= 4000) LogLine(__VA_ARGS__); } while (0)
static ULONGLONG g_enterStart;                       // tick of the last ENTER GRAPH / EXIT taken
static thread_local void* t_entry;                  // inside CInteractionGraphEntry::EvaluateConditions
struct LastResult { const void* obj; bool r; };
static LastResult g_last[4096];
static bool Changed(const void* obj, bool r) {        // log a condition / entry only when its result changes
    size_t h = ((uintptr_t)obj >> 4) & 4095;
    for (size_t i = 0; i < 4096; i++) {
        LastResult& e = g_last[(h + i) & 4095];
        if (e.obj == obj) { if (e.r == r) return false; e.r = r; return true; }
        if (!e.obj) { e.obj = obj; e.r = r; return true; }
    }
    return true;
}
typedef bool (*EvalFn)(void* self, void* proxy);
typedef void (*EnterFn)(void* proxy, void* node);
typedef void (*ActivateFn)(void* self, void* proxy, uint64_t x);
static EvalFn EntryEval_orig, ClearPathEval_orig, ScriptCondEval_orig;
static EnterFn EnterGraph_orig, EnterExit_orig;
static ActivateFn ActivateComp_orig;
static bool EntryEval_hook(void* self, void* proxy) {
    void* prev = t_entry; t_entry = self;
    bool r = EntryEval_orig(self, proxy);
    t_entry = prev;
    if (Changed(self, r)) { char n[200]; EdgeName(self, n, sizeof n); ENTERLOG("ENTERDIAG entry %p %s -> %s", self, n, r ? "valid" : "INVALID"); }
    return r;
}
static bool CondLog(const char* kind, void* self, bool r) {
    if (Changed(self, r)) {
        char n[128] = "";
        if (kind[0] == 's') ScriptName(self, n, sizeof n);
        ENTERLOG("ENTERDIAG   %s %p %s (entry %p) -> %s", kind, self, n, t_entry, r ? "pass" : "FAIL");
    }
    return r;
}
static bool ClearPathEval_hook(void* self, void* proxy) { return CondLog("clear path", self, ClearPathEval_orig(self, proxy)); }
static bool ScriptCondEval_hook(void* self, void* proxy) { return CondLog("script condition", self, ScriptCondEval_orig(self, proxy)); }
static uint32_t g_hCutEntry;
static volatile ULONGLONG g_cutEntryStart;             // tick of the last entry whose MOD_CUT_ENTRY was skipped
// The modifier (entry +0x28, node +0x10) is cleared while the game enters, then put back: the graph is shared by every car of the kind.
static bool SkipCutEntry(void* o, int off) {
    __try {
        uint32_t* m = (uint32_t*)((uint8_t*)o + off);
        if (*m == g_hCutEntry) { *m = 0; return true; }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return false;
}
static void RestoreCutEntry(void* o, int off) {
    __try { *(uint32_t*)((uint8_t*)o + off) = g_hCutEntry; } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static void EnterGraph_hook(void* proxy, void* entry) {
    char n[200]; EdgeName(entry, n, sizeof n);
    g_enterStart = GetTickCount64();
    bool cut = SkipCutEntry(entry, 0x28);
    if (cut) g_cutEntryStart = GetTickCount64();
    ENTERLOG("ENTERDIAG ENTER GRAPH by entry %p %s%s", entry, n, cut ? "  (MOD_CUT_ENTRY skipped)" : "");
    EnterGraph_orig(proxy, entry);
    if (cut) RestoreCutEntry(entry, 0x28);
}
static void EnterExit_hook(void* proxy, void* ex) {
    char n[200]; EdgeName(ex, n, sizeof n);
    g_enterStart = GetTickCount64();
    ENTERLOG("ENTERDIAG EXIT taken %p %s", ex, n);
    EnterExit_orig(proxy, ex);
}
static uint32_t g_hEntry, g_hExit, g_hTeleDriver, g_hTelePassenger, g_hTeleMax;
static void ActivateComp_hook(void* self, void* proxy, uint64_t x) {
    uint32_t h = U32At(self, 0x20);
    bool tele = h == g_hTeleDriver || h == g_hTelePassenger || h == g_hTeleMax;
    static void* lastSelf; static ULONGLONG lastStart;  // interaction.entry / exit run every frame near a car: once per entry or exit
    bool once = (h == g_hEntry || h == g_hExit) && (self != lastSelf || g_enterStart != lastStart);
    if (once) { lastSelf = self; lastStart = g_enterStart; }
    if (tele || once || Changed(self, true)) {         // the others: first run only (some run every frame)
        char b[16];
        ENTERLOG("ENTERDIAG interaction runs %p %s%s (+%llu ms)", self, HashName(h, b, sizeof b),
            tele ? "  <-- TELEPORT" : "", GetTickCount64() - g_enterStart);
    }
    ActivateComp_orig(self, proxy, x);
}
typedef void (*EnterNodeFn)(void* proxy, void* node);
static EnterNodeFn EnterNode_orig;
static void EnterNode_hook(void* proxy, void* node) {
    char a[16], b[16];
    bool cut = SkipCutEntry(node, 0x10);
    ENTERLOG("ENTERDIAG   node reached %p %s / %s%s (+%llu ms)", node, HashName(U32At(node, 8), a, sizeof a),
        HashName(U32At(node, 0x2C), b, sizeof b), cut ? "  (MOD_CUT_ENTRY skipped)" : "", GetTickCount64() - g_enterStart);
    EnterNode_orig(proxy, node);
    if (cut) RestoreCutEntry(node, 0x10);
}
static bool NearEnterExit() { return GetTickCount64() - g_enterStart < 8000; }
static void StackText(char* out, size_t cap) {            // return addresses, exe ones as AVAMain+RVA
    void* fr[14] = {};
    USHORT n = RtlCaptureStackBackTrace(2, 14, fr, nullptr);
    size_t used = 0; out[0] = 0;
    for (USHORT i = 0; i < n; i++) {
        uintptr_t a = (uintptr_t)fr[i];
        int w = a >= 0x140000000 && a < 0x142000000 ? _snprintf_s(out + used, cap - used, _TRUNCATE, " %llX", (unsigned long long)a)
                                                     : _snprintf_s(out + used, cap - used, _TRUNCATE, " ?%p", fr[i]);
        if (w <= 0) break;
        used += w;
    }
}
typedef void (*FadeFn)(void* mgr, float amount, const float* color);
static FadeFn FadeOut_orig, WorldFadeOut_orig;
static FadeFn FadeIn_orig, WorldFadeIn_orig;
static void FadeLog(const char* what, float seconds) {    // each call starts a fade (the float is its duration)
    static volatile LONG lines;
    if (InterlockedIncrement(&lines) > 300) return;
    char st[240]; StackText(st, sizeof st);
    ENTERLOG("ENTERDIAG   %s %.3f s (+%llu ms), from%s", what, seconds, GetTickCount64() - g_enterStart, st);
}
static void FadeOut_hook(void* mgr, float t, const float* color) { FadeLog("screen fade OUT", t); FadeOut_orig(mgr, t, color); }
static void WorldFadeOut_hook(void* mgr, float t, const float* color) { FadeLog("world fade OUT", t); WorldFadeOut_orig(mgr, t, color); }
static void FadeIn_hook(void* mgr, float t, const float* color) { FadeLog("screen fade in", t); FadeIn_orig(mgr, t, color); }
static void WorldFadeIn_hook(void* mgr, float t, const float* color) { FadeLog("world fade in", t); WorldFadeIn_orig(mgr, t, color); }
typedef void (*FadeMsgFn)(void* msg, void* ctx);
static FadeMsgFn FadeMsg_orig;
static void FadeMsg_hook(void* msg, void* ctx) {         // msg +0x18 = fade value, +0x1C = colour
    static volatile LONG lines; static ULONGLONG loggedFor;
    ULONGLONG start = g_cutEntryStart, now = GetTickCount64();
    bool skip = start && now - start < 4000;
    if (skip ? loggedFor != start : InterlockedIncrement(&lines) <= 40) {
        if (skip) loggedFor = start;
        float v = 0; __try { v = *(const float*)((const uint8_t*)msg + 0x18); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        ENTERLOG("ENTERDIAG   fade effect %.3f (+%llu ms since the entry)%s", v, now - start, skip ? "  IGNORED (entry with MOD_CUT_ENTRY)" : "");
    }
    if (!skip) FadeMsg_orig(msg, ctx);
}
struct FadeSample { float screenTime, worldTime, world, screen; uint32_t flags; uint8_t shouldFade; };
static bool ReadFadeSample(FadeSample& f) {
    __try {
        uint8_t* re = *(uint8_t**)0x141711700;
        if (!re) return false;
        uint8_t* pem = *(uint8_t**)(re + 0x158);
        if (!pem) return false;
        f.screenTime = *(float*)(pem + 0x240); f.worldTime = *(float*)(pem + 0x244);
        f.flags = *(uint32_t*)(pem + 0x24C);
        f.world = *(float*)(pem + 0x268); f.screen = *(float*)(pem + 0x278);
        f.shouldFade = *(uint8_t*)0x14171A3D3;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static DWORD WINAPI FadeSampler(void*) {
    FadeSample last = {}; bool have = false;
    static volatile LONG lines;
    for (;;) {
        Sleep(10);
        if (!g_enterStart || GetTickCount64() - g_enterStart > 6000) { have = false; continue; }
        FadeSample f;
        if (!ReadFadeSample(f)) continue;
        if (have && !memcmp(&f, &last, sizeof f)) continue;
        if (InterlockedIncrement(&lines) > 800) return 0;
        ENTERLOG("ENTERDIAG   post effects (+%llu ms): world %.3f screen %.3f | times %.2f/%.2f flags %08X shouldFade %u%s",
            GetTickCount64() - g_enterStart, f.world, f.screen, f.screenTime, f.worldTime, f.flags, f.shouldFade, have ? "" : "  (first)");
        last = f; have = true;
    }
}
static void InstallEnterDiag() {
    for (size_t i = 0; i < sizeof ENTER_NAMES / sizeof *ENTER_NAMES; i++) g_enterHash[i] = Jenkins(ENTER_NAMES[i]);
    g_hEntry = Jenkins("interaction.entry"); g_hExit = Jenkins("interaction.exit");
    g_hTeleDriver = Jenkins("interaction.teleport.driverseat"); g_hTelePassenger = Jenkins("interaction.teleport.passengerseat");
    g_hTeleMax = Jenkins("interaction.teleport.max.to.driverseat");
    g_hCutEntry = Jenkins("MOD_CUT_ENTRY");
    struct { int sig; void* hook; void** orig; } h[] = {
        { SIG_ENTRYEVAL, (void*)EntryEval_hook, (void**)&EntryEval_orig },
        { SIG_CLEARPATHEVAL, (void*)ClearPathEval_hook, (void**)&ClearPathEval_orig },
        { SIG_SCRIPTCONDEVAL, (void*)ScriptCondEval_hook, (void**)&ScriptCondEval_orig },
        { SIG_ENTERGRAPH, (void*)EnterGraph_hook, (void**)&EnterGraph_orig },
        { SIG_ACTIVATECOMP, (void*)ActivateComp_hook, (void**)&ActivateComp_orig },
        { SIG_ENTEREXIT, (void*)EnterExit_hook, (void**)&EnterExit_orig },
        { SIG_ENTERNODE, (void*)EnterNode_hook, (void**)&EnterNode_orig },
        { SIG_FADEOUT, (void*)FadeOut_hook, (void**)&FadeOut_orig },
        { SIG_WORLDFADEOUT, (void*)WorldFadeOut_hook, (void**)&WorldFadeOut_orig },
        { SIG_FADEIN, (void*)FadeIn_hook, (void**)&FadeIn_orig },
        { SIG_WORLDFADEIN, (void*)WorldFadeIn_hook, (void**)&WorldFadeIn_orig },
        { SIG_FADEEFFECT, (void*)FadeMsg_hook, (void**)&FadeMsg_orig },
    };
    if (((IMAGE_NT_HEADERS*)((uint8_t*)GetModuleHandleA(nullptr) + ((IMAGE_DOS_HEADER*)GetModuleHandleA(nullptr))->e_lfanew))
            ->FileHeader.TimeDateStamp == 0x566520B2) {
        CloseHandle(CreateThread(nullptr, 0, FadeSampler, nullptr, 0, nullptr));
        LogLine("ENTERDIAG post-effect sampler started (GOG)");
    } else LogLine("ENTERDIAG post-effect sampler: not the GOG build, off");
    for (auto& x : h) {
        uintptr_t f = g_sigs[x.sig].resolved;
        MH_STATUS st = MH_ERROR_NOT_EXECUTABLE;
        if (f) { st = MH_CreateHook((LPVOID)f, x.hook, x.orig); if (st == MH_OK) st = MH_EnableHook((LPVOID)f); }
        LogLine("ENTERDIAG hook %s: %s", g_sigs[x.sig].name, f ? MH_StatusToString(st) : "not found");
    }
}
#endif

static void InstallMod() {
    bool ok = true;
    auto base = (uintptr_t)GetModuleHandleA(nullptr);
    unsigned stamp = ((const IMAGE_NT_HEADERS*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew))->FileHeader.TimeDateStamp;
    LogLine("game build: %s; code in %d region(s)%s", stamp == 0x566520B2u ? "GOG (the one this was made on)" : stamp == STEAM_EXE_TIMESTAMP ?
        "Steam" : "not seen by the author -- please report how it works", g_scanRegions, g_steamFormsAllowed ? ", Steam forms allowed" : "");
    for (int i = 0; i < SIG_COUNT; i++) {
        if (IsDiagSig(i)) continue;
        bool found = ScanPatternText(g_sigs[i], g_sigs[i].pattern);
        g_sigSteamForm[i] = false;
        if (!found && !g_sigs[i].matches && SteamFormOf(i)) found = g_sigSteamForm[i] = ScanPatternText(g_sigs[i], SteamFormOf(i));
        LogLine("  %-40s %s (matches %d)%s%s", g_sigs[i].name, found ? "OK" : "--", g_sigs[i].matches, g_sigSteamForm[i] ? ", Steam form" : "",
            g_sigs[i].alreadyHooked ? " -- already hooked by another mod, chaining behind it" : "");
        if (!found && g_sigs[i].required) ok = false;
    }
    if (!ok && DropzoneArchangelRows() > GUI_ARCHANGEL_SLOTS) {
        MessageBoxA(NULL, "Enhanced Archangels is DISABLED on this game version, but an Archangel table with more than 16 entries "
            "is installed (dropzone\\vehicles\\archetypes.xlsc).\n\nThe garage WILL crash. Remove that file before playing.",
            "Mad Max - Enhanced Archangels", MB_OK | MB_ICONERROR);
        return;
    }
    if (!ok) {
        MessageBoxA(NULL, "Enhanced Archangels is DISABLED: it could not find the game functions it needs in this executable.\n\n"
            "The game is safe to play. Please report your game version to the mod author.", "Mad Max - Enhanced Archangels", MB_OK | MB_ICONWARNING);
        return;
    }
    for (int i = 0; i < TEXT_COUNT; i++) g_texts[i].id = Jenkins(g_texts[i].key);
    for (int i = 0; i < HINT_COUNT; i++) g_hintIds[i] = Jenkins(HINT_CARS[i]);
    g_hintLike = Jenkins("hauler_hint");
    InstallRaceTrophyHook();
    InstallOwnCarHooks();
    InstallFullEntry();
    InstallMoreWheels();
    if (g_tireExtReady) moto::Init(LogLine, Jenkins);       // needs the chassis constructor and destructor hooks
    else LogLine("motorcycle: off (the vehicle hooks are not in place)");
    InstallHorn();
    InstallTanker();
    InstallRoad();
    InstallPaint();
    moto::g_everyFrame = EveryFrame;
    static const uintptr_t getDriver = !paint::A ? 0 : paint::A->stamp == 0x566520B2 ? 0x1405A7B20 : paint::A->stamp == STEAM_EXE_TIMESTAMP ? 0x1421DC2E0 : 0;      // CVehicle::GetDriver
    if (getDriver) moto::g_driver = [](uint8_t* car) -> uint8_t* {
        void* sp[2] = {}; ((void* (*)(void*, void*, bool))getDriver)(car, sp, false);
        if (sp[1]) InterlockedDecrement((volatile long*)((uint8_t*)sp[1] + 8));
        return (uint8_t*)sp[0];
    };
#if EA_ROADTEST
    moto::g_nearLog = true; road::g_playersCar = []() -> void* { return moto::PlayersVehicle(); }; road::g_there = []() { static bool was; for (auto& s : moto::g_seen) if (s.is == 1 && s.enemys) was = true; return was; };
#endif
    moto::g_enemys = [](uint8_t* car) { return paint::A && paint::Alive(car) && ((bool (*)(void*))paint::A->IsAI)(car); };
#if EA_STEAMDIAG
    InstallSteamDiag();
#endif
#if EA_DOORDIAG
    InstallDoorDiag();
#endif
#if EA_MINEDIAG
    InstallMineDiag();
#endif
#if EA_ENTERDIAG
    InstallEnterDiag();
#endif
    {
        uintptr_t site = g_sigs[SIG_GARAGESTATE].resolved;              // mov rax,[rip+disp32]
        g_garageStateVar = (void**)(site + 7 + *(int32_t*)(site + 3));
        bool patched = InstallGuiFillPatch(site);
        MH_STATUS e2 = patched ? MH_OK : MH_ERROR_NOT_EXECUTABLE;
        LogLine("garage screen limit fix: %s (g_GarageState at %p, SetArchetypeGuiData at %p)",
            patched ? "patched" : "FAILED", (void*)g_garageStateVar, (void*)SetArchetypeGuiData);
        int rows = DropzoneArchangelRows();
        LogLine("dropzone Archangel table: %s", rows < 0 ? "none (vanilla 16)" : "present");
        if (rows > GUI_ARCHANGEL_SLOTS) LogLine("  %d Archangels in the table", rows);
        if (e2 != MH_OK && rows > GUI_ARCHANGEL_SLOTS)
            MessageBoxA(NULL, "Enhanced Archangels could not install its garage fix, but an Archangel table with more than 16 "
                "entries is installed (dropzone\\vehicles\\archetypes.xlsc).\n\nThe garage WILL crash. Remove that file before playing.",
                "Mad Max - Enhanced Archangels", MB_OK | MB_ICONERROR);
    }
#if EA_DEV
    InstallScriptLog();                 // diagnostics: game/GUI script output and errors into this log
    CloseHandle(CreateThread(nullptr, 0, GuiScriptLogThread, nullptr, 0, nullptr));
#endif
    InstallInstallNodePatch();
    InstallArchangelBonus();
    MH_STATUS c = MH_CreateHook((LPVOID)g_sigs[SIG_LOCRAW].resolved, (LPVOID)LocRaw_hook, (LPVOID*)&LocRaw_orig);
    MH_STATUS e = (c == MH_OK) ? MH_EnableHook((LPVOID)g_sigs[SIG_LOCRAW].resolved) : c;
    LogLine("string lookup hook: %s (%d texts)", MH_StatusToString(e), TEXT_COUNT);
}
