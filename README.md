# Iron Man Game — Unreal Trailer Mode v0.1.0

A **brand-new, separate Unreal project** — not part of the Unity game, and not
an update to the older Unreal cave experiment. Both of those are untouched.

Inspired by the EA Motive *Marvel's Iron Man* reveal trailer (third-person,
city flight, air/ground combat, repulsors, shoulder missiles, unibeam, armor
loadouts), rebuilt as an original homage: no Marvel assets, logos, dialogue,
or city replica. Everything is generated in C++ from engine basic shapes —
no binary assets, no .umap. It opens on Unreal's empty Entry map and builds
the city arena in code when Play starts.

**GitHub:** Darkskull2071/iron-man-unreal (its own repo, separate from Unity)
**Notion:** its own tracklist page, separate from the Iron Man Game tracklist.

## What's in v0.1.0

- **Title / loadout screen** over a slow orbit of the city: pick
  **1 Balanced**, **2 Missile** (8 lock-on missiles, cheaper, faster reload),
  or **3 Beam** (stronger, cheaper unibeam). Gamepad X / Y / B works too.
- **Third-person original red/gold-style suit** built from primitives:
  glowing reactor and eyes, shoulder missile pods, palm/foot thruster glow,
  arms that aim when firing, trail when boosting, and punch on melee.
- **Small city arena** (~190 m): low-poly towers with window bands and
  rooftop props, avenues with parked cars, central plaza landing pad, an
  elevated train line with a moving train, daylight sun, light haze,
  glowing arena boundary posts.
- **Flight:** hover with damping (no input = settle into hover), boost with
  FOV kick, brake, dodge burst, fly/land toggle with launch and superhero
  landing, rooftop landing, arena bounds.
- **Combat (four-quadrant style):** hold-fire repulsors, lock-on shoulder
  missiles that arc up and home in, hold-and-release charged unibeam,
  lunging melee strike. Lock-on bracket + target health in the HUD.
- **Enemies:** drone waves that orbit, strafe and shoot; wave 3 adds a bulky
  ground mech with burst fire and a close-range slam. Clear wave 3 for
  victory, then Enter for endless waves. Hull/energy HUD, no timer.
- **Ally settings:** Lumen GI/reflections OFF, virtual shadow maps OFF,
  F2 cycles Low/Medium/High scalability + volumetric fog resolution.
  Procedural sound effects (repulsor, missiles, beam, explosions), M mute.

## How to open it (ROG Ally)

1. **Windows SDK first:** this is a C++ project. In Visual Studio Installer,
   make sure **Game development with C++** is installed including the
   **Windows 11 SDK (10.0.26100.0)**. Without the SDK the module rebuild
   fails before compiling any game code (that's what blocked the old cave
   experiment). If the SDK install is still running, let it finish.
2. Unzip somewhere short, e.g. `C:\Games\IronManTrailer\`
   (avoid deep paths and OneDrive folders).
3. Double-click `IronManTrailer.uproject` (Unreal Engine **5.9**).
   If it asks to rebuild the IronManTrailer module, say **Yes** — first
   build takes a few minutes. If old Binaries/Intermediate/Saved folders
   exist from a failed attempt, delete them first, then reopen.
4. The editor opens on an empty map — that's correct. Press **Play**.
5. Click into the game viewport once so mouse look captures, then press
   **1**, **2** or **3** to pick a loadout and start wave 1.

## Controls

- **WASD / arrows / left stick** — move (flight direction follows view when boosting)
- **Mouse / right stick** — look / aim
- **Space / A** — rise (jump on ground) · **Ctrl or C / B** — descend
- **Shift / LT** — boost · **X / left-stick click** — brake
- **Alt / right-stick click** — dodge burst
- **F / Y** — toggle fly / land
- **Left mouse / RT** — repulsors (hold)
- **Q / RB** — lock-on shoulder missiles
- **Hold right mouse / LB, release** — charged unibeam
- **V / X button** — melee strike
- **F2** — quality Low / Medium / High · **M** — mute · **R** — restart

## Honest status

- **Not runtime-tested.** Friday's VM has no Unreal binary, so v0.1.0 is
  statically audited only (braces, includes, UE 5.9 API patterns). First
  Play on the Ally is the real test — send a screenshot of any compile
  error, black screen, or weird lighting and it gets fixed from there.
- The Windows SDK install was 21% done when last reported (2026-12-26);
  completion is unconfirmed, and the build cannot compile until it finishes.
- Expect the editor itself to be heavy on the Z1. Play-in-editor at Medium,
  720p–1080p, is the realistic target; a packaged build would run better.
- Materials are flat colours on basic shapes — the look comes from lighting,
  fog and bloom, not textures.
