# Zombie Cubes — PS2

A native PlayStation 2 port of **Zombie Cubes** (based on version 3.0.4) built with **AthenaENV**. This repository contains the playable release and native C source code.

## How to play

- **PS2 with OPL.** Copy the ISO to the `DVD/` folder on the drive used by OPL and select **Zombie Cubes** from the game list: [ISO file](dist/BREW_000.05.Zombie%20Cubes.iso)
- **PS2 with wLaunchELF / OPL Apps.** Copy `zombie-cubes.elf`, `athena.ini`, and the `assets/` folder to the same directory on your storage device (e.g. `mass:/APPS/ZOMBIECUBES/`). Launch `zombie-cubes.elf`.
- **PCSX2.** Open the ISO or `zombie-cubes.elf` directly in the emulator.

### Controls (DualShock 2)

| Input | Action |
| --- | --- |
| **Left Stick / D-Pad** | Move & face direction (menus: navigate) |
| **Right Stick** | 360° aim & automatic twin-stick fire |
| **R1** | Fire in current aim direction |
| **Square** | Reload |
| **L1 / Triangle** | Switch active weapon (2-weapon inventory) |
| **Cross (`X`)** | Interact / Buy / Open / Revive downed partner |
| **Circle (`O`)** | Back / Cancel / Skip cutscene |
| **SELECT** | Open Crafting & Trap Placement menu |
| **START** | Pause / Save & Load checkpoint / Skip cutscene |
| **L2** | Toggle real-time FPS & entity counter overlay |

In the **Key Minigame** (locked doors), hold **`X`** to grab the key and push the **Left Stick / D-Pad up** to insert it into the keyhole.

### Co-op validation on PCSX2 (two simulated pads)

`tools/validate_coop_pcsx2.py` plays six scripted 2P scenarios with real key presses in the private PCSX2 profile (Pad 1 = keyboard, Pad 2 = numpad via `xdotool`) and asserts on `ZC_COOP` markers: P2 shooting a barrel, mutual revive, a shared weapon crate, the time bonus held by P1 or by P2, and individual power-ups. Build the fixture ELFs with `ATHENA_CHECKOUT=<checkout> tools/build.sh --coop-test 22..27`, then run `tools/validate_coop_pcsx2.py [barrel|revive|crate|time-p1|time-p2|powers]`.

### Local multiplayer (1P–4P Split-Screen)

Supports **1 to 4 local players** in offline co-op split-screen via PS2 controller ports, **PS2 Multitap** (native `mtapman`), or USB/Bluetooth controllers supported by AthenaENV:

- On the **Select Players** screen (after choosing a map), connected controllers can press **`X`** to join/leave and **`Left / Right`** to pick their own unlocked skin.
- **1P** runs in `640×448` fullscreen; **2P** splits vertically (`320×448` each); **3P–4P** splits in a `2×2` grid (`320×224` per player, with a squad scoreboard in the 4th quadrant for 3P).
- Wave counts (`+50%` per extra player) and boss HP (`+40%` per extra player) scale automatically in co-op. Downed players can be revived by a teammate pressing **`X`** nearby or respawn automatically at the start of the next wave.

## Features

- **All 4 campaign maps**: `House`, `Laboratory`, `Plane`, and `Casino`, including map-specific objectives, bosses (`BigZombieCube` and `ZombieAssKicker3000`), minigames (Key, Padlock, Blue Book, Flappy Circle), teleporters, elevator, and original cutscenes/dialogues.
- **All 13 weapons** (normal & Up-A-Grade versions), weapon crates, random box, crafting & 4 upgradable traps, SuitUpMachine, and 3 Boosters.
- **Progression & customization**: persistent Memory Card profile (`mc0:/ZOMBIECUBES/profile.bin` with 3D PS2 save icons) & atomic session checkpoint, **47 achievements** with in-game unlock toasts, **28 unlockable skins**, Rank/XP **Skill Points** (`Damage`, `Point Gain`, `Speed`, `Luck`), and permanent menu upgrades (`Weapon Upgrade`, `Luck Upgrade`, `Health Kit`).
- **Original UI, 2D lighting & audio**: 9-patch menus rendered via `athena_image_draw_nine_patch`, batched tile/text rendering via `athena_image_draw_list`, dynamic 2D lightmap lighting (`AthenaRenderTarget` + `ATHENA_BLEND_MULTIPLY` + `ATHENA_BLEND_ADDITIVE` halos for players, gunfire, explosions, machines, random box and bosses), 27 SPU2 ADPCM SFX with float-precision attenuation (`athena_sfx_play_ex`), and 6 Ogg Vorbis music tracks.

## Source code & building

- [`native/`](native/) contains the native C game runtime, simulation, map loader, cutscenes, profile/save system, and AthenaENV rendering/audio integration.
- [`assets/`](assets/) contains the PS2-ready textures, `.zcm` maps, ADPCM SFX, Ogg music, and 3D Memory Card icons.

To build `zombie-cubes.elf`, set `ATHENA_CHECKOUT` to a configured AthenaENV checkout with the PS2SDK toolchain installed, then compile with the required AthenaENV modules:

```sh
mkdir -p "$ATHENA_CHECKOUT/zcapp"
cp native/*.c native/*.h "$ATHENA_CHECKOUT/zcapp/"
cd "$ATHENA_CHECKOUT"
node tools/modules.js configure --modules=cdrom,graphics,color,draw,gamepad,mutex,thread,archive,image,iop,loop,memcard,screen,sound,system,usbmass
app_sources=$(echo zcapp/*.c)
make RUNTIME=native EE_BIN_PREF=zombie-cubes "APP_SRCS=$app_sources"
```

The build produces `bin/zombie-cubes.elf`.

## Credits

Original game by **Mayo Games**. **AthenaENV** runtime by Daniel Santos and contributors. [Notices](NOTICE) · [AthenaENV license](LICENSE.Athena.txt)
