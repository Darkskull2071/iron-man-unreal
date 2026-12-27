# Iron Man Game — Unreal v0.1.0 (Big City start)

A **brand-new, separate Unreal project** — not part of the Unity game, and not
an update to the older Unreal cave experiment. Both of those are untouched.

Tucker's direction for the start: **just a big city, like Chicago or
New York, with a plain base player. No suit yet.** Original homage only:
no Marvel assets, logos, landmarks, or exact city replica. Everything is
generated in C++ from engine basic shapes — no binary assets, no .umap.
It opens on Unreal's empty Entry map and builds the city in code at Play.

**GitHub:** Darkskull2071/iron-man-unreal (its own repo, separate from Unity)
**Notion:** its own tracklist page, separate from the Iron Man Game tracklist.

## What's in v0.1.0

- **Big dense downtown, ~900 m across:** tight Manhattan-style grid of
  avenues and streets, hundreds of towers (glass, limestone, brick,
  concrete) with setback tiers, antennas, water towers, rooftop boxes,
  window bands and storefront glow. Tallest in the core (~230 m),
  stepping down toward the edges, with a backdrop skyline ring fading
  into the haze so the city feels like it keeps going.
- **Chicago flavour:** a river cutting through downtown with stone
  embankments, a tree-lined riverwalk, steel truss bridges with
  limestone towers, tour boats, and an **elevated loop train** circling
  downtown on steel girders with corner stations — the train runs.
- **Street life:** instanced traffic driving the avenues and streets,
  central plaza with landing pad, fountain and trees, two parks,
  street lamps downtown, daylight sun and light city haze.
- **Plain base player:** neutral grey humanoid, third person. Walk,
  sprint, jump, arm/leg swing. **F** toggles a simple exploration fly
  mode (hover, Shift fast, X brake, Alt dash, touch down to land) so
  you can actually see the whole city — no suit, no weapons, no
  effects. Minimal HUD: speed, altitude, quality. No timer.
- **Removed from the first draft before delivery:** loadout screen,
  drone waves, mech, repulsors/missiles/unibeam/melee, hull/energy HUD.

## ROG Ally performance

Built to run on the Ally Z1 first, look pretty second:

- **Instanced geometry:** the whole city is a handful of
  instanced-static-mesh components (one per colour), so thousands of
  buildings, windows, lamps and road markings cost a few draw calls.
  Only the 4 train cars are individual movable actors.
- **Lumen GI/reflections OFF, virtual shadow maps OFF, Nanite off**
  (project settings + console variables).
- **One directional light**, shadow distance capped at ~220 m,
  CSM resolution capped at 1024. No dynamic point lights anywhere.
- **Fog as draw distance:** exponential height haze fades far towers
  instead of hard-popping them; backdrop ring has no collision/shadows.
- **Low default scalability:** starts on Low (75% screen percentage,
  low shadow/post/effects/view-distance, small fog grid) targeting
  smooth 720p–1080p in editor Play. **F2** cycles Low / Medium / High.

## How to open it (ROG Ally)

1. **Windows SDK first:** this is a C++ project. In Visual Studio Installer,
   make sure **Game development with C++** is installed including the
   **Windows 11 SDK (10.0.26100.0)**. Without the SDK the module rebuild
   fails before compiling any game code. If the SDK install is still
   running, let it finish.
2. Unzip somewhere short, e.g. `C:\Games\IronManCity\`
   (avoid deep paths and OneDrive folders).
3. Double-click `IronManTrailer.uproject` (Unreal Engine **5.9**).
   If it asks to rebuild the IronManTrailer module, say **Yes** — first
   build takes a few minutes. If old Binaries/Intermediate/Saved folders
   exist from a failed attempt, delete them first, then reopen.
4. The editor opens on an empty map — that's correct. Press **Play**.
5. Click into the game viewport once so mouse look captures. You spawn
   standing in the central plaza. Walk, or press **F** and fly the city.

## Controls

- **WASD / arrows / left stick** — move · **Mouse / right stick** — look
- **Shift / LT** — sprint (fast fly while flying)
- **Space / A** — jump (rise while flying) · **Ctrl or C / B** — descend
- **F / Y** — toggle fly / land · **X / left-stick click** — brake (fly)
- **Alt / right-stick click** — dash burst
- **F2** — quality Low / Medium / High · **M** — mute · **R** — restart

## Honest status

- **Not runtime-tested.** Friday's VM has no Unreal binary, so v0.1.0 is
  statically audited only (braces, includes, UE 5.9 API patterns). First
  Play on the Ally is the real test — send a screenshot of any compile
  error, black screen, or weird lighting and it gets fixed from there.
- The Windows SDK install was 21% done when last reported (2026-12-26);
  completion is unconfirmed, and the build cannot compile until it finishes.
- Expect the editor itself to be heavy on the Z1. Play-in-editor on Low,
  720p–1080p, is the realistic target; a packaged build would run better.
- Materials are flat colours on basic shapes — the look comes from
  lighting, fog and density, not textures.
