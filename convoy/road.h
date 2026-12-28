// Rustlung and Skullbox on the road (Pablo 2026-12-26): the driving Scrapulance is a road encounter of one vehicle. When the game asks for that encounter's
// cars, it gets the Scrapulance as ever, or one of our trucks with two escorts. Nothing of the game's own files changes: the two tables (global.bl,
// excel_data/entities_composition: encounter -> vehicles; entity_mapping: vehicle -> container) are answered from here for our entries only.
// The trucks: tools/carbodies/build_road_truck.py = the convoys' own Skullbox and Rustlung, with fuel or scrap, without what makes them leaders.
#pragma once
namespace road {
struct Hash { uint64_t key, value; };
struct Text { uint64_t key; const char* value; };
struct Profile { uint64_t id; const void* floats; uint64_t nFloats; const Hash* hashes; uint64_t nHashes; const Text* texts; uint64_t nTexts; };
static_assert(sizeof(Profile) == 0x38, "SAIProfile");
typedef bool (*ResolveFn)(void* manager, unsigned id, const Profile** out);
typedef void (*SayFn)(const char* fmt, ...);
static ResolveFn Composition_orig, Mapping_orig;
// the functions no pattern finds, in the two known versions (Steam's: the only place in the dump of 2026-11-26 with the same instructions, compared side by side)
struct Addresses { uint32_t stamp; uintptr_t Convoy, Levels, IsMissionCompleted, LogBook; };      // ResolveConvoysCompositionCritical, ResolveLevelValuesProfileOptional; CLogBook's; the log book
static const Addresses BUILDS[] = {
    { 0x566520B2, 0x1400491A0, 0x140049560, 0x1403024B0, 0x141719778 },
    { 0x5628A448, 0x141BC4990, 0x141BC4D90, 0x141ED7DA0, 0x1417FCF78 },
};
static const Addresses* A;                                                                // null: neither, no convoys of ours
static uintptr_t FindGame(uint32_t stamp) { for (const Addresses& b : BUILDS) if (b.stamp == stamp) A = &b; return A ? A->Convoy : 0; }
static SayFn Say;

static const unsigned SCRAPULANCE = 0x25498A08;                                          // the encounter: one Scrapulance (road_scrotus_1, road_scrotus_2: one of four each)
static const uint64_t LEADER = 0x42084110, SECOND = 0xCA91C3ED, THIRD = 0x60E9AF31, FILE_KEY = 0x93A90D40;
static const uint64_t ESCORT_1 = 0xA5F0540A, ESCORT_2 = 0x9F183C58;                      // a00_en_road_scrotus_stinkwheel_driver, .._rammerhead_driver: these roads' own cars
struct Truck { const char* name; const char* container; const char* entity; uint64_t id; bool installed; Text text; Hash cars[3]; Profile mapping, composition; };
#define ROAD_DIR "editor/entities/a00/encounters/exported/road/"
static Truck g_trucks[] = {
    { "Rustlung with scrap", "a00_en_road_scrotus_rustlung_scrap.ee", ROAD_DIR "a00_en_road_scrotus_rustlung_scrap.expentity" },
    { "Skullbox with scrap", "a00_en_road_scrotus_skullbox_scrap.ee", ROAD_DIR "a00_en_road_scrotus_skullbox_scrap.expentity" },
#if EA_ROADTEST
    { "enemy motorcycle", "a00_en_road_scrotus_moto.ee", ROAD_DIR "a00_en_road_scrotus_moto.expentity" },      // ini Test=14 (4 below), with one escort: 5, once Max sits in a vehicle: 6; the game's own car with a boarder, alone, instead: 7; as 6 with two motorcycles and one escort: 8; not in the draw
#endif
};
static bool g_buggy; static bool g_seated; static void* (*g_playersCar)(); static bool (*g_there)();                                      // tests: wait for him to sit in a vehicle
static bool g_all; static int g_only;                                                                       // tests: which of g_trucks, for g_test 1 (ini Test=1, 2)
static int g_test;                                                                       // tests: 1: every road encounter is the truck g_only; 3 (ini Test=9): every road encounter is the Scrapulance's, with the usual draw
static CRITICAL_SECTION g_lock;
static ULONGLONG g_asked; static int g_pick = -1; static unsigned g_last = ~0u;          // the graph asks once per car: the answer holds while it asks

static const int TRUCKS = 2;                                                             // of g_trucks in the draw
static int Pick() {                                                                      // -1: the Scrapulance, only where neither is installed (Pablo 2026-12-26: scrap on the roads, barrels in the convoys)
    const int only = g_test == 4 ? TRUCKS : g_test == 1 ? g_only : -1;
    if (only >= 0 && only < (int)_countof(g_trucks)) return g_trucks[only].installed ? only : -1;
    LARGE_INTEGER t; QueryPerformanceCounter(&t); const uint64_t r = (uint64_t)(t.QuadPart * 0x9E3779B97F4A7C15ull >> 33);
    int can[TRUCKS], n = 0;
    for (int i = 0; i < TRUCKS; i++) if (g_trucks[i].installed) can[n++] = i;
    return n ? can[r % n] : -1;
}
static bool OnRoad(void* manager, const Profile* p) {                                    // for g_test: an encounter of cars on the road
    const Profile* car = nullptr;
    return p && p->nHashes && Mapping_orig(manager, (unsigned)p->hashes[0].value, &car) && car && car->nTexts && strstr(car->texts[0].value, "a00_en_road_");
}
#if EA_ROADTEST
typedef int (*SetupFn)(void*, void*, unsigned); static SetupFn Setup_orig;               // GOG only: how often the game looks for a place for a road encounter
static int Setup_hook(void* p, void* node, unsigned pin) {
    static LONG n; const LONG k = InterlockedIncrement(&n); if (k <= 60) Say("road: the game looks for a place for encounter try %ld", k);
    return Setup_orig(p, node, pin);
}
#endif
// motorcycles with two enemies each (Pablo 2026-12-26; tools/carbodies/build_moto_enemy.py, two and guard). In convoys they take the place of escorts, never one more (the
// formation has no place for him: a crash); on the road one in so many of Scrotus's encounters of two or three cars is two of them and a Stinkwheel (with no car of the
// game's near, the riders' bodies are not drawn). The missions' convoys (1, 2) and unknown ones stay as they are.
#define GUARD_DIR "editor/entities/a00/activities/exported/convoy/guards/"
struct Bike { const char* name; const char* container; const char* entity; bool installed; uint64_t id; Text text; Profile mapping; };
static Bike g_roadBikes[] = {                                                             // each faction's own two people on it; in the order of g_encounters
    { "road's (Scrotus)", "a00_en_road_scrotus_moto.ee", ROAD_DIR "a00_en_road_scrotus_moto.expentity" },
    { "road's (Roadkill)", "a00_en_road_roadkill_moto.ee", ROAD_DIR "a00_en_road_roadkill_moto.expentity" },
    { "road's (Buzzards)", "a00_en_road_buzzards_moto.ee", ROAD_DIR "a00_en_road_buzzards_moto.expentity" },
    { "road's (Stank Gum)", "a00_en_road_gastown_moto.ee", ROAD_DIR "a00_en_road_gastown_moto.expentity" },      // a faction of its own to the game (16; Scrotus 2, Roadkill 3, Buzzards 4)
};
static bool RoadBike(const Bike* b) { return b >= g_roadBikes && b < g_roadBikes + _countof(g_roadBikes); }
static bool AnyRoadBike() { for (const Bike& b : g_roadBikes) if (b.installed) return true; return false; }
static Bike g_guardBike = { "convoys'", "scrotus_moto_1boarder.ee", GUARD_DIR "scrotus_moto_1boarder.expentity" };
// the Land Mover as a convoy's leader (Pablo 2026-12-26; tools/carbodies/build_landmover_leader.py)
static Bike g_landMover = { "Land Mover", "a00_ac_convoy_leader_landmover.ee", "editor/entities/a00/activities/exported/convoy/leader/a00_ac_convoy_leader_landmover.expentity" };
// the Big Chief Chariot, Stank Gum's car, as a convoy's leader (Pablo 2026-12-27; tools/carbodies/build_bigchief_leader.py)
static Bike g_bigChief = { "Big Chief Chariot", "a00_ac_convoy_leader_bigchief.ee", "editor/entities/a00/activities/exported/convoy/leader/a00_ac_convoy_leader_bigchief.expentity" };
static const uint64_t GUARD_SLOTS[2] = { 0xE4CE1F86, 0x4381CB33 };                       // the third and fourth escort: every convoy has them
static const unsigned ROUTE_13 = 0x37911EBC;                                              // it carries fuel (the game's small truck): the drawn truck with barrels leads it, always (Pablo's rule, 2026-12-26)
static struct Convoy { unsigned id; int bikes; bool truck; const char* ours; unsigned like; const Bike* lead; Profile profile; Hash cars[16]; int said; } g_convoys[] = {
    { 0x65A95519, 1 }, { 0x119E9CA7, 1 }, { ROUTE_13, 1, true }, { 0xFA35377D, 1, true }, { 0xC3B57072, 1, true },      // 5; 4, 6, 11; 13; 7; 9, 12: four or five escorts
    { 0x4D7CBDB7, 2, true }, { 0x1DA45CF5, 2 }, { 0xC16A7727, 2 },                                            // 8, 10; 3; 14: six or seven
    // a convoy of our own that goes like one of the game's (its list; 47DB4875 = a truck and five cars, used by none of the 14): the drawn truck and two motorcycles, always
    { 0x66A0493C, 0, false, "Rot 'n' Rusties", 0x47DB4875, &g_landMover },                               // hash of worldrepop_convoy4_cars; always the Land Mover, and armoured cars only
    { 0x65A2BD47, 0, false, "The Dunes", 0x47DB4875, &g_bigChief },                                      // hash of worldrepop_convoy5_cars; always the Big Chief Chariot
    { 0xB00D9BC9, 2, true, "Knit Sack", 0x47DB4875 },                                                        // hash of worldrepop_convoy3_cars
};
// every road encounter of the four factions (tools/carbodies/encounters/read_tables.py gog <faction>), of one, two or three cars, and whose it is (g_roadBikes). Not here: the driving
// Scrapulance's (25498A08, it stays the trucks')
static const struct { unsigned id; int whose; } g_encounters[] = {
    { 0xF9FC822D, 0 }, { 0x5F9E06AD, 0 }, { 0x9105E5C7, 0 }, { 0x44EA0023, 0 },
    { 0x777751D0, 0 }, { 0x479CF6FF, 0 }, { 0xA489C605, 0 }, { 0x97BE58E4, 0 }, { 0x9344F0CA, 0 }, { 0x3E4A249A, 0 }, { 0xFD9ED98A, 0 }, { 0xC1DABC1C, 0 },
    { 0xE1BE5362, 0 }, { 0x94608FF5, 0 }, { 0xB45AFF64, 0 }, { 0xC9D77995, 0 }, { 0xB8ED2869, 0 }, { 0x4234060F, 0 }, { 0xD6B8E0D7, 0 }, { 0xED465522, 0 },
    { 0x15D0BCB0, 0 },
    { 0x36FE866D, 1 }, { 0x58A70EA3, 1 }, { 0xC7586DB0, 1 },
    { 0x6F67BFE6, 1 }, { 0x2ED1AB3B, 1 }, { 0x5B29187A, 1 }, { 0x14DC6915, 1 }, { 0x044E29C6, 1 }, { 0x529F5EBE, 1 }, { 0xB72762B8, 1 }, { 0x24C0BDC0, 1 },
    { 0x4A4EC954, 1 },
    { 0x411045BE, 1 }, { 0xA29DD1CA, 1 }, { 0x61F45B5E, 1 }, { 0xA621DAFA, 1 }, { 0xAB0344CB, 1 }, { 0x274768A3, 1 }, { 0x7E616A09, 1 }, { 0xA3302334, 1 },
    { 0xE0AE6F23, 2 }, { 0x66B2B48E, 2 }, { 0xC94B64F4, 2 },
    { 0x173B20E9, 2 }, { 0xA10C009A, 2 }, { 0x14ECE20D, 2 }, { 0xE6FA16B5, 2 }, { 0xD5F23B5C, 2 }, { 0xB3085EC4, 2 }, { 0xF0FDC8EE, 2 }, { 0xB521EFC8, 2 },
    { 0xDE9CD1DA, 2 },
    { 0xDC7B3A62, 2 }, { 0x292E0BFD, 2 }, { 0x9B7B7E67, 2 }, { 0x486AA8A5, 2 },
    { 0xAC268B79, 3 }, { 0x8D518F97, 3 }, { 0x0B53D563, 3 }, { 0x6307EA0A, 3 },
};
static bool g_bikeTest, g_bikeAny; static int g_bikeAs = -1; static volatile LONG g_bikeAsked;                                // tests; how often the road motorcycle was asked for
static Hash g_bikeCars[_countof(g_encounters) + 1][3]; static Profile g_bikeGroups[_countof(g_encounters) + 1];      // one per encounter, the last one for the tests: the game may still hold the one before
static int g_bikeShare;                                       // percent of those encounters
static ResolveFn Convoy_orig; static bool g_convoyBikes;                                  // the ini: bikes among the escorts of the game's own convoys
static bool g_convoyTrucks;                                                               // the ini: the seven free routes are shared out (g_plans below)
// Convoys of our own (World Repop, tools/carbodies/convoy): their list of vehicles is ours too, the game does not know its id. A vehicle of ours that is not installed: the game's.
// The leader is drawn each time a convoy is born (Pablo 2026-12-26): Skullbox or Rustlung, always with barrels (scrap drives on the roads), and one of the three paints. The War R.I.P.'s routes keep the War R.I.P.
#define LEADER_DIR "editor/entities/a00/activities/exported/convoy/leader/"
static Bike g_leaders[] = {
    { "Skullbox with fuel", "a00_ac_convoy_leader_skullbox.ee", LEADER_DIR "a00_ac_convoy_leader_skullbox.expentity" },
    { "Rustlung with fuel", "a00_ac_convoy_leader_rustlung.ee", LEADER_DIR "a00_ac_convoy_leader_rustlung.expentity" },
};
// the War R.I.P. has a container of its own name as well (until convoy42 it stood in for the game's fuel truck, a00_ac_convoy_leader_fueler.ee): Steam's patch archive holds a list of that
// container's files (.ee.toc) and the game leaves out whatever is not on it, 151 of ours, the health script among them: a null script, two crashes (2026-12-27)
static Bike g_warRip = { "War R.I.P.", "a00_ac_convoy_leader_warrip.ee", LEADER_DIR "a00_ac_convoy_leader_warrip.expentity" };
static int g_leaderTest;                                                                  // [Tests] ConvoyLeader=1, 2: always this one, 5: one after the other
struct Draw { unsigned convoy; ULONGLONG asked; int leader, paint; };
static Draw g_draws[8]; static Draw* g_lastDraw;                                          // the graph asks once per car: a draw holds while it asks
static unsigned Dice() { static unsigned s; LARGE_INTEGER t; QueryPerformanceCounter(&t); if (!s) s = (unsigned)t.QuadPart | 1; s ^= (unsigned)t.QuadPart * 0x9E3779B9u; if (!s) s = 1; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s >> 8; }
static const Bike* DrawnLeader(unsigned convoy) {                                        // under g_lock; null: none of ours is installed
    Draw* d = nullptr; for (Draw& x : g_draws) if (x.convoy == convoy) d = &x;
    if (!d) { d = &g_draws[0]; for (Draw& x : g_draws) if (x.asked < d->asked) d = &x; *d = { convoy }; }
    const ULONGLONG now = GetTickCount64();
    if (!d->asked || now - d->asked > 20000) {
        int can[_countof(g_leaders)], n = 0;
        for (int i = 0; i < (int)_countof(g_leaders); i++) if (g_leaders[i].installed && (g_leaderTest < 1 || g_leaderTest > (int)_countof(g_leaders) || g_leaderTest == i + 1)) can[n++] = i;
        d->leader = n ? can[Dice() % n] : -1; d->paint = 1 + Dice() % 3; if (g_leaderTest >= 5 && n) { static int turn; d->leader = can[turn % n]; d->paint = 1 + turn++ % 3; }
        Say("convoy %08X: led by %s, paint %d", convoy, n ? g_leaders[d->leader].name : "the game's truck", d->paint);
    }
    d->asked = now; g_lastDraw = d;
    return d->leader < 0 ? nullptr : &g_leaders[d->leader];
}
static int LeaderPaint(const char* family) {                                             // paint.h: an enemy's truck has just appeared; 0: no convoy's
    const Draw* d = g_lastDraw; if (!d || d->leader < 0 || GetTickCount64() - d->asked > 120000) return 0;
    return strcmp(family, d->leader == 0 ? "canaltruck" : "wrecktruck") ? 0 : d->paint;
}
static const uint64_t CONVOY_LEADER = 0x6FBB4E7F, GAME_TRUCK = 0xA56980F4, GAME_GUARD = 0x923BD84F, GAME_GRINDER = 0x06F6D475;      // scrotus_convoy_leader_truck, scrotus_rammerhead_db, scrotus_metalgrinder_db
static const uint64_t CONVOY_SLOTS[5] = { 0xD89FB74B, 0xD950BF1E, 0xE4CE1F86, 0x4381CB33, 0xB1CBD58B };
static bool g_allBikes; static Hash g_heightsCars[8]; static Profile g_heights = { 0x0697F16E };                    // The Heights: hash of worldrepop_convoy2_cars
// The game's seven free routes shared out (Pablo 2026-12-27): the War R.I.P. leads 3, 7 and 14, the drawn Skullbox or Rustlung 8, 10, 9 and 12 (the game gives 8 and 10 one list, 9 and 12 another).
// Escorts: the game's own guards in their heaviest armour and two of our motorcycles, seven in all: the game's formation has seven places, and its big convoys once stopped appearing with more.
// The Carnewagon brings five people: with it a convoy has 16, more than the 13 the game allows (MorePeople below).
// The other routes got the same the day after they were tried (Pablo: "all routes need to receive the escort upgrade"): 5, 4 and 6 (Fuel Veins) and 11 (Dry Gustie) with the War R.I.P.,
// 13 (Colossus), Knit Sack with the drawn truck, Rot 'n' Rusties with the Land Mover. For Dry Gustie he named nine: two Sideblenders, two Speedstas, two Flamergamers, two motorcycles and a
// Carnewagon. The eighth and ninth place are in Enhanced Convoys' car_combat.blo; without that file it has the first seven. The game gives 4, 6 and 11 one list: which one is asked for is told by where Max is.
static const uint64_t BIKE = 1;                                                          // one of our motorcycles
static const uint64_t SPEEDSTA = 0xB4A4EA84, FLAMERGAMER = 0x27515F9F, CARNEWAGON = 0x7BA76C8A;      // scrotus_stinkwheel_level2_db (a second man), _level3_db, scrotus_redneckexpress_4boarders_thunderstick_db
static const uint64_t PLAN_SLOTS[9] = { 0xD89FB74B, 0xD950BF1E, 0xE4CE1F86, 0x4381CB33, 0xB1CBD58B, 0xB49EC145, 0x4DA5C974, 0x23DDBD0D, 0x928325D0 };
static bool g_ninePlaces;                                                                // the installed car_combat.blo has the last two
enum Lead { DRAWN, WAR, LAND_MOVER, BIG_CHIEF };
static const unsigned ROUTES_4_6_11 = 0x119E9CA7, ROUTE_1 = 0x29EB2F83;
static struct Plan { unsigned id; const char* routes; Lead lead; uint64_t guards[9]; int people; Profile profile; Hash cars[10]; int said; } g_plans[] = {
    { 0x1DA45CF5, "3", WAR, { BIKE, GAME_GUARD, GAME_GRINDER, GAME_GRINDER, SPEEDSTA, BIKE, SPEEDSTA } },
    { 0xFA35377D, "7", WAR, { BIKE, GAME_GUARD, GAME_GRINDER, GAME_GRINDER, SPEEDSTA, BIKE, SPEEDSTA } },
    { 0xC16A7727, "14", WAR, { BIKE, GAME_GUARD, GAME_GRINDER, GAME_GRINDER, SPEEDSTA, BIKE, SPEEDSTA } },
    { 0x4D7CBDB7, "8 or 10", DRAWN, { BIKE, FLAMERGAMER, CARNEWAGON, GAME_GRINDER, SPEEDSTA, BIKE, SPEEDSTA } },
    { 0xC3B57072, "9 or 12", DRAWN, { BIKE, FLAMERGAMER, CARNEWAGON, GAME_GRINDER, SPEEDSTA, BIKE, SPEEDSTA } },
    { 0x65A95519, "5", WAR, { BIKE, GAME_GUARD, GAME_GRINDER, GAME_GRINDER, SPEEDSTA, BIKE, SPEEDSTA } },
    { ROUTES_4_6_11, "4 or 6 (Fuel Veins)", WAR, { BIKE, GAME_GUARD, GAME_GRINDER, GAME_GRINDER, SPEEDSTA, BIKE, SPEEDSTA } },
    { ROUTES_4_6_11, "11 (Dry Gustie)", WAR, { BIKE, FLAMERGAMER, CARNEWAGON, GAME_GRINDER, SPEEDSTA, BIKE, GAME_GRINDER, SPEEDSTA, FLAMERGAMER } },
    { ROUTE_1, "1 (Grit Canyons)", DRAWN, { BIKE, FLAMERGAMER, CARNEWAGON, GAME_GRINDER, SPEEDSTA, BIKE, SPEEDSTA } },       // once its mission is done: DimRimDone
    { ROUTE_13, "13", DRAWN, { BIKE, FLAMERGAMER, CARNEWAGON, GAME_GRINDER, SPEEDSTA, BIKE, SPEEDSTA } },
    { 0xB00D9BC9, "Knit Sack", DRAWN, { BIKE, FLAMERGAMER, CARNEWAGON, GAME_GRINDER, SPEEDSTA, BIKE, SPEEDSTA } },
    { 0x66A0493C, "Rot 'n' Rusties", LAND_MOVER, { BIKE, GAME_GUARD, GAME_GRINDER, GAME_GRINDER, GAME_GUARD, BIKE, GAME_GUARD } },
    // the most that fits (Pablo: "com o numero maximo de integrantes e veiculos"): all nine places, twenty people; two Carnewagons bring ten of them
    { 0x65A2BD47, "The Dunes", BIG_CHIEF, { BIKE, GAME_GUARD, CARNEWAGON, CARNEWAGON, GAME_GRINDER, BIKE, GAME_GRINDER, GAME_GUARD, FLAMERGAMER }, 24 },
};
// 4, 6 or 11: the middle of each route (tools/carbodies/convoy/regions.py; they reach 771, 831 and 862 m from it). The graph asks once per car: an answer holds while it asks
static bool DryGustie() {
    static ULONGLONG asked; static bool dry; const ULONGLONG now = GetTickCount64();
    if ((!asked || now - asked > 20000) && moto::g_max) {
        static const float at[3][2] = { { -3679.f, 1319.f }, { -5301.f, 3025.f }, { -1997.f, 2663.f } }; const float* m = (const float*)(moto::g_max + 0x1D8) + 12; float best = 1e30f;
        for (int i = 0; i < 3; i++) { const float x = m[0] - at[i][0], z = m[2] - at[i][1], d = x * x + z * z; if (d < best) { best = d; dry = i == 2; } }
        Say("convoy %08X: Max at %.0f %.0f: %s", ROUTES_4_6_11, m[0], m[2], dry ? "11, Dry Gustie" : "4 or 6, Fuel Veins");
    }
    asked = now; return dry;
}
// Route 1 belongs to the story until mission mm1038 (Dim Rim) is done: its truck carries the mission's distance triggers and objective, so the convoy stays the game's till then. Afterwards it is
// one like the others (Pablo 2026-12-27: Skullbox or Rustlung, heavy armour, seven escorts: a short route). The log book's own question, as Enhanced Convoys asks it.
static bool DimRimDone() {
    static const uint8_t head[7] = { 0x48, 0x8B, 0x81, 0xB8, 0x04, 0x00, 0x00 }; static const unsigned mm1038 = 0x946AF1C1; static int said = -1;
    bool done = false;
    __try { if (A && !memcmp((const void*)A->IsMissionCompleted, head, sizeof head)) if (void* book = *(void**)A->LogBook) done = ((bool (*)(void*, const unsigned*))A->IsMissionCompleted)(book, &mm1038); } __except (EXCEPTION_EXECUTE_HANDLER) { done = false; }
    if (said != (int)done) { said = done; Say("convoy %08X, route 1: the Dim Rim mission is %s", ROUTE_1, done ? "done: ours" : "not done: the game's own"); }
    return done;
}
// How many people the game allows at a time: 13, the dead and those still to come included. Over that it takes away vehicles that are already there, in a convoy's birth the leader, which is
// made first, and the convoy is cancelled and tried again for ever (found 2026-12-27 with the Carnewagon). So the limit is higher while a convoy is about. The game never takes anyone away
// because the limit goes down again: it then follows the number of people. CSpawnedEntityHandler, the same places in GOG and Steam; it lives as long as the game does.
static const int PEOPLE_NOW = 0x1667, PEOPLE_LIMIT = 0x1669, PEOPLE_USUAL = 0x166B, GAMES_PEOPLE = 13, FEW_PEOPLE = 5;
// Vehicles: nine, set once when the game starts and never again. The leader, nine escorts and a tanker are eleven
static const int CARS_NOW = 0x1668, CARS_LIMIT = 0x166A, GAMES_CARS = 9, CONVOYS_CARS = 12;
static int g_most, g_given;                                                               // what the convoy that comes may have (Plan.people, more than [Convoys] People); what the game was given
static int g_people = 20; static uint8_t* volatile g_spawner; static volatile ULONGLONG g_convoyAsked; static bool g_morePeople;      // g_people: [Convoys] People
#if EA_ROADTEST
static int g_usualFirst, g_births;                                                       // [Tests] UsualPeople=n: the first n births of convoys with the game's own limit
#endif
#if EA_ROADTEST
// tests (GOG): what becomes of each vehicle of a convoy: asked for, made, its state asked by the graph, removed and by whom
namespace births {
// packages of models: at most h+15C0 (ids 0-63) and h+15C4 (64 on) loaded at a time, 10 each; a request that needs more puts out sets of a lower priority, and what wears them
static void Packages(const uint8_t* h, char* out, size_t n) {
    size_t u = 0; out[0] = 0;
    for (int c = 0; c < 2; c++) { const uint8_t* const* v = *(const uint8_t* const* const*)(h + 0x15C8 + 32 * c); const uint8_t* const* e = *(const uint8_t* const* const*)(h + 0x15D0 + 32 * c);
        u += snprintf(out + u, n - u, "%s%d of %d:", c ? "; " : "", (int)(e - v), *(const int*)(h + 0x15C0 + 4 * c));
        for (; v < e && u + 16 < n; v++) u += snprintf(out + u, n - u, " %d(%d,p%d)", (*v)[0], *(const short*)(*v + 0x22), (int8_t)(*v)[0x24]); }
}
static bool On() { return g_convoyAsked && GetTickCount64() - g_convoyAsked < 20000; }
static void Callers(char* out, size_t n) {
    void* f[14]; const USHORT k = RtlCaptureStackBackTrace(2, 14, f, nullptr); size_t u = 0; out[0] = 0;
    for (USHORT i = 0; i < k && u + 14 < n; i++) if ((uintptr_t)f[i] > 0x140000000 && (uintptr_t)f[i] < 0x142000000) u += snprintf(out + u, n - u, " %llX", (unsigned long long)f[i]);
}
static const char* File(const uint8_t* item) { const char* s = *(const uint64_t*)(item + 0x110) >= 16 ? *(const char* const*)(item + 0xF8) : (const char*)(item + 0xF8); const char* k = strrchr(s, '/'); return k ? k + 1 : s; }
typedef bool (*UpdateFn)(uint8_t*, float, const void*, const void*, void*, void*, void*); static UpdateFn Update_orig;
static bool Update_hook(uint8_t* e, float dt, const void* a, const void* b, void* c, void* d, void* f) {
    const uint8_t flags = e[0xBC], people = e[0xA0], cars = e[0xA1]; const unsigned id = *(const unsigned*)(e + 0x20); const long long objects = (*(int64_t*)(e + 0x48) - *(int64_t*)(e + 0x40)) / 16;
    const float* v = (const float*)b; const float* w = (const float*)(e + 0x24); const float x = v[0] - w[0], y = v[1] - w[1], z = v[2] - w[2], away = sqrtf(x * x + y * y + z * z), range = sqrtf(*(const float*)(e + 0x30));
    if ((flags & 1) && On()) { static unsigned told[32]; static int n; int i = 0; while (i < 32 && told[i] != id) i++; if (i == 32) { told[n++ & 31] = id; const uint8_t* h = g_spawner;
        Say("birth: %08X MARKED for removal, seen before its own update: people %d of %d, vehicles %d of %d, priority %d, distance %.0f of %.0f, Max at %.0f %.0f %.0f", id, h ? h[PEOPLE_NOW] : 0, h ? h[PEOPLE_LIMIT] : 0, h ? h[PEOPLE_NOW + 1] : 0, h ? h[PEOPLE_LIMIT + 1] : 0, (int8_t)e[0xBB], away, range, v[0], v[1], v[2]); } }
    const bool stays = Update_orig(e, dt, a, b, c, d, f);
    if (!(flags & 1) && (e[0xBC] & 1) && On()) Say("birth: %08X marks itself for removal: distance %.0f of %.0f, objects %lld", id, away, range, objects);
    if (!stays && On()) Say("birth: %08X removed: flags %02X, people %d, vehicles %d, objects %lld, distance %.0f of %.0f", id, flags, people, cars, objects, away, range);
    return stays;
}
typedef void (*EndFn)(void*, uint8_t*); static EndFn End_orig;
static void End_hook(void* h, uint8_t* item) {
    if (On()) Say("birth: %08X %s: %s, error %d", *(const unsigned*)(item + 0x88), File(item), *(void**)(item + 0x120) ? "NOT MADE" : "made or given up", item[0x155]);
    End_orig(h, item);
}
typedef void (*OneFn)(uint8_t*); static OneFn LoadError_orig, KillAll_orig;
static void LoadError_hook(uint8_t* item) { Say("birth: %08X %s: LOAD ERROR in state %d", *(const unsigned*)(item + 0x88), File(item), item[0x154]); LoadError_orig(item); }
static void KillAll_hook(uint8_t* e) { char c[200]; Callers(c, sizeof c); if (On()) Say("birth: %08X killed, from%s", *(const unsigned*)(e + 0x20), c); KillAll_orig(e); }
typedef void (*DespawnFn)(void*, const unsigned*); static DespawnFn Despawn_orig;
static void Despawn_hook(void* h, const unsigned* id) { char c[200]; Callers(c, sizeof c); if (On()) Say("birth: %08X to be despawned, from%s", *id, c); Despawn_orig(h, id); }
typedef void (*SpawnFn)(uint8_t*, uint8_t*, const float*); static SpawnFn Spawn_orig;
static void Spawn_hook(uint8_t* h, uint8_t* info, const float* m) {
    const int had = h[PEOPLE_NOW]; Spawn_orig(h, info, m);
    if (On()) { char p[600], w[100]; size_t u = 0; w[0] = 0; Packages(h, p, sizeof p); for (int i = 0; i < 20 && info[0x58 + i] != 0xFF; i++) u += snprintf(w + u, sizeof w - u, " %d", info[0x58 + i]); Say("birth: needs packages%s; loaded %s; put out so far %d", w, p, h[0x1648]); }
    if (On()) Say("birth: %08X %s asked for at %.0f %.0f %.0f: people %d, vehicles %d, priority %d, range %.0f%s", *(const unsigned*)info, File(info - 0x88), m[12], m[13], m[14], info[0x54], info[0x55], (int8_t)info[0x4C], sqrtf(*(const float*)(info + 8)), info[0x54] && h[PEOPLE_NOW] == had ? ": REFUSED" : "");
}
typedef unsigned (*StatusFn)(const unsigned*); static StatusFn Status_orig;
static unsigned Status_hook(const unsigned* id) {
    const unsigned r = Status_orig(id); static struct { unsigned id, was; } seen[64]; static int n;
    if (*id && On()) { int i = 0; while (i < 64 && seen[i].id != *id) i++; if (i == 64) { i = n++ & 63; seen[i] = { *id, 0xFFFF }; } if (seen[i].was != r) { if (r || seen[i].was != 0xFFFF) Say("birth: %08X state %02X%s", *id, r, r ? "" : " = NOT THERE"); seen[i].was = r; } }
    return r;
}
static void Init() {
    struct { uintptr_t at; void* hook; void** orig; } h[] = { { 0x1405622F0, (void*)Update_hook, (void**)&Update_orig }, { 0x1405545E0, (void*)End_hook, (void**)&End_orig }, { 0x1405087F0, (void*)LoadError_hook, (void**)&LoadError_orig },
        { 0x140562210, (void*)KillAll_hook, (void**)&KillAll_orig }, { 0x14052FF10, (void*)Despawn_hook, (void**)&Despawn_orig }, { 0x140562C10, (void*)Spawn_hook, (void**)&Spawn_orig }, { 0x140530420, (void*)Status_hook, (void**)&Status_orig } };
    for (auto& k : h) { MH_STATUS a = MH_CreateHook((LPVOID)k.at, k.hook, k.orig); if (a == MH_OK) a = MH_EnableHook((LPVOID)k.at); Say("births: %llX %s", (unsigned long long)k.at, MH_StatusToString(a)); }
}
}
#endif
static void ConvoyAsked(unsigned id) {
    const ULONGLONG now = GetTickCount64(); int most = g_people; if (g_people > GAMES_PEOPLE) for (const Plan& p : g_plans) if (p.id == id && p.people > most) most = p.people;
    g_most = most;
#if EA_ROADTEST
    if (now - g_convoyAsked > 1000) { g_births++; Say("people: birth %d of a convoy, %s limit", g_births, g_births <= g_usualFirst ? "the game's own" : "the higher"); }
#endif
    g_convoyAsked = now;
}
static void MorePeople(uint8_t* s) {                                                     // the game is about to ask for a vehicle
    g_spawner = s;
    if (!g_convoyAsked || GetTickCount64() - g_convoyAsked > 5000 || g_people <= GAMES_PEOPLE || g_people > 60) return;
#if EA_ROADTEST
    if (g_births <= g_usualFirst) return;
#endif
    if (s[PEOPLE_USUAL] == GAMES_PEOPLE || (g_morePeople && s[PEOPLE_USUAL] == g_given && g_given < g_most)) {      // anything else: another mod has raised it
        s[PEOPLE_USUAL] = (uint8_t)g_most; g_given = g_most; g_morePeople = true;
        static LONG n; if (InterlockedIncrement(&n) <= 20) Say("people: a convoy comes, up to %d at a time instead of %d (%d now)", g_most, GAMES_PEOPLE, s[PEOPLE_NOW]);
    }
    if (g_morePeople && s[PEOPLE_LIMIT] < s[PEOPLE_USUAL]) s[PEOPLE_LIMIT] = s[PEOPLE_USUAL];
    if (g_morePeople && s[CARS_LIMIT] == GAMES_CARS) s[CARS_LIMIT] = CONVOYS_CARS;
}
static void Frame() {
    uint8_t* const s = g_spawner; if (!s) return;
    static ULONGLONG crowd; const ULONGLONG now = GetTickCount64();
#if EA_ROADTEST
    { static int had = -1, lines; const int is = s[PEOPLE_NOW] << 16 | s[PEOPLE_NOW + 1] << 8 | s[PEOPLE_LIMIT]; if (is != had && now - g_convoyAsked < 30000 && lines++ < 1500) Say("people: %d of %d, vehicles %d of %d", s[PEOPLE_NOW], s[PEOPLE_LIMIT], s[PEOPLE_NOW + 1], s[PEOPLE_LIMIT + 1]); had = is; }
#endif
    if (!g_morePeople || s[PEOPLE_USUAL] != g_given) return;                             // not ours, or another mod's on top of it: it puts ours back first
    if (s[PEOPLE_NOW] > FEW_PEOPLE || s[CARS_NOW] > GAMES_CARS || now - g_convoyAsked < 60000) { crowd = now; return; }
    if (now - crowd < 10000) return;
    s[PEOPLE_USUAL] = GAMES_PEOPLE; g_morePeople = false; if (s[CARS_LIMIT] == CONVOYS_CARS) s[CARS_LIMIT] = GAMES_CARS;
    static LONG n; if (InterlockedIncrement(&n) <= 20) Say("people: no convoy about, the game's %d again", GAMES_PEOPLE);
}
// How many Thunderpoons the Land Mover takes: twice the convoys' Dune Vessel, which has the longest table the game knows (Pablo 2026-12-27: "double the landmover health"; the blast takes the
// vehicle's whole health / this number, tools/carbodies/thunder_shots.py). Its entity names a table of ours. CAIConstantsProfilesManager::ResolveLevelValuesProfileOptional
struct Level { uint64_t level; float value; uint32_t pad; }; struct Levels { uint64_t id; const Level* values; uint64_t n, rest[4]; };
static_assert(sizeof(Levels) == 0x38 && sizeof(Level) == 16, "SLevelValuesProfile");
static const unsigned LAND_MOVER_SHOTS = 0x3EB7F268;                                     // hash of worldrepop_landmover_thunder_shots
static const Level g_shotLevels[5] = { { 0, 20.f }, { 1, 16.f }, { 2, 12.f }, { 3, 10.f }, { 3, 10.f } };
static const Levels g_shots = { LAND_MOVER_SHOTS, g_shotLevels, 4 };
typedef bool (*LevelsFn)(void* manager, unsigned id, const Levels** out); static LevelsFn Levels_orig;
static bool Levels_hook(void* manager, unsigned id, const Levels** out) {
    if (id != LAND_MOVER_SHOTS || !out) return Levels_orig(manager, id, out);
    static LONG n; if (InterlockedIncrement(&n) <= 5) Say("Land Mover: hit by a Thunderpoon, takes %.0f to %.0f of them", g_shotLevels[0].value, g_shotLevels[3].value);
    *out = &g_shots; return true;
}
static void ShotsInit() {
    static const uint8_t head[] = { 0x48,0x89,0x5C,0x24,0x10, 0x48,0x89,0x74,0x24,0x18, 0x57, 0x48,0x83,0xEC,0x20, 0x48,0x8B,0x89,0xC8,0x00,0x00,0x00 }; void* const at = (void*)(A ? A->Levels : 0);
    bool there = false; __try { there = !memcmp(at, head, sizeof head); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    MH_STATUS a = MH_ERROR_NOT_EXECUTABLE; if (there) { a = MH_CreateHook(at, (LPVOID)Levels_hook, (LPVOID*)&Levels_orig); if (a == MH_OK) a = MH_EnableHook(at); }
    Say("Land Mover: its table of Thunderpoons: %s", there ? MH_StatusToString(a) : "not here, they do it no harm");
}
static bool Planned(unsigned id, const Profile** out) {
    if (g_convoyTrucks) for (Plan& p : g_plans) if (p.id == id && (id != ROUTES_4_6_11 || DryGustie() == (p.guards[7] != 0)) && (id != ROUTE_1 || DimRimDone())) {
        const Bike* const own = p.lead == WAR ? &g_warRip : p.lead == LAND_MOVER ? &g_landMover : p.lead == BIG_CHIEF ? &g_bigChief : nullptr;
        if (own && !own->installed) return false;
        EnterCriticalSection(&g_lock);
        const Bike* b = own ? own : DrawnLeader(id); const bool ok = b != nullptr;
        if (ok) {
            int n = 0; const int places = g_ninePlaces ? 9 : 7;
            p.cars[0] = { CONVOY_LEADER, b->id };
            for (; n < places && p.guards[n]; n++) p.cars[n + 1] = { PLAN_SLOTS[n], p.guards[n] != BIKE ? p.guards[n] : g_guardBike.installed ? g_guardBike.id : SPEEDSTA };
            p.profile = { id, nullptr, 0, p.cars, (uint64_t)n + 1, nullptr, 0 }; *out = &p.profile;
            if (p.said++ < 3) Say("convoy %08X, route %s: %s leads, %d armoured escorts, motorcycles %s", id, p.routes, b->name, n, g_guardBike.installed ? "2" : "not installed");
        }
        LeaveCriticalSection(&g_lock);
        return ok;
    }
    return false;
}
static bool Convoy_hook(void* manager, unsigned id, const Profile** out) {
    ConvoyAsked(id);
    if (out && Planned(id, out)) return true;
    if (out && id == (unsigned)g_heights.id) {
        static LONG n; if (InterlockedIncrement(&n) <= 3) Say("The Heights: %s follow", g_allBikes ? "seven motorcycles" : g_guardBike.installed ? "six motorcycles and a car" : "seven of the game's cars");
        EnterCriticalSection(&g_lock);
        const Bike* b = DrawnLeader(id); g_heightsCars[0].value = b ? b->id : GAME_TRUCK; *out = &g_heights;
        LeaveCriticalSection(&g_lock);
        return true;
    }
    const Convoy* own = nullptr; for (const Convoy& c : g_convoys) if (c.ours && c.id == id) own = &c;
    const bool ok = Convoy_orig(manager, own ? own->like : id, out), bikes = (own || g_convoyBikes) && g_guardBike.installed, trucks = own || id == ROUTE_13 || g_convoyTrucks;
    if (!ok || !out || !*out || !(bikes || trucks)) return ok;
    for (Convoy& c : g_convoys) if (c.id == id) {
        const Profile* p = *out; const uint64_t n = p->nHashes; if (!p->hashes || n > _countof(c.cars) || !(bikes || c.truck || c.lead)) break;
        EnterCriticalSection(&g_lock);
        memcpy(c.cars, p->hashes, (size_t)n * sizeof(Hash)); int put = 0;                 // from the game's own each time: Enhanced Convoys adds escorts to it
        if (trucks && c.truck) if (const Bike* b = DrawnLeader(id)) for (uint64_t i = 0; i < n; i++) if (c.cars[i].key == CONVOY_LEADER) { c.cars[i].value = b->id; put++; }
        if (c.lead) for (uint64_t i = 0; i < n; i++) {                                    // the game's own five of the convoys near Gastown: three Skullbutts, two Sideblenders, armoured
            if (c.cars[i].key == CONVOY_LEADER) { if (c.lead->installed) { c.cars[i].value = c.lead->id; put++; } }
            else for (int k = 0; k < 5; k++) if (c.cars[i].key == CONVOY_SLOTS[k]) c.cars[i].value = k == 2 || k == 3 ? GAME_GRINDER : GAME_GUARD;
        }
        if (bikes) for (int k = 0; k < c.bikes; k++) for (uint64_t i = 0; i < n; i++) if (c.cars[i].key == GUARD_SLOTS[k]) { c.cars[i].value = g_guardBike.id; put++; }
        c.profile = *p; c.profile.id = id; c.profile.hashes = c.cars;
        if (put || own) *out = &c.profile;
        if (c.said++ < 3) Say("convoy %08X%s%s: %d of its %d vehicles are ours", id, own ? " " : "", own ? own->ours : "", put, (int)n);
        LeaveCriticalSection(&g_lock);
        break;
    }
    return ok;
}
// as many vehicles as the game's group has: one bike, two bikes, or two bikes and the group's third car (Pablo 2026-12-27: bikes in random encounters)
static bool g_inTurn;                                                                  // test 50: the usual cars, Scrotus's bikes, the usual cars, Roadkill's ...
static bool RoadBikes(void* manager, unsigned id, const Profile** out) {
    if (g_bikeShare <= 0 || (*out)->nHashes < 1 || (*out)->nHashes > 3) return false;
    int at = 0; while (at < (int)_countof(g_encounters) && g_encounters[at].id != id) at++;
    const bool his = at < (int)_countof(g_encounters); const Bike& bike = g_roadBikes[g_bikeAs >= 0 ? g_bikeAs : his ? g_encounters[at].whose : 0];
    if (!bike.installed) return false;
    if (!his && !(g_bikeAny && OnRoad(manager, *out))) return false;
    static ULONGLONG asked; static unsigned last; static bool bikes;                     // the graph asks once per car: the answer holds while it asks
    EnterCriticalSection(&g_lock);
    const ULONGLONG now = GetTickCount64(); const int n = (int)(*out)->nHashes;
    if (now - asked > 20000 || id != last) {
        LARGE_INTEGER t; QueryPerformanceCounter(&t); last = id;
        bikes = (int)((uint64_t)(t.QuadPart * 0x9E3779B97F4A7C15ull >> 33) % 100) < g_bikeShare;
        if (g_inTurn) { static int turn; bikes = turn++ & 1; if (!bikes) g_bikeAs = (g_bikeAs + 1) % 4; }      // the next turn's
        Say("motorcycles: encounter %08X of %d, %s%s: %s", id, n, bike.name, his ? "" : " (another's: test)", !bikes ? "the usual cars" : n == 1 ? "a motorcycle" : n == 2 ? "two motorcycles" : "two motorcycles and its third car");
    }
    asked = now; const bool yes = bikes;
    if (yes) {
        Hash* c = g_bikeCars[at]; c[0] = { LEADER, bike.id }; c[1] = { SECOND, bike.id };
        for (int i = 0; i < n; i++) if ((*out)->hashes[i].key == THIRD) c[2] = (*out)->hashes[i];
        if (n == 3 && !c[2].value) c[2] = { THIRD, ESCORT_1 };
        g_bikeGroups[at] = { id, nullptr, 0, c, (uint64_t)n, nullptr, 0 }; *out = &g_bikeGroups[at];
    }
    LeaveCriticalSection(&g_lock);
    return yes;
}
static bool Composition_hook(void* manager, unsigned id, const Profile** out) {
    bool ok = Composition_orig(manager, id, out);
    if (ok && out && *out && !g_test && RoadBikes(manager, id, out)) return ok;
#if EA_ROADTEST
    if (ok && out && g_test == 3 && OnRoad(manager, *out)) { id = SCRAPULANCE; ok = Composition_orig(manager, id, out); }
#endif
#if EA_ROADTEST
    { static LONG n; static volatile unsigned was; if ((id != was || g_test == 3) && InterlockedIncrement(&n) <= 300) { was = id; Say("road: composition %08X%s", id, ok ? "" : " (unknown)"); } }
#endif
    if (!ok || !out || (id != SCRAPULANCE && !((g_test == 1 || g_test == 4) && OnRoad(manager, *out)))) return ok;
    EnterCriticalSection(&g_lock);
    const ULONGLONG now = GetTickCount64();
    if (now - g_asked > 20000 || id != g_last) { g_pick = Pick(); g_last = id; Say("road: encounter %08X: %s", id, g_pick < 0 ? "the Scrapulance" : g_trucks[g_pick].name); }
    g_asked = now;
    if (g_pick >= 0) *out = &g_trucks[g_pick].composition;
    LeaveCriticalSection(&g_lock);
    return ok;
}
static volatile LONG g_mapped;                                                          // how often our containers were asked for
static bool Mapping_hook(void* manager, unsigned id, const Profile** out) {
    if (out) for (Bike* b : { &g_warRip, &g_landMover, &g_bigChief, &g_roadBikes[0], &g_roadBikes[1], &g_roadBikes[2], &g_roadBikes[3], &g_guardBike, &g_leaders[0], &g_leaders[1] }) if (b->installed && id == (unsigned)b->id) {
        static LONG n; if (InterlockedIncrement(&n) <= 40) Say("vehicles: one of the %s asked for", b->name);
        if (RoadBike(b)) InterlockedIncrement(&g_bikeAsked);
        *out = &b->mapping; return true;
    }
    if (out) for (Truck& t : g_trucks) if (t.installed && id == (unsigned)t.id) {
        if (InterlockedIncrement(&g_mapped) <= 40) Say("road: %s asked for", t.name);
        *out = &t.mapping; return true;
    }
    return Mapping_orig(manager, id, out);
}
// Whom a vehicle brings. The game has a list of its own entities: how many people each brings and in which package their bodies are; it loads that package for as long as
// the vehicle is there, before the vehicle is made. Ours are not in the list, so their people had bodies only while a car of the game's was near (Pablo 2026-12-26: riders
// not drawn once the escort car was gone; the game does not bring a destroyed escort back). Ours get what the Dune Vessel's driver has, for as many people as they bring.
typedef void (*NeedsFn)(void* handler, unsigned entity, uint8_t* info); static NeedsFn Needs_orig;
static struct Needs { unsigned entity; uint8_t people; const char* name; unsigned as; } g_needs[16]; static int g_nNeeds; static unsigned g_needsAs;      // as: the entity of the game's with the same people, 0 = g_needsAs
static void Needs_hook(void* handler, unsigned entity, uint8_t* info) {                  // info: SSpawnInstanceInfo, +0x54 how many people, +0x55 vehicles
    MorePeople((uint8_t*)handler);
    for (int i = 0; i < g_nNeeds; i++) if (g_needs[i].entity == entity) {
        Needs_orig(handler, g_needs[i].as ? g_needs[i].as : g_needsAs, info);
        static LONG n; const bool ok = info[0x54] == 1; if (ok) info[0x54] = g_needs[i].people;
        if (InterlockedIncrement(&n) <= 30) Say("vehicles: %s brings %d of %s people%s", g_needs[i].name, g_needs[i].people, g_needs[i].as ? "its faction's" : "Scrotus's", ok ? "" : ", but the game's list lacks the vehicle it is to be like: their bodies may be missing");
        return;
    }
    Needs_orig(handler, entity, info);
}
static void Brings(uint32_t (*hash)(const char*), const char* entity, uint8_t people, const char* name, const char* as = nullptr) {
    char path[MAX_PATH]; snprintf(path, sizeof path, "%s", entity); if (char* dot = strrchr(path, '.')) *dot = 0;
    if (g_nNeeds < (int)_countof(g_needs)) g_needs[g_nNeeds++] = { hash(path), people, name, as ? hash(as) : 0u };
}
static void Init(SayFn say, uint32_t (*hash)(const char*), uintptr_t composition, uintptr_t mapping, bool on, int test, const char* game, bool (*guarded)(const char* container), uintptr_t convoy, bool convoyBikes, int roadBikes, int leaderTest, bool convoyTrucks, uintptr_t needs) {
    Say = say; if (test >= 1 && test <= TRUCKS) { g_only = test - 1; test = 1; } else if (test == 10) { g_all = true; test = 1; } else if (test == 9) test = 3; else if (test >= 40 && test < 40 + (int)_countof(g_roadBikes)) { g_bikeTest = g_bikeAny = true; g_bikeAs = test - 40; test = 0; }      // every road group is this faction's motorcycles
    else if (test == 50) { g_bikeTest = g_bikeAny = g_inTurn = true; g_bikeAs = 3; test = 0; }
    else if (test == 30 || test == 31) { g_bikeTest = true; g_bikeAny = test == 30; test = 0; }      // 30: every road group, 31: only Scrotus's, as in play, asked for again each minute
    else if (test) test -= 10;      // ini: 30 = the road motorcycles, asked for until they come ([Motorcycles] Road=100); 1, 2 = that truck, 9 = the draw, 10 = both in turn, 14..18 = the motorcycle's tests (4..8 below)
    g_test = test >= 5 ? 4 : test; g_seated = test >= 6; g_buggy = test == 7;
    if (!composition || !mapping) { Say("road trucks: off (the game's tables were not found)"); return; }
    InitializeCriticalSection(&g_lock);
    const auto there = [&](const char* container, const char* entity) {                  // the container lies beside its entity
        char path[MAX_PATH]; snprintf(path, sizeof path, "%sdropzone\\%s", game, entity); for (char* c = path; *c; c++) if (*c == '/') *c = '\\';
        strcpy_s(strrchr(path, '\\') + 1, 64, container); return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
    };
    int n = 0;
    for (Truck& t : g_trucks) {
        t.installed = on && there(t.container, t.entity);
        if (t.installed && !guarded(t.container)) { t.installed = false; Say("road trucks: %s is not in g_cars, not used", t.name); }    // unguarded, its loading replaces animations in use: enemybike1 and 2, 2026-12-26, three crashes
#if EA_ROADTEST
        if (g_buggy && &t == &g_trucks[TRUCKS]) { t.installed = true; t.name = "the game's car with a boarder"; t.entity = ROAD_DIR "a00_en_road_scrotus_stinkwheel_1boarder.expentity"; }
#endif
        n += t.installed;
        char stem[64]; snprintf(stem, sizeof stem, "%s", t.container); *strrchr(stem, '.') = 0;
        t.id = hash(stem); t.text = { FILE_KEY, t.entity };
        t.cars[0] = { LEADER, t.id }; t.cars[1] = { SECOND, ESCORT_1 }; t.cars[2] = { THIRD, ESCORT_2 };
        if (test == 8) { t.cars[1] = { SECOND, t.id }; t.cars[2] = { THIRD, ESCORT_1 }; }
        t.mapping = { t.id, nullptr, 0, nullptr, 0, &t.text, 1 };
        t.composition = { SCRAPULANCE, nullptr, 0, t.cars, test == 5 ? 2u : test == 7 ? 1u : 3u, nullptr, 0 };
    }
    g_convoyBikes = convoyBikes; g_convoyTrucks = convoyTrucks; g_leaderTest = leaderTest;
    {
        char path[MAX_PATH]; snprintf(path, sizeof path, "%sdropzone\\global\\car_combat.blo", game); static uint8_t d[65536]; FILE* f = nullptr; size_t size = 0;
        if (!fopen_s(&f, path, "rb") && f) { size = fread(d, 1, sizeof d, f); fclose(f); }
        const uint32_t last[2] = { (uint32_t)PLAN_SLOTS[7], (uint32_t)PLAN_SLOTS[8] }; bool has[2] = {};
        for (size_t i = 0; i + 4 <= size; i++) for (int k = 0; k < 2; k++) if (!memcmp(d + i, &last[k], 4)) has[k] = true;
        g_ninePlaces = has[0] && has[1]; Say("convoys: places for %d escorts", g_ninePlaces ? 9 : 7);
    }
    for (Bike* b : { &g_warRip, &g_landMover, &g_bigChief, &g_roadBikes[0], &g_roadBikes[1], &g_roadBikes[2], &g_roadBikes[3], &g_guardBike, &g_leaders[0], &g_leaders[1] }) {
        char stem[64]; snprintf(stem, sizeof stem, "%s", b->container); *strrchr(stem, '.') = 0;
        b->id = hash(stem); b->text = { FILE_KEY, b->entity }; b->mapping = { b->id, nullptr, 0, nullptr, 0, &b->text, 1 };
        b->installed = convoy && there(b->container, b->entity) && guarded(b->container) && (!RoadBike(b) || roadBikes > 0);
    }
    g_heightsCars[0] = { CONVOY_LEADER, GAME_TRUCK };                                   // Convoy_hook puts the drawn one there
    for (int i = 0; i < 7; i++) g_heightsCars[i + 1] = { PLAN_SLOTS[i], g_guardBike.installed && i ? g_guardBike.id : GAME_GUARD };      // motorcycles only (Pablo); the first one below, once the riders bring their own bodies
    g_heights.hashes = g_heightsCars; g_heights.nHashes = 8;
    g_bikeShare = roadBikes;
    for (const Truck& t : g_trucks) if (t.installed && strstr(t.entity, "stinkwheel") == nullptr) Brings(hash, t.entity, strstr(t.entity, "moto") ? 2 : 1, t.name);
    if (g_guardBike.installed) Brings(hash, g_guardBike.entity, 2, "a convoy's motorcycle");
    static const char* const bikers[] = { nullptr, ROAD_DIR "a00_en_road_roadkill_stinkwheel_level0", ROAD_DIR "a00_en_road_buzzards_stinkwheel_level1", ROAD_DIR "a00_en_road_gastown_light_02_driver" };
    for (int i = 0; i < (int)_countof(g_roadBikes); i++) if (g_roadBikes[i].installed) Brings(hash, g_roadBikes[i].entity, 2, i == 0 ? "a motorcycle on the road" : i == 1 ? "Roadkill's motorcycle" : i == 2 ? "the Buzzards' motorcycle" : "Stank Gum's motorcycle", bikers[i]);
    for (const Bike& b : g_leaders) if (b.installed) Brings(hash, b.entity, 1, b.name);
    for (const Bike* b : { &g_warRip, &g_landMover, &g_bigChief }) if (b->installed) Brings(hash, b->entity, 1, b->name);
    if (needs && g_nNeeds) {
        g_needsAs = hash(LEADER_DIR "a00_ac_convoy_leader_convoytruck");
        MH_STATUS d = MH_CreateHook((LPVOID)needs, (LPVOID)Needs_hook, (LPVOID*)&Needs_orig); if (d == MH_OK) d = MH_EnableHook((LPVOID)needs);
        Say("vehicles: the people of %d of ours: %s", g_nNeeds, MH_StatusToString(d));
        if (d == MH_OK && g_guardBike.installed) { g_heightsCars[1].value = g_guardBike.id; g_allBikes = true; }
    } else if (g_nNeeds) Say("vehicles: the game's list of who comes with what was not found: people of ours may lack a body");
    if (!n && !AnyRoadBike() && !convoy) { Say("road trucks, enemy motorcycles: not installed or off"); return; }
    MH_STATUS b = MH_CreateHook((LPVOID)mapping, (LPVOID)Mapping_hook, (LPVOID*)&Mapping_orig);
    if (b == MH_OK) b = MH_EnableHook((LPVOID)mapping);
    MH_STATUS a = b;                                                                     // without the mapping our ids mean nothing to the game
    if (b == MH_OK) { a = MH_CreateHook((LPVOID)composition, (LPVOID)Composition_hook, (LPVOID*)&Composition_orig); if (a == MH_OK) a = MH_EnableHook((LPVOID)composition); }
#if EA_ROADTEST
    if (test == 3) { int c[TRUCKS + 1] = {}; for (int i = 0; i < 3000; i++) { c[Pick() + 1]++; for (volatile int k = i % 97 * 50; k > 0; k--) {} } Say("road test: 3000 draws: Scrapulance %d, Rustlung %d, Skullbox %d", c[0], c[1], c[2]); }
    if (mapping == 0x1400512F0) births::Init();
    if (mapping == 0x1400512F0 && MH_CreateHook((LPVOID)0x1402E9650, (LPVOID)Setup_hook, (LPVOID*)&Setup_orig) == MH_OK) MH_EnableHook((LPVOID)0x1402E9650);
#endif
    MH_STATUS c = b;
    if (b == MH_OK && convoy) { c = MH_CreateHook((LPVOID)convoy, (LPVOID)Convoy_hook, (LPVOID*)&Convoy_orig); if (c == MH_OK) c = MH_EnableHook((LPVOID)convoy); }
    if (convoy && g_landMover.installed) ShotsInit();
    Say("enemy motorcycles: in convoys %s, on the road %s (%d%%; Scrotus %d, Roadkill %d, Buzzards %d, Stank Gum %d)", !convoy ? "off" : !g_guardBike.installed ? "not installed" : g_convoyBikes ? MH_StatusToString(c) : "only our own", AnyRoadBike() ? MH_StatusToString(a) : "off", roadBikes, g_roadBikes[0].installed, g_roadBikes[1].installed, g_roadBikes[2].installed, g_roadBikes[3].installed);
    { int k = 0; for (const Bike& b : g_leaders) k += b.installed; Say("convoy leaders: %d of %d installed%s", k, (int)_countof(g_leaders), leaderTest ? ", TEST: not drawn" : convoyTrucks ? ", also on the game's own routes" : ""); }
    Say("road trucks: %s, %s (%d of %d installed%s)", MH_StatusToString(a), MH_StatusToString(b), n, (int)_countof(g_trucks), test ? ", TEST: every road encounter" : "");
}
#if EA_ROADTEST
// tests: the encounter graph's own debug entry for road_scrotus_2 (Start node 314), every 12 s from 70 s after the game's start until our truck is asked for (GOG)
static void TestFrame() {
    static int asked; static ULONGLONG next; const ULONGLONG now = GetTickCount64();
    if ((!g_test && !g_bikeTest) || !Setup_orig || (g_bikeTest ? (g_inTurn ? asked >= 30 : g_bikeAny ? g_bikeAsked > 0 : asked >= 5) : g_buggy ? asked >= 3 : g_seated ? g_there && g_there() : g_all ? g_mapped >= TRUCKS : g_mapped && g_test != 3)) return;       // asked for is not made: with other enemies about the game may drop it
    if (g_seated && !(g_playersCar && g_playersCar())) return;
    if (!next) next = now + (g_seated ? 3000 : g_bikeTest && !g_bikeAny ? 160000 : 70000);
    if (now < next) return;
    static LONG seen; if (g_all && g_mapped != seen) { seen = g_mapped; next = now + 58000; return; }                              // both in turn: this one is filmed first
    if (g_all) g_only = (int)g_mapped;
    next = now + (g_test == 3 ? 5000 : g_buggy ? 40000 : g_bikeTest && !g_bikeAny ? 60000 : g_inTurn ? 25000 : 12000); asked++;
    __try {
        void* sp[2] = {};
        if (!((bool (*)(uint64_t, void*))0x1406B8900)(4252045013ull, sp)) { Say("road test: no encounter system"); return; }      // CGameObject::FindOptional, gsr.encounter_system
        if (sp[1]) InterlockedDecrement((volatile long*)((uint8_t*)sp[1] + 8));
        void* processor = *(void**)((uint8_t*)sp[0] + 0xF0);
        const bool ok = processor && ((bool (*)(void*, unsigned))0x140F76FB0)(processor, (unsigned)-100850014);
        Say("road test: a Scrotus road encounter asked for: %s", !processor ? "the graph does not run" : ok ? "started" : "no such entry");
    } __except (EXCEPTION_EXECUTE_HANDLER) { Say("road test: fault"); g_test = 0; }
}
#endif
}
