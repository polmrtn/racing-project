# Racing 2D Game

> **Provisional README** — to be completed before the delivery (game name, final differences, art credits).

A top-down night *touge* racing game: race five AI rivals down a Japanese mountain road at night, drift through the corners to charge your nitro and fight for first place over three laps. Made with **raylib** and **Box2D** for the Physics II course.

## Original game

Based on **Touge** by BRAINOS: https://brainos.itch.io/touge

## Team

- **Pol Martín** — Programming (physics, gameplay, AI, audio, effects)
- **Mikolaj Szeliga** — Art
- **Filip Patyk** — Art

## Repository

https://github.com/polmrtn/racing-project

## Controls

| Key | Action |
|---|---|
| ← / → or A / D | Steer |
| Space | Handbrake (drift) |
| ↑ / W | Nitro |
| ↓ / S | Brake |
| P / Esc | Pause |
| Enter | Start the race / continue / quit to the intro (while paused) |
| Esc (intro screen) | Quit the game |

The car accelerates by itself: you only steer, brake, drift and use the nitro.

### Debug keys

| Key | Action |
|---|---|
| F1 | Debug mode: draws every physics shape, enables the mouse joint (drag any car with the mouse) and shows the debug panel |
| 1 – 4 (F1 on) | Select a driving value in the debug panel (grip, drift grip, turn rate, top speed) |
| Q / E (F1 on) | Decrease / increase the selected value |
| 0 (F1 on) | Reset all values |
| F2 | Track editor: place waypoints and barriers with the mouse, Ctrl+S to save |

## Gameplay

- **3 laps** against **5 AI rivals**. Current lap time, last lap and best lap are always on screen, together with your race position.
- **Drifting**: hold Space while steering to slide through the corners. The drift is locked to the side it started: steering the other way breaks it.
- **Nitro (special mechanic)**: drifting fills the nitro bar; hold ↑ / W to spend it for extra engine power.
- **Grass**: leaving the road slows the car down, reduces its grip and makes it turn worse.
- **Result screen**: final position, total time, time of every lap (the fastest in gold) and top speed.

## Differences with the original

*(To review against the original before the delivery)*

- **Night race**: a dark layer over the world, with headlights, tail lights that brighten when braking, street lamps along the track and a glowing nitro flame.
- **AI rivals** that follow racing lines in three lanes, overtake, brake before corners, drift through the sharp ones and use the nitro on straights.
- **Nitro charged by drifting**, as a risk/reward mechanic.
- **Effects**: skid marks that fade out, drift smoke and a camera shake on crashes and with the nitro.
- **Physics-based driving** (Box2D): engine and drag forces, tire grip limited by friction (μ·N), handbrake drift and a fixed physics time step.

## Physics

- Box2D 2.4 with a **fixed time step** (1/60 s), so the driving is the same at any frame rate.
- The car is a **dynamic capsule** (box + two circles) so it can slide along walls without getting stuck.
- Forces are applied by hand each frame: engine (F = m·a), drag proportional to the speed (gives the top speed), brakes, and a **sideways grip impulse limited to μ·m·g·dt**: when the tires cannot hold, the car slides (drift).
- The road is a set of **sensor** shapes built from the track waypoints: touching none of them means the car is on the grass.
- Walls are two-sided **edge** shapes.

## Credits

### Music

- "(song title)" — **Music by Karl Casey @ White Bat Audio** — https://karlcasey.bandcamp.com/

### Sound effects (Pixabay)

| File | Title | Author |
|---|---|---|
| `engine.wav` | Engine | freesound_community |
| `drift.wav` | визг колёс | olenchic |
| `crash.wav` | Car Crash Sound | DRAGON-STUDIO |
| `beep.wav` | beep | u_s026io00zm |
| `lap.wav` | Simple Notify Completed Process | vyna |

### Libraries

- [raylib](https://www.raylib.com/) — zlib license
- [Box2D](https://box2d.org/) — MIT license

## License

This project is licensed under an unmodified MIT license. Check [LICENSE](LICENSE) for further details.
