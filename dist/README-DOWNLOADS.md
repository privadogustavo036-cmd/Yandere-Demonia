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
Q demon dash · X banish rival · 1-6 use backpack item · P/F2 screenshot ·
H help · Space pause · R restart · Esc quit.

## Android (.apk)

**File:** `YandereDemonia.apk` (~21 KB, Android 7.0+)

1. Download the APK on your phone and tap it to install.
2. If Android asks, allow **installing apps from unknown sources** for the
   browser/file manager used for the download.
3. Open **Obsessive Heart** from the home screen. Play with the on-screen
   buttons, tap the backpack items, or swipe on the map.

The APK is debug-signed (not a Play Store build) and contains a playable
HTML5 version of the game in a WebView — with the same missions, inventory,
elimination methods, and relationships as the PC version.

## How they were built

Reproducible scripts in `builds/`:

- `builds/build-windows.sh` — publishes the C# client for win-x64
  (self-contained) and cross-compiles `yandere_core.dll` from C++ with
  zig cc.
- `builds/build-android.sh` — builds the Android app with the official
  JDK + build-tools (aapt2/d8/zipalign/apksigner), no Gradle.

SHA-256 of this release:

- `YandereDemonia-Windows.zip`: `eddd0500075547a9d4e18ad722671f9e096ee1e128c1b4edaa729275ab19f8b6`
- `YandereDemonia.apk`: `7b57d74c1890e6c0c4be654e495b04f7538e1cd024186dd521e3fdc37475d747`

## Changelog v0.5.0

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
- APK versionCode 4 / 0.5.0, app label "Obsessive Heart"; Windows client
  shows backpack and relationship panels.

SHA-256 v0.5.0: APK `7b57d74c1890e6c0c4be654e495b04f7538e1cd024186dd521e3fdc37475d747` · Windows `eddd0500075547a9d4e18ad722671f9e096ee1e128c1b4edaa729275ab19f8b6`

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
