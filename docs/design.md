# Design — Obsessive Heart (full game)

## Fantasy
Dark, comedic school/university anime: Yuna, an adult demon girl disguised
as a student, tries to win Ren over without revealing her true form to the
whole academy. The player controls the yandere — the humor comes from the
contrast between cuteness, obsession, and absurd demon powers.

## Pillars
1. **Obsession as a resource** — rises near Ren and when collecting hearts;
   too high and Yuna loses control.
2. **Suspicion** — the teacher and cameras detect horns/wings; lockers and
   disguises reduce it.
3. **Sanity** — rivals and rejection drain it; pudding, tea, and sakura
   restore it.
4. **Demon powers** — wing dash, terrifying gaze, turning objects into
   pudding (the house signature), brief invisibility.

## Full-game structure
- School days with schedules (classes, lunch, club, festival).
- Rivals with their own routines and jealousy events.
- Endings: confession accepted, demon form revealed, expelled from the
  academy, queen of the Potato-Pudding Kingdom (secret ending).
- All characters are adults (university academy), romance with no explicit
  content, and conflict with no graphic violence.

## Mission system (v0.4.0)

A sequence of 8 missions across 3 days, identical in the C++ core, the APK,
and the Windows client (state exposed in JSON under `mission`):

| Day | Mission | Objective | Reward |
|---|---|---|---|
| 1 | First Fragments | Collect 2 hearts | +8 sanity, -4 obsession |
| 1 | Eyes on Ren | Watch Ren from 2-3 tiles for 3 turns unseen | +10 sanity, -4 obsession, +15 Ren relationship |
| 2 | Marked Territory | Scare off or eliminate 1 rival | +8 sanity, -6 obsession |
| 2 | Shadow in the Locker | Hide in a locker for 3 turns | +12 sanity, -4 obsession, +5 Kaede relationship |
| 2 | Almost There | Collect 4 hearts total | +8 sanity, -4 obsession |
| 3 | A Quiet Gift | Pick up the Gift and give it to Ren | +14 sanity, -8 obsession, +30 Ren relationship |
| 3 | The Last Fragment | Collect the 5th heart | +10 sanity, -4 obsession |
| 3 | Under the Sakura | Confess to Ren (relationship 50+) | Good ending (90+: special) |

The confession is only accepted on the last mission; out-of-order actions
count when they make sense (hearts and dealt-with rivals are cumulative).
Less caricature in tone: white/navy sailor uniform with a red bow, a bright
courtyard with a fountain and sakuras, adult characters, and conflict with
no graphic violence — generic school-simulator mechanics, without copying
assets, names, or text from other games.

## Inventory, elimination, relationships (v0.5.0)

Identical in the C++ core, the APK, and the Windows client (state exposed in
JSON under `inventory` and `relationships`).

### Backpack (keys 1-6 / tap the item)
| Item | Type | Effect |
|---|---|---|
| Locker Key | permanent | Hide/unhide next to a locker; while hidden, suspicion decays faster and sanity regenerates |
| Sleep Potion | consumable | Next to a rival: she sleeps through the rest of the day (eliminated) |
| Anonymous Letter | consumable | Within 2 tiles of a rival: she is expelled after the scandal (eliminated, low suspicion) |
| Gift for Ren | consumable | Given to Ren with E: +30 relationship, completes the gift mission |
| Camera | permanent | Photo of Ren from 2-4 tiles (+relationship, counts for watching); evidence photo of a rival (-her relationship) |
| Demon Amulet | permanent | Banishing costs 12 sanity instead of 25; dash cooldown 3 instead of 5 |

### Ways to eliminate a rival (fictional, non-graphic)
| Method | Requirement | Cost | Suspicion |
|---|---|---|---|
| Scare (E) | adjacent | 14 sanity | +20 if witnessed |
| Banishment (X) | adjacent | 25 sanity (12 with amulet), +12 obsession | +10, or +45 if witnessed |
| Sleep Potion | item + adjacent | 5 sanity, +6 obsession | +5, or +30 if witnessed |
| Anonymous Letter | item + within 2 tiles | +3 obsession | +2, or +10 if witnessed |

Eliminated rivals leave the map for good; the other rivals' relationships
drop, and a witnessing Teacher Kaede loses 25 relationship. Any method
completes "Marked Territory".

### Relationships (-100..100)
- **Ren** starts at +10: talking +4, gift +30, watching mission +15,
  photos +2. Confession needs 50+; 90+ is the special ending.
- **Rivals** start at -10/0/+5: being scared -40, evidence photo -10,
  another rival eliminated -20, eliminated herself -100.
- **Teacher Kaede** starts at 0: spotting Yuna -3/turn, witnessing a scare
  -10, witnessing an elimination -25, locker mission +5.

## Brutality, dialogues, dark tone (v0.5.0 RPG)

Identical in the C++ core, the APK, and the Windows client (state exposed in
JSON under `brutality`, `dialogue`, `inner_voice`).

### Brutality (0-100)
Bands: **Sweet** (<20), **Jealous** (<40), **Obsessive** (<60),
**Paranoid** (<80), **Psychopath** (80+). Starts at 20.

- Rises: banishment +22, scare +15, sleep potion +14, anonymous letter +8,
  threatening/psychopath dialogue answers +14..18, evidence photo +4.
