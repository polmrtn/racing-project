# Racing 2D Game

A top-down night *touge* racing game: race five AI rivals on a Japanese mountain road at night, drift through the corners to charge your nitro and fight for first place over three laps. Choose between two tracks. Made with **raylib** and **Box2D** for the Physics II course.

## Original game

Based on **Touge** by BRAINOS: https://brainos.itch.io/touge

## Team

- **Pol Martín**: Programming (physics, gameplay, AI, audio, effects, tracks integration)
- **Mikolaj Szeliga**: Art (tracks)
- **Filip Patyk**: Art (cars, intro screen) and intro screen animation

## Repository

https://github.com/polmrtn/racing-project

## Controls

| Key | Action |
|---|---|
| ← / → or A / D | Steer (and choose the track on the track select screen) |
| Space | Handbrake (drift) |
| ↑ / W | Nitro |
| ↓ / S | Brake. Held with the car stopped: reverse gear |
| P / Esc | Pause |
| Enter | Intro → track select → start the race / back to the intro after the result or while paused |
| Esc (intro screen) | Quit the game |
| Esc (track select) | Back to the intro |

The car accelerates by itself: you only steer, brake, drift and use the nitro.

### Debug keys

| Key | Action |
|---|---|
| F1 | Debug mode: draws every physics shape, enables the mouse joint (drag any car or cone with the mouse) and shows the debug panel |
| 1 – 4 (F1 on) | Select a driving value in the debug panel (grip, drift grip, turn rate, top speed) |
| Q / E (F1 on) | Decrease / increase the selected value |
| 0 (F1 on) | Reset all values |
| F2 | Track editor: place waypoints and barriers with the mouse, Ctrl+S to save |

## Differences with the original

- **Night race** with a blue tint over the whole world: yellow headlights, tail lights that brighten when braking, street lamps along the road, blinking lights on the guardrails and on the cones, and a nitro flame.
- **Five AI rivals** that follow racing lines in three lanes, overtake, brake before the corners, drift through the sharp ones, use the nitro on the straights and back up when they get stuck.
- **Nitro charged by drifting** and only usable out of the drift, as a risk/reward mechanic.
- **Two tracks** with a track select screen.
- **Dynamic obstacles**: traffic cones are physics bodies that fly away when hit.
- **Effects**: skid marks that fade out, drift smoke and a camera shake on crashes and with the nitro.
- **Physics-based driving** (Box2D): engine and drag forces, tire grip limited by friction (μ·N), handbrake drift and a fixed physics time step.

## Credits

### Art

- Cars: **Filip Patyk**
- Intro screen: edited by **Filip Patyk** from the Canva template *"Purple Illustrative 8Bit Pixel Playful Retro Game Competition Poster"* by **Letteringbynica**
- Tracks: **Mikolaj Szeliga**
- Traffic cone: [MetroCity - Free External Top Down Environment Asset Pack](https://jik-a-4.itch.io/metro) by **JIK-A-4**
- Trees: [Trees Top-down fake shadow](https://opengameart.org/content/trees-top-down-fake-shadow) by **Prime_8** (CC0)

### Music

- **Music by Karl Casey @ White Bat Audio**, https://karlcasey.bandcamp.com/

### Sound effects (Pixabay)

| File | Title | Author |
|---|---|---|
| `engine.wav` | Engine | freesound_community |
| `drift.wav` | визг колёс | olenchic |
| `crash.wav` | Car Crash Sound | DRAGON-STUDIO |
| `beep.wav` | beep | u_s026io00zm |
| `lap.wav` | Simple Notify Completed Process | vyna |

### Libraries

- [raylib](https://www.raylib.com/): zlib license
- [Box2D](https://box2d.org/): MIT license

## License

This project is licensed under an unmodified MIT license. Check [LICENSE](LICENSE) for further details.
