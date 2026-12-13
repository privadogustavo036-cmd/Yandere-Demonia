# Downloads — Obsessive Heart: Sakura Academy v0.6.0

**Native only: Windows, Linux, and Android.** The web/WebView version was
removed in v0.6.0 — there is no browser or HTML5 build anymore.

## Windows — playable game

**File:** `YandereDemonia-Windows.zip` (~35 MB)

1. Extract the ZIP anywhere and open **`YandereDemonia.exe`**.
2. Self-contained: no .NET install needed. Keep `yandere_core.dll` next
   to the `.exe`.
3. SmartScreen "unknown publisher" → **More info → Run anyway** (no paid
   digital signature).

Controls: WASD/arrows move · E interact/hide/talk/gift/confess/scare ·
Q demon dash · X banish rival · 1-6 backpack item · 1-4 dialogue answers ·
P/F2 screenshot · H help · Space pause · R restart · Esc quit.

## Linux — playable game (new in v0.6.0)

**File:** `ObsessiveHeart-Linux.tar.gz` (~34 MB, x86_64)

```bash
tar -xzf ObsessiveHeart-Linux.tar.gz
cd ObsessiveHeart
./YandereDemonia
```

Self-contained (.NET runtime embedded, `libyandere_core.so` included);
same controls as Windows. `./YandereDemonia --help` and
`./YandereDemonia --demo` work headless.

## Android — playable native game (new in v0.6.0)

**File:** `ObsessiveHeart-Android.apk` (~385 KB, Android 8.0+, arm64)

1. Install the APK (allow unknown sources if asked) and open
   **Obsessive Heart**. Debug-signed sideload build, landscape.
2. Pure native: `NativeActivity` + Vulkan + the C++ game core compiled
   for arm64. No Java/Kotlin, no WebView, no ANGLE.
3. Controls: on-screen D-pad (hold to repeat), tap a tile to step toward
   it, swipe to move, **E** talk/interact, **Q** demon dash, **X** banish,
   backpack slots 1-6, tappable dialogue choices. Physical keyboard
   WASD/arrows/E/Q/X/1-6 also works.
4. Full game: 8 missions over 3 days, 19 dialogue scenes, inventory,
   relationships, brutality with dark tone, 4 elimination methods,
   multiple endings, Play Again.

Known limits: turn-based movement (one tile per tap), no save/persistence
(closing the app restarts), no sound, arm64 + landscape only.

## Native Vulkan scene apps

The raymarched Sakura Academy scene as a native Vulkan app (swapchain +
embedded SPIR-V), alongside the playable builds:

- **Windows** — `ObsessiveHeart-Vulkan-Windows.zip` (~201 KB): extract,
  run `ObsessiveHeart-Vulkan.exe`, Esc quits. Needs a Vulkan-capable GPU
  driver; the window title shows the driver's real Vulkan version.
- **Linux** — `ObsessiveHeart-Vulkan-Linux.tar.gz` (~37 KB): XCB window
  (Wayland via XWayland), Esc/Q quits, `--frames N` smoke test. Needs
  `libvulkan.so.1` + `libxcb.so.1` and a Vulkan driver; a real GPU is
  strongly recommended (the raymarcher is heavy in software rendering).

Honest version requirements: the apps request Vulkan 1.0 (guaranteed on
Android API 26+ and on Windows/Linux drivers with Vulkan support) and
query the device's real API version. Vulkan 1.1+ is common; **Vulkan 1.4
is not guaranteed** on every device and is never assumed.

## SHA-256 (v0.6.0)

- `YandereDemonia-Windows.zip`: `b7d1883830d803a2e7733fb13be643d19b7df65e5c081e1aa24c12722a09a73a`
- `ObsessiveHeart-Linux.tar.gz`: `562cea27e5dcc36eee9af4724cd660f924f3c22c90a8fc3a7fceb6ce46459548`
- `ObsessiveHeart-Android.apk`: `bf8963c751efc4970784d0f956912770ebbfb75ddd482089f8c1cec796e29ecc`
- `ObsessiveHeart-Vulkan-Windows.zip`: `650fa2c6a396e660ae0ececd4f603f58586b7b2a4f96f105f332e328eec39087`
- `ObsessiveHeart-Vulkan-Linux.tar.gz`: `6d420a52d15b98e498eed0d84d21e210d51aa28739655b5dfb8baea299fab837`
- `YandereDemonia-Modelos3D.zip`: `cd68c6486d65ef72b16e91eb2a27f7451a30c3a324bd64460bbdb5ed9ecf5e00`

## How they were built

- `builds/build-windows.sh` — C# client win-x64 self-contained +
  `yandere_core.dll` cross-compiled with zig.
- `builds/build-linux.sh` — C# client linux-x64 self-contained +
  `libyandere_core.so`, and the Linux Vulkan (XCB) app.
- `builds/build-vulkan-windows.sh` — Win32 Vulkan app via zig.
- `builds/build-vulkan-android.sh` — NativeActivity Vulkan game APK via
  the official NDK r27c (debug-signed).

## Changelog v0.6.0 — native only

- **Web version removed**: the HTML5/WebView APK, its Java activity, and
  its build script are gone. Platforms are **Windows, Linux, Android** —
  all native.
- **Linux is first-class**: playable linux-x64 build (tested running on
  the VM: `--help`, `--demo`, interactive pty session) and a Vulkan app
  with an XCB window (tested under Xvfb + Lavapipe, Vulkan 1.4.318).
- **Android is a real native game now**: the C++ core runs inside a
  NativeActivity + Vulkan APK with the full mission/dialogue/inventory/
  relationship/brutality/elimination game, touch controls, HUD, dark
  tone, endings, and Play Again (replaces the v0.5.0 scene viewer APK;
  same package, installs as an upgrade).
- **Core balance fix**: obsession cools slowly between spikes and
  paranoia/banishment spikes were softened, so the Psychopath path
  (banish all three rivals) no longer overflows obsession before the
  third elimination; fleeing rivals hesitate (trembling) so they can be
  caught. C++ test suite green again, with a BFS test walker.

## Changelog v0.5.0

- Brutality system (Sweet/Jealous/Obsessive/Paranoid/Psychopath), 19 RPG
  dialogue scenes with choices, inventory (6 items), 4 rival elimination
  methods, relationships affecting endings, full English migration,
  native Vulkan scene apps for Windows/Android, Blender v4 realism.

## Changelog v0.4.0

- Mission system: 8 missions across 3 days; sailor-uniform style;
  courtyard with fountain and sakuras.

## Changelog v0.3.0

- Bug fixes (BFS pathfinding, directional dash, win/lose same-turn,
  locker hiding, NPC collision) and Blender/Canva art.
