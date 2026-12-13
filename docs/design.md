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

## Graphics road
1. Current prototype: C++ simulation + anime 2D renderer + C# client.
2. Alpha: stylized anime 3D sprites/models (cel shading), dynamic lighting.
3. Beta on Angius: heavy engine, PBR materials, hair/cloth physics,
   post-processing.
4. Truly "realistic" needs 3D assets, motion capture, and a GPU — a
   long-term goal, not a prototype promise.
