// select.h: a car's colour on the vehicle selection screen (Pablo, 2026-12-25: "ao colocar o mouse sobre o veiculo, apertar a tecla trocaria as cores").
//
// The screen is gui/ingame_collectibles2.guixc: a stronghold's garage (T beside the Magnum Opus). The pause menu's Collectibles is the same file, without the choice (Pablo). Our build of its scripts (tools/guixc/patch_vehicle_colours.py)
// calls Game.SetSelectedTrophyId every frame with the car under the mouse, and asks for its name and picture every frame. Both native functions are in
// GuiFragmentBundle_F.dll, listed by the hash of their names. The first tells us the car, and is where the key is read (the game itself stands still in the pause menu);
// the second, GameExt.GetRaceTrophy, copies the car's record into a buffer of its own: there the name's id becomes one of ours, "<name> - <colour>  [P]", and the pictures
// the colour's. Without our scripts nothing calls the first every frame, and the screen is the game's own.
#pragma once

namespace paint {
typedef void* (*Native1)(void* ret, void* state, const uint32_t* a);
typedef void* (*Native2)(void* ret, void* state, const void* a, const void* b);
static Native1 Selected_orig; static Native2 Trophy_orig;
static uint8_t* g_record;                                // GetRaceTrophy's buffer: SRaceTrophyGuiData, 0x30 bytes
static volatile int g_shown = -1; static volatile ULONGLONG g_shownAt;
// The colours that have a picture of their own, big (files of ..._race_trophies_...; the record has the path's hash) and small (the cell of the grid's sheet: ICON + the row's
// place here). tools/carbodies/colour_icons.py reads this list and makes them; the enemies' come from second_paint_pictures.py
struct Picture { const char* trophy; int colour; const char* usual; uint32_t from, to; };
static const uint8_t ICON = 48, SHEET_ROWS = 16;          // the first of these cells; how many rows the sheet has that holds them
static Picture g_pictures[] = {
    { "wreck_truck", 1, "test_big_img_01" },
    { "wreck_truck", 2, "test_big_img_01" },
    { "motorcycle", 1, "big_img_stronghold_07" },
    { "motorcycle", 2, "big_img_stronghold_07" },
    { "canal_truck", 2, "big_img_canal_truck" },
    { "canal_truck", 3, "big_img_canal_truck" },
    { "gastown_medium", 2, "big_img_stank_gum_05" },
    { "gastown_killcart", 2, "big_img_stank_gum_01_deadbed" },
    { "gastown_heavy", 2, "big_img_stank_gum_06_intruder" },
    { "gastown_processor", 2, "big_img_stank_gum_02_processor" },
    { "scrotus_metal_grinder", 2, "big_img_scrotus_00" },
    { "scrotus_rammerhead", 2, "big_img_scrotus_01" },
    { "scrotus_spotter", 2, "big_img_scrotus_02" },
    { "scrotus_spotter_armored", 2, "big_img_scrotus_03" },
    { "scrotus_spotter_armored_heavy", 2, "big_img_scrotus_04" },
    { "scrotus_fire_raider", 2, "big_img_scrotus_05" },
    { "scrotus_boarder_patrol", 2, "big_img_scrotus_06" },
    { "roadkill_rammerhead", 2, "big_img_roadkill_00" },
    { "roadkill_metal_grinder", 2, "big_img_roadkill_01" },
    { "roadkill_spotter", 2, "big_img_roadkill_02" },
    { "roadkill_spotter_armored", 2, "big_img_roadkill_03" },
    { "roadkill_spotter_armored_heavy", 2, "big_img_roadkill_04" },
    { "roadkill_fire_raider", 2, "big_img_roadkill_05" },
    { "roadkill_boom_bug", 2, "big_img_roadkill_06" },
    { "roadkill_crusher", 2, "big_img_roadkill_07" },
    { "roadkill_crusher_armored", 2, "big_img_roadkill_08" },
    { "roadkill_crusher_armored_heavy", 2, "big_img_roadkill_09" },
    { "war_rig", 2, "test_big_img_02" },
};

static bool Fresh() { return GetTickCount64() - g_shownAt < 500; }
static bool Pressed() {
    static bool was; DWORD pid = 0; const bool down = g_key && (GetAsyncKeyState(g_key) & 0x8000) != 0, hit = down && !was; was = down;
    if (!hit) return false;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid); return pid == GetCurrentProcessId();
}
static void Next(Choice& c) {
    int k = c.colour; do k = (k + 1) % (COLOURS + 1); while (!c.names[k]);
    char d[2] = { (char)('0' + k), 0 }; InterlockedExchange(&c.colour, k); AnyChosen();
    const bool saved = WritePrivateProfileStringA("Paint", c.trophy, d, g_ini) != 0;
    Say("paint: %s will be %s%s", c.trophy, c.names[k], saved ? "" : " (not saved: the .ini cannot be written)");
}
static uint32_t IdOf(const void* a) {                     // an XVM object: +8 points at the four bytes, the highest first (GuiFragmentBundle_F.dll+18000)
    const uint8_t* b = *(const uint8_t* const*)((const uint8_t*)a + 8); return (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 | b[3];
}
static void* Selected(void* ret, void* state, const uint32_t* a) {
    static uint32_t sent; static ULONGLONG sentAt; const ULONGLONG now = GetTickCount64(); uint32_t id = 0;
    __try {
        id = IdOf(a); int car = -1; for (int i = 0; i < (int)_countof(g_choices) && car < 0; i++) if (id == g_choices[i].id) car = i;
        const bool open = Fresh(), press = Pressed();
        if (g_shown != car && Say) { static int n; if (++n < 40) Say("paint: the screen shows %08X %s", id, car >= 0 ? g_choices[car].trophy : ""); }
        g_shown = car; g_last = car >= 0 ? id : 0; g_lastAt = now;
        if (press && open && car >= 0) Next(g_choices[car]);
        g_shownAt = now;
    } __except (EXCEPTION_EXECUTE_HANDLER) { static int n; if (Say && !n++) Say("paint: selection screen: the car's id cannot be read"); }
    if (id && id == sent && now - sentAt < 500) { memset(ret, 0, 16); return ret; }      // the game has it already: its queue takes 32 of these at a time
    sent = id; sentAt = now; return Selected_orig(ret, state, a);
}
static void* Selected_hook(void* ret, void* state, const uint32_t* a) { PERF(SCREEN); return Selected(ret, state, a); }
static void* Trophy_hook(void* ret, void* state, const void* a, const void* b) {
    void* r = Trophy_orig(ret, state, a, b);
    __try {
        uint32_t* d = (uint32_t*)g_record;
        for (const Choice& c : g_choices) {
            if (d[0] != c.id) continue;
            static volatile LONG told; if (Say && InterlockedIncrement(&told) <= 3) Say("paint: record of %s: %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X %08X (its name %08X)", c.trophy, d[0], d[1], d[2], d[3], d[4], d[5], d[6], d[7], d[8], d[9], d[10], d[11], c.name);
            if (!Fresh()) break;
            for (int k = 1; k < 12; k++) if (d[k] == c.name) d[k] = c.shown[c.colour];
            for (const Picture& p : g_pictures) if (p.colour == c.colour && !strcmp(p.trophy, c.trophy)) {
                for (int k = 1; k < 12; k++) if (d[k] == p.from) d[k] = p.to;
                uint8_t* sheet = (uint8_t*)(d + 8);      // columns, rows, cell
                if (sheet[0] == 5 && sheet[1] == SHEET_ROWS) sheet[2] = (uint8_t)(ICON + (&p - g_pictures));
            }
            break;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return r;
}
// the host's text lookup: is id one of ours? -> the car's own name's id, and what follows it
static uint32_t NameOf(uint32_t id, char** room, const char** colour) {
    static char text[_countof(g_choices)][COLOURS + 1][96];
    if (A) for (int i = 0; i < (int)_countof(g_choices); i++) for (int k = 0; k <= COLOURS; k++) if (g_choices[i].names[k] && g_choices[i].shown[k] == id) { *room = text[i][k]; *colour = g_choices[i].names[k]; return g_choices[i].name; }
    return 0;
}
static void Join(char* room, const char* name, const char* colour) { sprintf_s(room, 96, "%s - %s", name ? name : "", colour); }

static uintptr_t Native(HMODULE dll, uint32_t hash) {    // the table: ... <function, 8 bytes> <hash of its name> ...
    uint8_t* b = (uint8_t*)dll; const IMAGE_NT_HEADERS* nt = (const IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew); const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
    const uintptr_t code = (uintptr_t)b + s[0].VirtualAddress, end = code + s[0].Misc.VirtualSize;
    for (int i = 1; i < nt->FileHeader.NumberOfSections; i++) if (!memcmp(s[i].Name, ".data", 6))
        for (uint8_t *p = b + s[i].VirtualAddress + 8, *e = p + s[i].SizeOfRawData - 12; p < e; p += 8) if (*(uint32_t*)p == hash) { const uintptr_t f = *(uintptr_t*)(p - 8); if (f >= code && f < end) return f; }
    return 0;
}
#if EA_SOUNDLOG
// test builds: which sound mode the screens ask for, and when (GameGui.SetSoundModuleFunction: module, function, variable, value, "", "")
typedef void* (*Native6)(void*, void*, const void*, const void*, const void*, const void*, const void*, const void*); static Native6 Mode_orig;
static void Text(const void* a, char* out) {
    __try { const char* s = *(const char* const*)((const uint8_t*)a + 8); int i = 0; for (; i < 47 && s[i] >= 32 && s[i] < 127; i++) out[i] = s[i]; out[i] = 0; } __except (EXCEPTION_EXECUTE_HANDLER) { strcpy_s(out, 48, "?"); }
}
static void* Mode_hook(void* r, void* st, const void* a, const void* b, const void* c, const void* d, const void* e, const void* f) {
    char t[4][48]; Text(a, t[0]); Text(b, t[1]); Text(c, t[2]); Text(d, t[3]); if (Say) Say("sound mode: %s %s %s = %s", t[0], t[1], t[2], t[3]);
    return Mode_orig(r, st, a, b, c, d, e, f);
}
#endif
static DWORD WINAPI WaitForScreen(LPVOID hashes) {       // the DLL comes with the game's interface
    const uint32_t *h = (const uint32_t*)hashes; HMODULE dll = nullptr; for (int i = 0; i < 1200 && !(dll = GetModuleHandleA("GuiFragmentBundle_F.dll")); i++) Sleep(100);
    if (!dll) { Say("paint: no selection screen (GuiFragmentBundle_F.dll did not load)"); return 0; }
    __try {
        const uintptr_t sel = Native(dll, h[0]), tro = Native(dll, h[1]); const uint8_t* lea = nullptr;
        for (const uint8_t* p = (const uint8_t*)tro; tro && p < (const uint8_t*)tro + 0x180; p++) if (p[0] == 0x48 && p[1] == 0x8D && p[2] == 0x3D) { lea = p; break; }      // lea rdi, [the buffer]
        if (!sel || !lea) { Say("paint: no selection screen (functions %llX %llX, buffer %p)", (unsigned long long)sel, (unsigned long long)tro, lea); return 0; }
        g_record = (uint8_t*)lea + 7 + *(const int32_t*)(lea + 3);
        MH_STATUS a = MH_CreateHook((LPVOID)sel, (LPVOID)Selected_hook, (LPVOID*)&Selected_orig), b = MH_CreateHook((LPVOID)tro, (LPVOID)Trophy_hook, (LPVOID*)&Trophy_orig);
        if (a == MH_OK) a = MH_EnableHook((LPVOID)sel); if (b == MH_OK) b = MH_EnableHook((LPVOID)tro);
#if EA_SOUNDLOG
        const uintptr_t mode = Native(dll, h[2]); MH_STATUS c = mode ? MH_CreateHook((LPVOID)mode, (LPVOID)Mode_hook, (LPVOID*)&Mode_orig) : MH_ERROR_FUNCTION_NOT_FOUND; if (c == MH_OK) c = MH_EnableHook((LPVOID)mode); Say("sound mode: hook %s", MH_StatusToString(c));
#endif
        Say("paint: selection screen: %s, %s (record at %p)", MH_StatusToString(a), MH_StatusToString(b), g_record);
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("paint: selection screen: fault"); }
    return 0;
}
static void Screen(uint32_t (*hash)(const char*)) {
    static uint32_t h[3]; if (!A) return; h[0] = hash("SetSelectedTrophyId"); h[1] = hash("GetRaceTrophy"); h[2] = hash("SetSoundModuleFunction");
    for (Picture& p : g_pictures) {
        char t[200]; const char* const at = "textures/a00/gui/streamed/collectibles/vehicles/a00_gui_ingame_race_trophies_%s_alpha_dif.ddsc";
        sprintf_s(t, at, p.usual); p.from = hash(t); char own[80]; sprintf_s(own, "big_img_%s_c%d", p.trophy, p.colour); sprintf_s(t, at, own); p.to = hash(t);
    }
    CloseHandle(CreateThread(nullptr, 0, WaitForScreen, h, 0, nullptr));
}
}
