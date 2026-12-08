# FIRERED Survivors v0.2
Experimental standalone real-time mode appended to the uploaded FireRed USA Rev 0 ROM. Apply the BPS to the original 16 MiB ROM, not to v0.1. No ROM assets or original saves included. No save writes. Back up saves and use a separate filename.

## Build and apply
Requires clang (ARM target), ld.lld, llvm-objcopy and Python 3.
```
./build.sh '/path/to/Pokemon - Fire Red Version (USA).gba' survivors.bps
python3 patch.py apply '/path/to/Pokemon - Fire Red Version (USA).gba' survivors.bps survivors.gba
clang -O1 -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -fsanitize=address,undefined test.c -o test_native && ./test_native
```
Source SHA-1: d3b806453369b4b086c792eb3c05a02f00057f50. Target SHA-1: 3638fa4b90ce430ce160b94f30e42a70d112086a. Source 16 MiB; target 32 MiB; patch 7290 bytes. Entry branches to 0x09000000; L+R at cold boot selects original ARM startup at 0x08000204 (not emulator verified).

## v0.2 changes
Six active types, six passive types, independent cooldowns, projectile damage snapshots, six combination evolutions. Active ranks 1–5, passive ranks 1–3. A maxed active with its matching passive (rank 1+) unlocks its evolution as a level-up option; ready evolutions take priority. Up to three distinct eligible choices, with healing fallback. When every slot is maxed and evolved, only healing remains. START shows both loadout columns and pauses. Names/recipes and balance are experimental design choices, not canonical Pokemon mechanics.

| Active | Passive | Evolution | Effect |
|---|---|---|---|
| Seed Shot / Ember / Water Gun | Power Band | Element Burst | Extra projectiles and piercing |
| Swift | Quick Claw | Star Storm | Eight-direction projectile volley |
| Thunderbolt | Swift Boots | Thunder Chain | Up to six distinct targets |
| Razor Leaf | Focus Band | Leaf Cyclone | Larger player-centered area damage |
| Rock Slide | Magnet | Rock Avalanche | Larger enemy-centered area damage |
| Shadow Ball | Wide Lens | Shadow Nova | Four directional piercing projectiles |

Power Band adds damage, Quick Claw reduces cooldown, Swift Boots increases speed, Focus Band increases HP, Magnet increases XP pickup range, Wide Lens increases area radius. All evolutions increase damage and reduce cooldown. Effects are simple colored markers, not original move animations. One starter weapon (depending on character), five other active types; each is fixed to its indexed slot. No alternate weapon swapping.

D-pad moves; attacks automatic; A/Start begins; Start pauses; up/down/A select upgrade; A retries or B returns to menu. Three starter characters, sprite evolution at levels 5/10, four regular enemy types, Gengar boss at nominal 150 seconds and survival goal at nominal 180 seconds. 35 regular enemies + reserved boss, 32 projectiles, 36 XP gems, eight effect slots (two OAM sprites each). Maximum configured OAM usage 121/128. Fixed screen, no audio, no type chart, no permanent progression or save integration.

## Validation
ARM7TDMI ELF successfully linked. BPS target CRC and SHA-1, ROM preservation (except first four bytes), GBA header checksum, expansion and boot branch checked. ASan/UBSan host tests passed: all six skills/passives/recipes, cooldowns, level choices and caps, exhausted choice pool, sprite evolutions, boss and win/loss, 60 seeded simulations and full-build stress. Host tests are not an emulator or frame-rate benchmark. No mGBA executable available; boot, rendering, input, timing, original-mode branch and hardware performance remain unverified. In ordinary play, XP availability and 180-second pacing may limit how many evolutions can be obtained; balance not yet playtested.
