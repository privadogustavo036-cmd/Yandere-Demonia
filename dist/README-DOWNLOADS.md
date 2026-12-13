# Downloads — Obsessive Heart: Sakura Academy v0.5.0

## Windows (.exe)

**File:** `YandereDemonia-Windows.zip` (~35 MB)

1. Download and extract the ZIP anywhere.
2. Open the `YandereDemonia` folder and double-click
   **`YandereDemonia.exe`**.
3. No .NET install needed — the build is self-contained. Keep
   `yandere_core.dll` (the game's C++ core) in the same folder as the
   `.exe`.
4. If SmartScreen complains about an "unknown publisher", click
   **More info → Run anyway** (no paid digital signature).

Controls: WASD/arrows move · E interact/hide/talk/gift/confess/scare ·
Q demon dash · X banish rival · 1-6 use backpack item · 1-4 answer dialogues · P/F2 screenshot ·
H help · Space pause · R restart · Esc quit.

## Android (.apk)

**File:** `YandereDemonia.apk` (~25 KB, Android 7.0+)

1. Download the APK on your phone and tap it to install.
2. If Android asks, allow **installing apps from unknown sources** for the
   browser/file manager used for the download.
3. Open **Obsessive Heart** from the home screen. Play with the on-screen
   buttons, tap the backpack items, or swipe on the map.

The APK is debug-signed (not a Play Store build) and contains a playable
HTML5 version of the game in a WebView — with the same missions, inventory,
elimination methods, and relationships as the PC version.


## Native Vulkan builds (Windows + Android)

The raymarched Sakura Academy scene as a **native Vulkan** app — no
WebView, no ANGLE, no OpenGL translation layer. It renders the animated
3D scene directly on the GPU (swapchain + embedded SPIR-V shaders).

### Windows — `ObsessiveHeart-Vulkan-Windows.zip` (~201 KB)

1. Extract the ZIP and double-click **`ObsessiveHeart-Vulkan.exe`**.
2. Esc quits; resizing is supported. The window title shows the Vulkan
   version your GPU driver reports.
3. Requires Windows 10/11 with a Vulkan-capable GPU and an up-to-date
   driver. If no Vulkan driver is found, the app shows an error dialog.
   Unsigned build: SmartScreen → **More info → Run anyway**.

### Android — `ObsessiveHeart-Vulkan.apk` (~193 KB, Android 8.0+)

1. Install the APK (allow unknown sources if asked) and open
   **Obsessive Heart Vulkan**. It is a separate app from the playable
   WebView game (`com.obsessiveheart.vulkan`, landscape, arm64-v8a).
2. Pure NativeActivity + system `libvulkan.so`; the mobile shader
   variant reduces ray-march steps for phone GPUs.

**Honest version requirements:** both builds request Vulkan 1.0 — the
version guaranteed on Android API 26+ and on Windows drivers with Vulkan
support — and query the device's real API version at startup, adapting
to whatever the driver offers. Vulkan 1.1+ is common; **Vulkan 1.4 is
not guaranteed** on every device and is never assumed.

SHA-256 (native Vulkan):

- `ObsessiveHeart-Vulkan-Windows.zip`: `3847f7e774db762a3ea386cf3821e6d3aa6e47f3a8caea90479ea9ddacde9f34`
- `ObsessiveHeart-Vulkan.apk`: `ecc6dc3b9dea3a7a0f923b2b46814973a5d4f1cbb66186e552f444a06a44395c`

Rebuild scripts: `builds/build-vulkan-windows.sh`,
`builds/build-vulkan-android.sh` (NDK r27c, debug-signed APK).

## How they were built

Reproducible scripts in `builds/`:

- `builds/build-windows.sh` — publishes the C# client for win-x64
  (self-contained) and cross-compiles `yandere_core.dll` from C++ with
  zig cc.
- `builds/build-android.sh` — builds the Android app with the official
  JDK + build-tools (aapt2/d8/zipalign/apksigner), no Gradle.
- `builds/build-vulkan-windows.sh` / `builds/build-vulkan-android.sh` —
  native Vulkan apps (Win32 + vulkan-1.dll via zig; NativeActivity +
  libvulkan.so via the official NDK), embedded SPIR-V shaders.

SHA-256 of this release:

- `YandereDemonia-Windows.zip`: `4b38bd76ce3c2c2707350c3cf09583b6d23781dd7517eea00682bb4ae14da9f3`
- `YandereDemonia.apk`: `e5cdafc88514e867b23d84f0aa38efa0e7b1146a7c76e8825f4dcfa8e36bab13`

## Changelog v0.5.0

- **Brutality system** (Sweet/Jealous/Obsessive/Paranoid/Psychopath):
  scaring, banishing and threatening raise it; kind acts lower it. High
  brutality means a fear aura (rivals flee), paranoia events ("did someone
  touch his wallet?!"), a dark tone with red vignette in the APK, cheaper
  elimination and smaller Ren gains. Low brutality means other girls flirt
  with Ren more often, but Yuna stays calm with social bonuses.
- **RPG dialogue choices**: 19 scripted scenes with 4 answers each. Ren:
  chemistry class, library, rooftop lunch, rain umbrella, academy
  festival, he notices something strange (darker at high brutality), the
  gift. Rivals: corridor clash, asking for help, spreading a rumor, the
  flirt event, scared rival. Teacher Kaede: office call, praise, warning,
  the wallet paranoia. Yuna alone: mirror and dream inner-voice scenes
  while hiding in a locker. Plus the final confession. Every answer moves
  relationships, brutality, sanity, obsession and suspicion; the
  confession ending depends on how dark Yuna became (sweet / normal /
  special / dark).

- **Repository and game migrated to English**; the game is now
  **Obsessive Heart: Sakura Academy**.
- **Inventory**: 6 items around the academy (Locker Key, Sleep Potion,
  Anonymous Letter, Gift for Ren, Camera, Demon Amulet), backpack panel,
  keys 1-6 / tap to use, consumables and permanent items with passive
  effects.
- **Rival elimination, 4 ways** (fictional, non-graphic): scare (E),
  banishment (X), sleep potion, anonymous-letter expulsion — each with its
  own requirements, sanity/obsession costs, and suspicion, which spikes if
  Teacher Kaede witnesses it.
- **Relationships** (-100..100) for Ren, each rival, and Teacher Kaede,
  reacting to your actions; the confession needs Ren at 50+, and 90+
  unlocks the special ending.
- APK versionCode 6 / 0.5.0, app label "Obsessive Heart"; Windows client
  shows backpack and relationship panels.

SHA-256 v0.5.0: APK `e5cdafc88514e867b23d84f0aa38efa0e7b1146a7c76e8825f4dcfa8e36bab13` · Windows `4b38bd76ce3c2c2707350c3cf09583b6d23781dd7517eea00682bb4ae14da9f3`

## Changelog v0.4.0

- **Mission system**: 8 missions across 3 days, identical on PC and
  Android — collect hearts, watch Ren unseen, scare a rival, hide in a
  locker, give a gift, and confess under the sakura. Current-mission panel,
  sanity/obsession rewards, confession locked to the last mission.
- Less caricature in tone: white/navy sailor uniform with a red bow, bright
  courtyard with fountain and sakuras in the APK.
- APK versionCode 3 / 0.4.0; Windows client shows the current mission.

SHA-256 v0.4.0: APK `06c74e05fbf241bc27606f8c39bea8f31bc8d87d2bd24b43e95545f824400429` · Windows `bd964e1ed8003deed1c6e837fbb52bcd7ddac5ca9f2365a2d8fc55c9f9d8f9ba`

## Changelog v0.3.0

- Bug fixes: teacher/rivals no longer get stuck on walls (BFS pathfinding),
  dash goes in the last direction with a cooldown, a win cannot become a
  loss in the same turn, Ren strolls without teleporting, locker hiding
  works, NPC collision, invalid input does not consume a turn.
- APK: canvas-drawn characters (no emoji), animated petals, WebAudio
  sounds, pause/help/win/lose screens, and device GPU/graphics-API
  detection (WebGL over ANGLE/Vulkan on most modern Androids; native
  Vulkan 1.4 depends on the driver — honest text on the help screen).
- Windows: help (H), pause, restart (R), timestamped screenshots in art/
  next to the .exe, `--help`, and a friendly error if the DLL is missing.

SHA-256 v0.3.0: APK `57c75a06e98157071c60b4f7f619eb53f9a40c664ed10c4e0e6c6ee552efeccf` · Windows `b3fbdbaee419dc2b8bf14b42d2ad21fd4b51d2fd5268fb708af84974184e0735`
