# Mad Max – Enhanced Garage: Rideable MOTORCYCLE and WAR RIG (v0.9.4-beta4)

*Enhanced Garage was called Enhanced Archangels until 0.9.2. Only the name changed: its files keep the old one
(`scripts\EnhancedArchangels.asi`, `EnhancedArchangels.log`), so installing over the previous version still works.*

Four new Archangels, a bonus for every Archangel, fixes for the screens
that never expected more than sixteen, a motorcycle, twelve more
cars for your vehicle collection, and the War Rig with its tanker.

**This is a beta.** Back up your saves before trying it.

**Plugin 0.9.6-beta1** (2026-12-28) comes with [Enhanced Convoys + World Repop v0.9.7-beta1](https://github.com/PabloCGSilva/MadMax-ConvoyRespawn/releases/tag/v0.9.7-beta1):
motorcycles in random road encounters, and Max can take a motorcycle from its rider.

**Plugin 0.9.5-beta1** (2026-12-27) comes with [Enhanced Convoys + World Repop v0.9.6-beta1](https://github.com/PabloCGSilva/MadMax-ConvoyRespawn/releases):
it leads convoys with the garage's trucks and puts enemies on motorcycles. The garage itself is the same as in 0.9.4-beta4.

## What's new in 0.9.4-beta4

**Two packages again: GOG and Steam.** Download the one for your version of the game; they don't mix.

### A motorcycle

**Vicious Cycle** comes **already unlocked** in the vehicle collection.

* **Its own handling.** It leans into the turns, slides its tail on the
  handbrake and lifts a wheel over a crest. In the air you balance it.
* **Max rides it.** He swings a leg over the saddle, puts a foot down when it
  stops and pushes it back with his feet. He draws the shotgun from the bag and
  fires from the saddle.
* **It throws you off.** Hit something hard or land badly and Max flies. The
  bike stays down where it fell, on either side: walk up to it, hold the *enter
  vehicle* key and he heaves it up.
* First person view, headlight, refuelling and repairs work as in any other car.

### The War Rig's tanker

The War R.I.P. gets its trailer back. In the cab, standing still, press **T**:
the tanker comes up behind the truck and drops onto the hitch. Press T again to
let it go where you are. Drive away, reverse up to it and T hitches it again;
from farther off, T brings it to you. It needs about 14 m of free ground behind
the truck. If the tanker blows up, T drops the wreck and T again brings a new one.

You can also choose **War R.I.P. - With Tanker** right on the *Choose Vehicle*
screen (key **P**): the truck then leaves the stronghold with the tanker hitched.
The tanker has **blades** on its wheels and a flamethrower on each side.

### Skullbox

A third six-wheel truck, **already unlocked**: a flat-faced cab on a bare frame, a
V8 forced through her grille and a slot cut in the back wall to look (and shoot)
behind you.

### Choose the paint

On a stronghold's *Choose Vehicle* screen, press **P** to change the paint of the
selected vehicle. The name and the pictures follow your choice, and it is remembered.

* **Rustlung and Skullbox:** Black Tar, Racing Paint, Raw Steel.
* **Vicious Cycle:** Base Rust, Black Tar, War Boy.
* **Captured cars** of Scrotus and Roadkill, and Stank Gum's Hardbody, Killcart,
  Intruder and Processor: the second paint the game made for them.

### A horn

Press **H** in anything you drive: one horn for the cars, one for the
motorcycle and an air horn for the trucks.

Both keys can be changed, or switched off, in `scripts\EnhancedArchangels.ini`.

### Also new

* **Grime Reaper.** New paint, with the rust, dust and grime of the game's own
  cars, and a rear bumper of welded steel.
* **War R.I.P.** Its description now speaks of the flamethrowers.

## What was new in 0.9.3-beta1

**Two packages again: GOG and Steam.** Download the one for your version of the game; they don't mix.

### Two six-wheel trucks

Both come **already unlocked** in the vehicle collection.

* **Rustlung.** The dead truck half buried in the sand, dug out and running: six
  wheels and a V8 through the hood.
* **War R.I.P.** Here lies the War Rig. Rest In Guzzoline. Three V8s, a plough
  for a jaw and blades on all six wheels, which grind the cars you drive
  alongside, and a **flamethrower** on each side behind the cab: select it and
  fire as with the Magnum Opus's side burners. The most powerful engine of the mod's cars.

### Fixes

* **Stank Gum's six cars** showed an empty hint box in the vehicle collection
  while not collected yet. It now tells you to take them to a stronghold.
* New collection picture for the Grime Reaper.
* The **+** marks are counted again correctly after loading a save in the
  middle of a session.

## What was new in 0.9.2-beta1

**Two packages: GOG and Steam.** Download the one for your version of the
game: their `dropzone` files are built from each version's own game data, and
they don't mix (see *Requirements*).

### Three new cars to drive

They come **already unlocked** in the vehicle collection, so you can pick them
right away in a stronghold's *Choose Vehicle* screen.

* **Grime Reaper.** A bone-white 1951 coupe dug out of the sand, with twin
  burners in its nose.
* **Big Chief Chariot.** Stank Gum's racing chariot, whole again and painted for
  war. It has side burners, and it drops **mines** from its tail. Select the
  mines in the weapon selector (they have their own icon) and use the fire
  button.
* **Land Mover.** Scrotus's sixty-ton rolling fortress, from the game's own
  unused drivable version. Its cab doors open and close when Max gets in and
  out, and he can get out with the truck standing still.

### Stank Gum's war party in the collection

The six Gastown cars can be captured and delivered to a stronghold like any
other collection car: **Tweak Rod, Scutterbug, Hardbody, Killcart, Intruder and
Processor**, each with its own name, description and icon. The game builds two
models of each class on the same spawn; the mod tells them apart, so each one
counts as its own car.

### Fixes

* **Dune Vessel Carrier.** Getting into it cut to a black screen and put Max
  straight in the seat. Now he climbs in with the full animation, as in any
  other car.
* The Death Run *Choose Vehicle* screen and the "Built!" pop-up show the
  pictures of the four new Archangels correctly.

### Steam, for real this time

Version 0.9.1-beta2 said Steam "should work". **It never did:** the Steam
executable has no `.text` section, and the mod switched itself off on Steam
right at the start. 0.9.2 finds the game functions in the Steam executable and
comes with its own Steam package, tested on the Steam version.

## The new Archangels

| Archangel | Body | Paint | Build | Bonus |
|---|---|---|---|---|
| **Crusader of Torments** | Ripper | Black Tar | max ramming and armor, spikes, grinders | Ramming |
| **Skull Collector** | Ripper | Primer (red) | Ultimate Big Chief V8, President exhaust, spikes | Engine |
| **Noble Vagrant** | Ripper | Gold Tar | Slick Rubs, Big Whammy lift, small engine | Traction |
| **Penitent Stalker** | Wild Hunt | Camouflage | Big Chief V8, Big Mama lift, the least used parts in the game | Traction |

They sit at the end of the Archangels list, with their own names,
descriptions and pictures, in the garage, in Collectibles and in the
stronghold's *Choose Vehicle* screen. Like the originals, each one is linked
to a Death Run (Tricky Pass, Mortal Bite, Heat Haze and Even Rip) and is
built from parts you own.

The Ripper body comes from the game's *The Ripper* content; Crusader of
Torments, Skull Collector and Noble Vagrant need it.

## A bonus for every Archangel

Each of the 20 Archangels gives the bonus of **one hood ornament**, picked
automatically from its build:

| Group | Effect | Archangels |
|---|---|---|
| **Engine** | +2.5% top speed, +1% acceleration | Speed Demon, Sanguine Guardian, Argent Cavalier, Cardinal Grinder, Speed Freak, Skull Collector |
| **Traction** | more tire grip | Aurelian the Ready, Rule of War, Lord Gravel, Noble Vagrant, Penitent Stalker |
| **Ramming** | harder hits when ramming | Kill Box, Radiant Shadow, Jugger of Virtue, Crusader of Torments |
| **Armor** | +20% fire resistance, boarders shaken off more easily | Soul Sweeper, Righteous Spike |
| **Weapons** | harpoon reloads 10% faster, side burners use 20% less fuel | The Jack, Pinky Finger, Celestial Bones |

* It is the game's own ornament effect, so it shows as a **+** on the stat.
* It only counts while the Archangel is installed as it is. Change a part and
  it stops being that Archangel, so the bonus goes away.
* Both ornament slots stay free. A real ornament of the same group stacks on
  top: **++**, and a third one shows as a single **red +**.
* While you browse the Archangels screen, the **+** moves to the stat of the
  Archangel you are looking at.

## Fixes

* **More than 16 Archangels.** The garage screen had room for exactly sixteen
  and crashed with more; Collectibles and *Choose Vehicle* only showed sixteen,
  and picking a 17th in *Choose Vehicle* left the screen black. All fixed (the
  garage now takes up to 64).
* **Handling bar running past its frame.** A bug of the original game: when
  your car's Handling is below zero and the Archangel you preview has it above
  zero, the green part of the bar was drawn too long.

## Installation

1. Copy everything in this package into your Mad Max folder (the one with
   `AVAMain.exe` on GOG, `MadMax.exe` on Steam), merging the `scripts` and
   `dropzone` folders. Coming from an older version, let it replace the files.
2. `dinput8.dll` is the Ultimate ASI Loader. If you already have it from
   another mod, keep yours.
3. Start the game. `scripts\EnhancedArchangels.log` shows what the mod found.

To uninstall, delete `scripts\EnhancedArchangels.asi` and the files this
package added under `dropzone`. A car built from one of the new Archangels
keeps its parts.

## Requirements and compatibility

* Made on the **GOG** version and tested on both **GOG** and **Steam**. Use
  the package for your version: the Steam package has a marker file,
  `scripts\EnhancedArchangels_steam.txt`, and on Steam the mod stays off
  without it (its log says so). The Steam package also carries the entity
  files of the Grime Reaper and the Chariot loose in the dropzone, because the
  Steam version's own patch files would take their place.
* *The Ripper* content, for three of the new Archangels.
* It replaces, through the dropzone, the Archangel table
  (`vehicles/archetypes.xlsc`), the garage and Collectibles screens
  (`gui/npc_menu_upgrades2.guixc`, `gui/ingame_collectibles2.guixc`) and the
  interface image list (`gui/texturelist.guistreamertexturelistc`). Since
  0.9.2 also the vehicle collection (`vehicles/race_trophies.xlsc`, its icons
  and big pictures), the stronghold's vehicle delivery graph
  (`graphs/open_world/stronghold_vehicle_analyzer.gsrc`), the Death Run screen
  (`gui/npc_menu_death_run_2.guixc`), the vehicle HUD (`gui/hud_base.guixc`),
  the player's weapon selector script
  (`scripts/gameobjects/player_weapon_handling.xvmc`), and three whole vehicle
  containers under `editor/entities/a00/exported/` (the Grime Reaper in
  `a00_vehicle_empty_highvalue_mm3020.ee` and the Chariot in
  `a00_vehicle_empty_scrotus_fueler.ee`, two containers no game file spawns,
  and the Land Mover in a new `a00_vehicle_empty_landmover.ee`). Since 0.9.3
  also two new containers, `a00_vehicle_empty_wrecktruck.ee` (Rustlung) and
  `a00_vehicle_empty_warrig.ee` (War R.I.P.), and since 0.9.4
  `a00_vehicle_empty_moto.ee` (Vicious Cycle),
  `a00_vehicle_empty_canaltruck.ee` (Skullbox) and
  `a00_vehicle_empty_wartanker.ee` (the tanker). Another mod that changes the same
  files won't work together with this one.
* Works alongside Enhanced Convoys and Wasteland Storms.

## Known limitations

* On hard bumps the War R.I.P.'s rear axle can touch the frame rails.
* In the collection grid the pictures of the four new Archangels sit a little
  lower than the others.
* The new cars' paint does not get dirty or dented.
* Some of the tanker's parts (axles, flamethrowers, front support) are not joined to the tank yet and seem to float.
* The tanker stays behind when the game moves you (fast travel, a loaded
  save): call it again with T.
* In the Land Mover's collection picture its rear wheels look smaller than
  they are (only the picture: the truck in the game is right).

## Shout outs

* **Rick Gibbed** for the Gibbed Mad Max tools, and **gigaHours** for the
  fork with the XVM script assembler and disassembler this mod was built with.
* **Tsuda Kageyu** for MinHook, **ThirteenAG** for the Ultimate ASI Loader.
* **Libau Media** for the 1951 coupe the Grime Reaper is built from (CC BY
  4.0, see `THIRD-PARTY-NOTICES.md`).
* **Wafflz** for the truck Skullbox's cab is built from (CC BY 4.0, see
  `THIRD-PARTY-NOTICES.md`).
* **Avalanche Studios** for Mad Max.
