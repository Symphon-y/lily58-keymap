# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What This Repo Is

A minimal keymap-only repo for the **Symphony** keymap targeting the **splitkb Aurora Lily58 rev1** split keyboard. There is no QMK source here — QMK is fetched from upstream by CI at build time. The only files that matter are the keymap source under `keyboards/splitkb/aurora/lily58/keymaps/Symphony/`.

> `keyboards/splitkb/aurora/lily58/keymaps/Symphony/readme.md` is the stock Aurora Lily58 readme carried over from QMK — it does not describe the Symphony keymap.

## Lilly Peak Keymap JSON

`keyboards/lily58.json` is auto-generated from `keymap.c` and attached to every GitHub release alongside the `.uf2`. Drop it into `lilly-peak/keyboards/lily58.json` and rebuild the app to pick up keymap changes.

Regenerate locally after editing `keymap.c`:

```bash
python3 scripts/gen_keymap_json.py
```

The script (`scripts/gen_keymap_json.py`) parses the layer enum and each `LAYOUT()` call, maps QMK keycodes to display labels via `KEYCODE_MAP`, and writes the schema-valid JSON. When adding a new custom keycode, add an entry to `KEYCODE_MAP` in the script.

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
| `keymap.c` | Layer definitions, RGB matrix callbacks, encoder handler, OLED task, Raw HID handler |
| `config.h` | Hardware pin config, LED count (68 total, 34/side), OS detection tuning |
| `rules.mk` | Feature flags — enables OS_DETECTION, OLED, RGB_MATRIX, RAW_HID, LTO |
| `helpers.c/h` | Modifier-state utilities (`is_shift_pressed`, `is_alt_pressed`, `is_key_press`) |
| `effects/fire_effect.c` | Stochastic fire animation targeting LEDs 0–4 with a 6-color dark-red-to-yellow palette |

### Layers

`DEFAULT (0) → NAV (1) → FN (2) → GAME (3) → NUM (4) → SYM (5)`

`KC_NEXT_LAYER` (mapped to the right-side inner thumb key on all layers) cycles through layers in order, wrapping from SYM back to DEFAULT.

### Custom Keycodes

| Keycode | Behavior |
|---------|----------|
| `KC_NEXT_LAYER` | Cycles to the next layer (wraps at end) |
| `KC_ARROW_FUNC` | Types `=>` (fat arrow) |
| `KC_QUOTE_FUNC` | `'` normally, `"` with Shift, `` ` `` with Alt (RAlt) |

### RGB Theming

Layer-aware color schemes applied in `rgb_matrix_indicators_user`:

- **DEFAULT / GAME** — dark Mordor red-orange (`128, 17, 0`) overall; LEDs 0–3 on the master half glow warm yellow
- **GAME** — same base color but also runs `fire_effect_update()` on LEDs 0–4
- **NAV / NUM** — soft Shire green (`34, 139, 34`) overall; specific keys on the right (slave) half highlight in warm yellow to mark active positions

The fire effect (`effects/fire_effect.c`) randomly flickers LEDs 0–4 through the palette and mirrors each index to the slave half at offset `DRIVER_LED_TOTAL / 2` (i.e., LED `i` and LED `i + 34`).

### OLED Display

- **Left half (master)** — shows the active layer name
- **Right half (slave)** — shows the detected OS (`OS_LINUX`, `OS_WINDOWS`, `OS_MACOS`, etc.)
- Both halves show Num Lock / Caps Lock / Scroll Lock status

### Encoder

| Layer | Clockwise | Counter-clockwise |
|-------|-----------|-------------------|
| DEFAULT | Volume up | Volume down |
| NAV | Next virtual desktop (`Win+Tab`) | Previous virtual desktop (`Shift+Win+Tab`) |
| FN | New virtual desktop (`Win+D`) | Close current desktop (`Shift+Win+D`) |

### Raw HID — Lilly Peak Protocol

Communicates with the **Lilly Peak** desktop overlay app over a 32-byte Raw HID packet:

| Direction | Byte 0 | Byte 1 | Meaning |
|-----------|--------|--------|---------|
| KB → Host | `0x01` | `<layer>` | Active layer changed |
| Host → KB | `0x02` | — | Request current layer state |

`layer_state_set_user` fires on every layer change; `raw_hid_receive` handles the host poll request.

### Key Features

- **OS Detection** — debounced at 250ms, single-report mode (`OS_DETECTION_DEBOUNCE_250`, `OS_DETECTION_SINGLE_REPORT`); displayed on right OLED
- **Split sync** — `SPLIT_LAYER_STATE_ENABLE` propagates active layer to the right half over serial (`SOFT_SERIAL_PIN D2`) so the slave can render correct RGB
- **LTO** — enabled in `rules.mk` to reduce firmware size
- **Target MCU** — Pro Micro RP2040 (`CONVERT_TO=promicro_rp2040`)
