# Midnight Touge

An original pseudo-3D mountain-pass racing homebrew for the Game Boy Advance.

This project is inspired by the broad style of classic arcade touge racers. It is not an Initial D port and contains no original Initial D code, characters, music, cars, tracks, or other assets.

## Versions

- **C/libgba prototype:** `src/main.c` (builds with the included Makefile and devkitARM).
- **Lua port:** `lua/main.lua` (targets the GBA Lua SDK's PICO-8-flavored Lua dialect).

The Lua port keeps the pseudo-3D road, steering, acceleration, handbrake drift/grip model, rival car, skid puffs, and HUD. The C and Lua versions are separate implementations; the Lua file is not a drop-in replacement for the C Makefile.

## Try the Lua version in a browser

1. Open the [GBA Lua browser IDE project](https://github.com/monteslu/gba_lua_web) and follow its README to launch the editor.
2. Start a blank GBA Lua project.
3. Copy the contents of `lua/main.lua` from this repository into the editor's `main.lua`.
4. Press **Play** (Ctrl+Enter / Ctrl+R in the IDE) to build and run it in the browser emulator.
5. Use the IDE's ROM export/download control to save a `.gba` file if you want to open it in another emulator.

The browser IDE uses the [GBA Lua SDK](https://github.com/monteslu/gba_lua_sdk), which compiles its Lua dialect into a native GBA ROM.

## Lua controls

| Input | Action |
|---|---|
| D-pad Left / Right | Steer |
| A | Accelerate |
| B | Handbrake / drift |
| D-pad Down | Brake |
| START | Reset run |

In the browser IDE's default keyboard mapping, arrows control the D-pad, **X** is GBA A, **Z** is GBA B, and **Enter** is START.

## C version build

Install devkitPro with the GBA development tools and libgba, then:

```sh
export DEVKITPRO=/opt/devkitpro
make
```

The output is `midnight_touge.gba`. Open it in a GBA emulator.

## Notes

Both versions are early prototypes and have not yet been verified in an emulator in this repository. The Lua port is written for the documented gbalua dialect, not general-purpose Lua 5.x. Build and play-test it in the browser IDE before treating it as a tested release.
