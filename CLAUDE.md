# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What This Repo Is

A minimal keymap-only repo for the **Symphony** keymap targeting the **splitkb Aurora Lily58 rev1** split keyboard. There is no QMK source here — QMK is fetched from upstream by CI at build time. The only files that matter are the keymap source under `keyboards/splitkb/aurora/lily58/keymaps/Symphony/`.

## Building Firmware

### Via GitHub Actions (primary workflow)

Push a semver tag to trigger a build and create a GitHub Release draft:

```bash
git tag v0.0.9
git push origin v0.0.9
```

The workflow (`.github/workflows/build.yml`) clones the latest `qmk/qmk_firmware` master, injects the Symphony keymap, compiles with:

```bash
qmk compile -e CONVERT_TO=promicro_rp2040 -kb splitkb/aurora/lily58/rev1 -km Symphony
```

Then creates a draft GitHub Release with the `.uf2` attached. Publish the draft manually when ready.

### Locally

```bash
# Assumes QMK is already set up (qmk setup --yes run once)
cp -r keyboards/splitkb/aurora/lily58/keymaps/Symphony ~/qmk_firmware/keyboards/splitkb/aurora/lily58/keymaps/Symphony
cd ~/qmk_firmware
qmk compile -e CONVERT_TO=promicro_rp2040 -kb splitkb/aurora/lily58/rev1 -km Symphony
```

## Symphony Keymap Architecture

| File | Purpose |
|------|---------|
| `keymap.c` | Layer definitions, RGB matrix callbacks, Raw HID handler, OS detection hook |
| `config.h` | Hardware pin config, LED count (68 total, 34/side), OS detection tuning |
| `rules.mk` | Feature flags — enables OS_DETECTION, OLED, RGB_MATRIX, RAW_HID, LTO |
| `helpers.c/h` | Modifier-state utilities used across keymap and effects |
| `effects/fire_effect.c` | Custom framebuffer fire animation with 6-color palette |

### Key Features

- **OS Detection** — debounced at 250ms, single-report mode; drives OS-specific key behavior
- **RGB Matrix** — layer-aware effects; `SPLIT_LAYER_STATE_ENABLE` syncs active layer to right half via serial (`D2`)
- **Raw HID** — communicates with the **Lilly Peak** desktop overlay app; sends layer state and OS info as HID packets
- **Fire Effect** — custom framebuffer animation in `effects/fire_effect.c`; registered as an RGB Matrix effect
- **Target MCU** — Pro Micro RP2040 (`CONVERT_TO=promicro_rp2040`)

### Layers

`DEFAULT → NAV → FN → GAME → NUM → SYM`
