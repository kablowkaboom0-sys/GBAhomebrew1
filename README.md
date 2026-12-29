# Midnight Touge

An original pseudo-3D mountain-pass racing homebrew for the Game Boy Advance.

This project is inspired by the *style* of classic arcade touge racers. It is not an Initial D port and contains no original Initial D code, characters, music, cars, tracks, or other assets.

## Current prototype

- 240x160 Mode 3 framebuffer renderer
- Pseudo-3D road with alternating asphalt, shoulders, center dashes, and roadside posts
- Steering, acceleration (A), braking (B), and reset (START)
- Speed bar and simple rival/player car sprites
- Alternating mountain bends

## Build

Install devkitPro with the GBA development tools and libgba, then:

```sh
export DEVKITPRO=/opt/devkitpro
make
```

The output is `midnight_touge.gba`. Open it in a GBA emulator or flash-cart workflow.

## Controls

| Button | Action |
|---|---|
| D-pad Left / Right | Steer |
| A | Accelerate |
| B | Brake |
| START | Reset run |

## Notes

This is an early playable prototype. Road projection, collision, opponent AI, sound, title/menu screens, and more detailed original car/course art are planned for later milestones.