- Falls: sweet/calm dialogue answers -3..10, kind conversation with Ren -2,
  apologizing to a scared rival -10.
- **High (60+)**: fear aura (rivals flee from Yuna instead of patrolling),
  flirting events stop, paranoia events fire ("Teacher Kaede touched Ren's
  wallet?!"), elimination costs less sanity (she enjoys it), the UI turns
  dark with a red vignette in the APK, inner-voice lines turn somber,
  Ren relationship gains shrink, suspicion decays slower, and at 80+
  sanity slowly drains.
- **Low (<20)**: other girls flirt with Ren more often (flirt events that
  threaten the relationship), but Yuna is calm: social bonus on Ren gains,
  faster suspicion decay, no paranoia.

### Dialogue choices (RPG)
Nineteen scripted scenes, 4 answers each (sweet/shy/jealous/psychopath/
calm/honest), every answer moving relationships, brutality, sanity,
obsession, and suspicion. One-shot scenes are tracked so they never repeat
or soft-lock the game; dialogue pauses the world while open.

Ren (talk with E; queue unlocks with story progress):
1. `ren_chemistry` - first talk: "Yuna, are you okay? Can you tell me
   where the chemistry class is?"
2. `ren_library` - his hiding spot among the shelves.
3. `ren_rooftop_lunch` - sharing melon bread on the rooftop.
4. `ren_rain` - one umbrella, two people.
5. `ren_festival` - fireworks at the academy festival.
6. `ren_notices` - he notices people acting strange around Yuna; the line
   turns darker at brutality 60+ (red eyes).
7. `ren_gift` - handing over the gift (completes the gift mission).

Rivals (first talk with each rival is her scene; scaring comes after):
8. `rival_corridor` - Mika bumps into Yuna in the hallway.
9. `rival_help` - Rina drops her notes and asks for help.
10. `rival_rumor` - Sora spreads a rumor about horns by the fountain.
11. `rival_flirt` - a rival flirts with Ren (event; more frequent when
    brutality is low). Threatening her scares her off.
12. `scared_rival` - right after scaring a rival: spare, apologize,
    threaten, or laugh.

Teacher Kaede (talk with E):
13. `teacher_office` - called in for being distracted.
14. `teacher_praise` - praise for an excellent essay (calm conduct).
15. `teacher_warning` - a warning: students are frightened (high
    suspicion/brutality).
16. `teacher_wallet` - paranoia scene when brutality is 60+ and Teacher
    Kaede is near Ren.

Yuna alone (hide in a locker):
17. `yuna_mirror` - inner voice in the locker-door reflection.
18. `yuna_dream` - a dream of Ren under black sakura (later story).

Ending:
19. `confession` - final confession with choices; the ending depends on
    relationship and brutality: `sweet_confession` (brutality <20),
    `confession`, `special_confession` (Ren 90+), `dark_confession`
    (brutality 80+).

Core JSON: `dialogue {active, id, speaker, line, choices[{index, text,
tone}]}`; keys 1-4 answer while a dialogue is open (the world waits).
APK shows a dialogue box with buttons; the Windows client shows a
numbered menu.

## Graphics road
1. Current prototype: C++ simulation + anime 2D renderer + C# client.
2. Alpha: stylized anime 3D sprites/models (cel shading), dynamic lighting.
3. Beta on Angius: heavy engine, PBR materials, hair/cloth physics,
   post-processing.
4. Truly "realistic" needs 3D assets, motion capture, and a GPU — a
   long-term goal, not a prototype promise.

## Native Vulkan (Windows + Android)

Alongside the playable builds, the raymarched Sakura Academy scene now
ships as a **native Vulkan** app on both platforms — no WebView, no
ANGLE, no OpenGL translation layer:

- **Windows** (`dist/ObsessiveHeart-Vulkan-Windows.zip`): Win32 window +
  `VK_KHR_win32_surface` swapchain, embedded SPIR-V, animated over time,
  resize-safe. Cross-compiled with zig (`x86_64-windows-gnu`), linking
  `vulkan-1.dll` through a generated import library.
- **Android** (`dist/ObsessiveHeart-Vulkan.apk`, package
  `com.obsessiveheart.vulkan`): pure `NativeActivity`, arm64-v8a native
  library compiled with the official NDK clang, linking the system
  `libvulkan.so` directly. No Java/Kotlin code at all.
- **Shared renderer** (`native/vulkan/vulkan_app.cpp`): fullscreen
  triangle + fragment-shader ray marching with push constants
  (time/aspect). Windows uses the full `shaders/scene.frag`; Android
  uses `shaders/scene-mobile.frag`, the same scene with reduced march
  steps (primary 140→80, soft shadow 48→24, reflection 64→32) for
  mobile GPUs.
- **Honest version requirements**: the app requests Vulkan 1.0 — the
  version guaranteed on Android API 26+ (the APK's minSdk) and on any
  Windows driver with Vulkan support — then queries the physical
  device's real API version and adapts. Vulkan 1.1+ is common, but
  **Vulkan 1.4 is not guaranteed** on every device and is never assumed.
  The Windows window title and the Android log show the version the
  driver actually reports.
- Rebuild with `builds/build-vulkan-windows.sh` and
  `builds/build-vulkan-android.sh` (shared shader step:
  `builds/build-vulkan-common.sh`).
