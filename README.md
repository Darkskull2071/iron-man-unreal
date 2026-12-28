# Iron Man Game Unreal v0.1.3 (old-game flight mechanics)

A **brand-new, separate Unreal project** — not part of the Unity game, and not
an update to the older Unreal cave experiment. Both of those are untouched.

Tucker's direction: **our own endless city with his Mark 43 suit models,
no gameplay yet.** City is generated in C++ from engine basic shapes;
the suit (mesh, skeleton, Clean textures, animations) was extracted
from Tucker's old packaged game and imported under `Content/Suit`.
It opens on Unreal's empty Entry map and builds the city in code at Play.

**GitHub:** Darkskull2071/iron-man-unreal (its own repo, separate from Unity)
**Notion:** its own tracklist page, separate from the Iron Man Game tracklist.

## What's new in v0.1.3 (old-game flight mechanics)

From Tucker's old game (PleaseFridayUseThis) tutorial:
- **Toggle Flight Mode:** Space jump, Space again in air = flight,
  fly in camera direction, Space again cancels, land by hitting
  ground while facing down. F still toggles as fallback.
- **Fast Flight:** hold Left Shift (RB) in flight — auto-flies in
  camera direction, no movement input needed. Release cancels.
- **Aiming:** Right Mouse (LT) in flight — aim viewpoint, suit
  always faces camera direction, camera pulls in, FOV tightens.
- **Dodge:** C (B) in fast flight, toward camera facing
  (no input = upward dodge).
- **Flight types:** 1/2 cycles 5 speed types in flight.
- Reactor/eyes emissive brightened; feet toe-forward correction,
  chest straightened, torso material less chrome-blue (Tucker photo fix).
- Superhero landing (hit ground in fast flight), takeoff
  (forward + look up + hold Shift), B day / N night.

## Previously: v0.1.2 (procedural walking animations + visual fixes)

- **Brand-new walking animations:** procedural gait system in C++
  (distance-driven phase so feet don't skate, pelvis bob/sway/roll,
  counter-phase arm swing, rectified knee bend, chest counter-rotation,
  heavy armored stride). Extracted walk/run anims retired (lean+slide).
  Procedural flight pose too: hover repulsor stance, arms swept back
  at speed, thruster glow + point lights at hands/feet.
- **Moodier city:** exposure/contrast/saturation grade, darker palette,
  richer gold suit (less metallic sky wash), plaza pad no longer blown out.
- **Trees:** layered canopies (trunk, branches, 4-5 blobs, three greens)
  instead of lollipop spheres.
- **Flight collision:** storefronts/awnings/signs now collide and movement
  substeps, so fast flight no longer clips through buildings.
- **Perf:** Low TSR screen percentage 67%, shadow distance capped harder.
  No official FSR plugin exists for UE 5.9 yet (AMD ships 5.3-5.8);
  TSR remains, FSR CVars preset for when it lands.

## Previously: v0.1.1 (orbit camera + upscaling)

- **Orbit camera:** mouse / right stick orbits around the suit so you
  can see the front and sides; the suit turns toward its movement
  direction instead of locking to the camera. Flight camera unchanged.
- **Upscaling:** the AMD FidelityFX FSR plugin is not part of this
  UE 5.9 install (separate download), so v0.1.1 uses **TSR** with the
  F2 quality-tier screen percentage (Low 75% / Medium 90% / High 100%).
  FSR3 CVars are also set, so adding the AMD plugin later enables FSR
  without a code change.

## Previously: v0.1 (version reset — endless city + Mark 43 suit)

- **Version reset per Tucker:** this is the new v0.1 on the
  iron-man-unreal repo. The in-game updater will not downgrade an
  installed v0.1.7, so install this build from the zip once: unzip,
  delete `Binaries` + `Intermediate` if present, open
  `IronManTrailer.uproject`, **Yes** to rebuild. HUD reads v0.1.
- **Mark 43 suit player:** extracted from Tucker's old 18 GB UE5.0/5.1
  City Sample-based packaged game (mappings generated statically,
  mesh/textures/animations exported to glTF/PSA, imported into UE 5.9).
  Suit replaces the grey base player; existing walk/sprint/jump/fly
  movement drives it. **No gameplay yet:** no repulsors, no combat,
  no HUD changes.
- Endless chunked city, modular facades, procedural PBR, in-Unreal
  updater (U) and ROG Ally Low default (F2 quality) included.
- Compile fixes found on the Ally: shadowed `Owner`/`LogPath`
  declarations (C4458/C4459) renamed.

## Previously: v0.1.7 (PBR compile hotfix)

- **Fixes the v0.1.5/v0.1.6 compile error** on UE 5.9:
  `Cannot open include file: 'Materials/MaterialEditorOnlyData.h'`.
  That header does not exist — `UMaterialEditorOnlyData` is declared
  in `Materials/Material.h`, which was already included. Bad include
  removed; all other material-expression headers audited against the
  UE5 engine layout. Texture parameter nodes also get a default
  procedural texture so material compile always references a real
  texture (instances override per surface).
- **Recovery (editor won't open on the broken source, so U-update
  can't run):** unzip v0.1.7 over the project folder (keep `Saved`),
  delete `Binaries` + `Intermediate`, reopen
  `IronManTrailer.uproject`, **Yes** to rebuild. HUD reads v0.1.7.
- PBR textures, endless city, and updater-forces-rebuild included;
  design unchanged: big city + plain base player, no suit/combat.

## What's new in v0.1.6 (updater forces rebuild — hotfix)

- **Fixes "update installed but launch never rebuilds":** v0.1.5
  copied over fine, but reopening the project never prompted a
  rebuild and the old module kept loading. The install script now,
  after copying: verifies `Config/DefaultGame.ini` really contains
  the new `ProjectVersion` (banner + log if not), touches all
  `Source` files and the `.uproject` to now, and deletes the built
  module (`Binaries/Win64/UnrealEditor-IronManTrailer*` DLL/PDB and
  `UnrealEditor.modules`, renamed aside if the running editor locks
  the DLL) plus the module `Intermediate` build dirs. With the
  binaries gone, the next launch **must** prompt to rebuild.
- Every install step is logged to `Saved/Update/install.log`.
- **Recovery for the stuck v0.1.5 install (one time, manual):**
  close Unreal, delete the project's `Binaries` folder (and
  `Intermediate` too if it still won't prompt), reopen
  `IronManTrailer.uproject`, say **Yes** to rebuild. HUD should then
  read the new version. From v0.1.6 on, updates do this themselves.
- PBR textures + endless city from v0.1.5 included; design
  unchanged otherwise: big city + plain base player, no suit/combat.

## What's new in v0.1.5 (PBR textures + endless city)

- **Endless city:** the fixed ~900 m downtown is now deterministic
  240 m chunks (4x4 blocks) generated around the player — walk or fly
  forever in any direction, new blocks appear ahead, old ones despawn
  behind (one chunk built per tick, no ring-wide hitch). Streets line
  up across chunk boundaries on the global grid; revisiting a chunk
  rebuilds it identically (per-block seed). Downtown keeps the plaza
  spawn, elevated loop + running train; the river now runs endless
  north-south with bridges. Secondary skylines keep appearing from a
  smooth height field, parks scatter ~6% of blocks, traffic recycles
  around the player. Low (F2) loads a 3x3 chunk ring, Medium/High 5x5.
- **PBR textures, procedural, no binary assets:** albedo + normal +
  roughness maps generated in code at Play for glass, stone, brick,
  concrete, asphalt, sidewalk, roof, metal and grass, sampled by one
  parameterized parent material built in code (editor/PIE — how this
  is played) with per-surface roughness/metallic/UV repeat, tinted by
  the existing colour palette. Modular facade panels stay on top.
  Packaged builds (no editor material compiler) fall back to the flat
  colour buckets with PBR scalars.
- Design otherwise unchanged: plain base player, no suit/combat;
  controls unchanged; updater via GitHub API (U, U again, restart).

## What's new in v0.1.4 (updater via GitHub API)

- **Updater manifest now comes from the GitHub API** (contents route,
  raw Accept header) instead of raw.githubusercontent, whose CDN cache
  served Tucker a stale v0.1.2 manifest after v0.1.3 was pushed
  ("Up to date" when an update existed). The API route has no such
  cache. A 403 now reports as a GitHub API rate limit.
- **Note:** an installed v0.1.2 still uses the old raw route, so it
  finds v0.1.4 once that CDN cache clears (~5 minutes after push).
  After installing v0.1.4, every future check uses the API route.
- Modular facades from v0.1.3 included; design unchanged otherwise:
  big city + plain base player, no suit/combat.

## What's new in v0.1.3 (modular facades — updater test)

- **Modular facades:** plain tower boxes + window bands are replaced by
  a facade system built from instanced modules on all four faces of
  every tier: window panels (lit warm/cool, reflective, dark), vertical
  piers/mullions, floor bands, cornice/parapet crowns, and a ground
  floor storefront module with sloped awning + signage glow strip.
- **Four styles by building:** glass curtain wall, stone grid, brick,
  and modern slab, so downtown reads varied instead of uniform boxes.
- **Still Ally-first:** facade modules are scaled cubes in the same
  colour-bucket instanced meshes (static, no collision, no shadows),
  so the whole facade system is a handful of extra draw calls. The
  exact facade instance + bucket count is logged at Play
  (`[City] modular facade instances: ...`).
- **This release is the updater test:** open v0.1.2, Play, press **U**
  (should offer v0.1.3), press **U again** to install, then close
  Unreal, reopen the project, Yes to rebuild. Facades = update worked.
- Design unchanged otherwise: big city + plain base player, no
  suit/combat; streets, river, train, traffic, spawn unchanged.

## What's new in v0.1.2 (update from inside Unreal)

- **In-game updater:** the game checks GitHub on Play and whenever you
  press **U**. If a newer version exists, the HUD banner says so —
  press **U again** and it downloads the update and installs it over
  this project (old `Source`/`Config` backed up to
  `Saved/Update/backup-<version>/` first; `Saved` and `.git` are
  never touched; since v0.1.6 the built module binaries are deleted
  on purpose so the rebuild prompt is forced — see v0.1.6 above).
- **One honest last step:** a compiled module can't replace itself, so
  after installing, close Unreal, reopen `IronManTrailer.uproject`,
  and say **Yes** to rebuild. That's the whole update — no manual
  zip, no re-download.
- Manifest: `updates/latest.json` in the repo; download is the GitHub
  `main` archive. If the repo gets renamed to `Iron-Man-Game-Unreal`,
  GitHub redirects the old URLs, so the updater keeps working.
- **City visibility fix:** v0.1.1 compiled and PIE started on the
  Ally, but logged 52 "static component cannot attach to movable
  parent" errors — the city actor's root was movable while the
  instanced-mesh buckets are static, so the attaches aborted and the
  city was missing. Root is now Static to match; traffic buckets are
  Movable (per-frame instance transforms), train/player/lights were
  already consistently movable.
- Design unchanged: big city + plain base player, no suit/combat.

## What's new in v0.1.1 (compile hotfix)

- **Fixes the v0.1.0 build failure** on the Ally: `TrailerGameMode.cpp`
  included `Engine/SkyAtmosphere.h`, which doesn't exist in UE 5.9
  (fatal error C1083). The sky atmosphere is now a
  `USkyAtmosphereComponent` on a plain actor. The deprecated fog
  `*InscatteringColor` fields also moved to `*InscatteringLuminance`.
- Renamed for delivery to **Iron Man Game Unreal**
  (`iron-man-game-unreal-v0.1.1.zip`); internal module/class names are
  unchanged, so delete `Binaries`/`Intermediate`/`Saved` from the failed
  v0.1.0 attempt (or just unzip this fresh) and rebuild.
- Windows SDK / Game development with C++ is now installed on the Ally
  (VS 14.44 toolchain, SDK 10.0.26100 confirmed in the build log).
- Design unchanged: big city + plain base player, no suit/combat.

## What's in it

- **Endless dense city:** tight Manhattan-style grid of
  avenues and streets, hundreds of towers (glass, limestone, brick,
  concrete) with setback tiers, antennas, water towers, rooftop boxes,
  modular facades (window panels, piers, floor bands, storefronts with awnings). Tallest in the core (~230 m),
  with secondary skylines further out — it genuinely keeps going.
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

- **Instanced geometry:** each 240 m chunk is its own set of
  instanced-static-mesh buckets (one per colour/surface), so a chunk
  despawns as one actor. That is more draw calls than the old single
  city actor (~25 buckets x 9 chunks on Low) — the price of endless —
  still instanced, still no per-building actors. Only the 4 train
  cars are individual movable actors.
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
- **U** — check for updates (press again to install when one is available)

## Honest status

- **Not runtime-tested.** Friday's VM has no Unreal binary, so v0.1.7 is
  statically audited only (braces, includes, UE 5.9 API patterns). First
  Play on the Ally is the real test — send a screenshot of any compile
  error, black screen, or weird lighting and it gets fixed from there.
- The Windows SDK / C++ workload finished installing (confirmed in the
  2026-12-27 build log); v0.1.0 then failed only on the SkyAtmosphere
  header fixed above. v0.1.1 compiled and PIE started on the Ally (attach errors above); v0.1.2 added the updater + city mobility fix; v0.1.3 added modular facades; v0.1.4 switches the updater to the GitHub API; v0.1.5 adds endless chunks + procedural PBR (its U install copied but launch never prompted a rebuild — old module kept loading); v0.1.6 makes the updater delete the old binaries so the rebuild prompt is forced; its first Ally build then failed on the nonexistent MaterialEditorOnlyData.h include, fixed in v0.1.7. Compile, chunk streaming/perf, PBR look, and the forced-rebuild update are the pending tests.
- Expect the editor itself to be heavy on the Z1. Play-in-editor on Low,
  720p–1080p, is the realistic target; a packaged build would run better.
- PBR textures are procedural and generated at Play; if the parent
  material fails to build on the Ally, surfaces fall back to flat
  colours and the log says so (`[PBR] ...`).
