#!/usr/bin/env python3
"""
Generate lily58.json (Lilly Peak keymap config) from keymap.c.

Usage:
    python3 scripts/gen_keymap_json.py [--keymap <path>] [--out <path>]

Defaults:
    --keymap  keyboards/splitkb/aurora/lily58/keymaps/Symphony/keymap.c
    --out     keyboards/lily58.json
"""

import re
import json
import argparse
from pathlib import Path

# ── Lily58 LAYOUT() position order ───────────────────────────────────────────
# The macro takes exactly 58 arguments in this sequence.
POSITIONS = [
    # Row 0 (6 left, 6 right)
    "L0,0", "L0,1", "L0,2", "L0,3", "L0,4", "L0,5",
    "R0,0", "R0,1", "R0,2", "R0,3", "R0,4", "R0,5",
    # Row 1
    "L1,0", "L1,1", "L1,2", "L1,3", "L1,4", "L1,5",
    "R1,0", "R1,1", "R1,2", "R1,3", "R1,4", "R1,5",
    # Row 2
    "L2,0", "L2,1", "L2,2", "L2,3", "L2,4", "L2,5",
    "R2,0", "R2,1", "R2,2", "R2,3", "R2,4", "R2,5",
    # Row 3 (6 left + LI + RI + 6 right)
    "L3,0", "L3,1", "L3,2", "L3,3", "L3,4", "L3,5",
    "LI", "RI",
    "R3,0", "R3,1", "R3,2", "R3,3", "R3,4", "R3,5",
    # Thumb cluster (4 left, 4 right)
    "LT,0", "LT,1", "LT,2", "LT,3",
    "RT,0", "RT,1", "RT,2", "RT,3",
]
assert len(POSITIONS) == 58, f"POSITIONS must have 58 entries, got {len(POSITIONS)}"

# ── Keycode → KeyDef lookup ───────────────────────────────────────────────────
# Keys are QMK keycode strings as they appear in keymap.c (post comment-strip).
# Values are dicts matching the lily58.json KeyDef schema:
#   label (required), sub, shifted, shiftedSub, type, tip (all optional)
# Valid type values: alpha, mod, fn, thumb, sym, num, rotary
KEYCODE_MAP: dict[str, dict] = {
    # ── Escape / grave ────────────────────────────────────────────────────────
    "QK_GESC": {"label": "`", "sub": "ESC", "shifted": "~", "type": "mod",
                "tip": "Escape (grave when shifted)"},

    # ── Numbers ───────────────────────────────────────────────────────────────
    "KC_1": {"label": "1", "shifted": "!", "type": "num"},
    "KC_2": {"label": "2", "shifted": "@", "type": "num"},
    "KC_3": {"label": "3", "shifted": "#", "type": "num"},
    "KC_4": {"label": "4", "shifted": "$", "type": "num"},
    "KC_5": {"label": "5", "shifted": "%", "type": "num"},
    "KC_6": {"label": "6", "shifted": "^", "type": "num"},
    "KC_7": {"label": "7", "shifted": "&", "type": "num"},
    "KC_8": {"label": "8", "shifted": "*", "type": "num"},
    "KC_9": {"label": "9", "shifted": "(", "type": "num"},
    "KC_0": {"label": "0", "shifted": ")", "type": "num"},

    # ── Letters ───────────────────────────────────────────────────────────────
    **{f"KC_{c}": {"label": c, "type": "alpha"} for c in "ABCDEFGHIJKLMNOPQRSTUVWXYZ"},

    # ── Modifiers / control keys ──────────────────────────────────────────────
    "KC_TAB":   {"label": "Tab",   "type": "mod"},
    "KC_LSFT":  {"label": "Shift", "type": "mod",   "tip": "Left Shift"},
    "KC_RSFT":  {"label": "Shift", "type": "mod",   "tip": "Right Shift"},
    "KC_LCTL":  {"label": "Ctrl",  "type": "mod",   "tip": "Left Control"},
    "KC_RCTL":  {"label": "Ctrl",  "type": "mod",   "tip": "Right Control"},
    "KC_LALT":  {"label": "Alt",   "type": "mod",   "tip": "Left Alt"},
    "KC_RALT":  {"label": "Alt",   "type": "mod",   "tip": "Right Alt"},
    "KC_LGUI":  {"label": "Gui",   "type": "mod",   "tip": "Left Gui"},
    "KC_RGUI":  {"label": "Gui",   "type": "mod",   "tip": "Right Gui"},
    "KC_ENT":   {"label": "Enter", "type": "thumb"},
    "KC_SPACE": {"label": "Spc",   "type": "thumb", "tip": "Space"},
    "KC_BSPC":  {"label": "Bsp",   "type": "mod",   "tip": "Backspace"},
    "KC_DEL":   {"label": "Del",   "type": "mod"},
    "KC_ESC":   {"label": "Esc",   "type": "mod"},

    # ── Symbols ───────────────────────────────────────────────────────────────
    "KC_MINS":          {"label": "-",  "shifted": "_",  "type": "sym"},
    "KC_MINUS":         {"label": "-",  "shifted": "_",  "type": "sym"},
    "KC_LBRC":          {"label": "[",  "shifted": "{",  "type": "sym"},
    "KC_LEFT_BRACKET":  {"label": "[",  "shifted": "{",  "type": "sym"},
    "KC_RBRC":          {"label": "]",  "shifted": "}",  "type": "sym"},
    "KC_RIGHT_BRACKET": {"label": "]",  "shifted": "}",  "type": "sym"},
    "KC_SCLN":          {"label": ";",  "shifted": ":",  "type": "sym"},
    "KC_SEMICOLON":     {"label": ";",  "shifted": ":",  "type": "sym"},
    "KC_QUOT":          {"label": "'",  "shifted": '"',  "type": "sym"},
    "KC_QUOTE":         {"label": "'",  "shifted": '"',  "type": "sym"},
    "KC_COMM":          {"label": ",",  "shifted": "<",  "type": "sym"},
    "KC_COMMA":         {"label": ",",  "shifted": "<",  "type": "sym"},
    "KC_DOT":           {"label": ".",  "shifted": ">",  "type": "sym"},
    "KC_SLASH":         {"label": "/",  "shifted": "?",  "type": "sym"},
    "KC_BACKSLASH":     {"label": "\\", "shifted": "|",  "type": "sym"},
    "KC_BSLASH":        {"label": "\\", "shifted": "|",  "type": "sym"},
    "KC_GRAVE":         {"label": "`",  "shifted": "~",  "type": "sym"},
    "KC_GRV":           {"label": "`",  "shifted": "~",  "type": "sym"},
    "KC_EQUAL":         {"label": "=",  "shifted": "+",  "type": "sym"},
    "KC_EQL":           {"label": "=",  "shifted": "+",  "type": "sym"},

    # ── Numpad ────────────────────────────────────────────────────────────────
    "KC_KP_ASTERISK":   {"label": "*",     "type": "sym"},
    "KC_KP_MINUS":      {"label": "-",     "type": "sym"},
    "KC_KP_PLUS":       {"label": "+",     "type": "sym"},
    "KC_KP_ENTER":      {"label": "Enter", "type": "thumb", "tip": "Keypad Enter"},
    "KC_KP_DOT":        {"label": ".",     "type": "sym"},

    # ── Navigation ────────────────────────────────────────────────────────────
    "KC_HOME":  {"label": "Home", "type": "mod"},
    "KC_END":   {"label": "End",  "type": "mod"},
    "KC_PGUP":  {"label": "PgUp", "type": "mod"},
    "KC_PGDN":  {"label": "PgDn", "type": "mod"},
    "KC_UP":    {"label": "↑",    "type": "alpha", "tip": "Up Arrow"},
    "KC_DOWN":  {"label": "↓",    "type": "alpha", "tip": "Down Arrow"},
    "KC_LEFT":  {"label": "←",    "type": "alpha", "tip": "Left Arrow"},
    "KC_RGHT":  {"label": "→",    "type": "alpha", "tip": "Right Arrow"},
    "KC_RIGHT": {"label": "→",    "type": "alpha", "tip": "Right Arrow"},

    # ── RGB matrix ────────────────────────────────────────────────────────────
    "RM_TOGG": {"label": "RGB",  "sub": "On",  "type": "fn", "tip": "RGB Matrix toggle"},
    "RM_NEXT": {"label": "Mode", "type": "fn", "tip": "Next RGB animation"},
    "RM_HUEU": {"label": "Hue+", "type": "fn"},
    "RM_HUED": {"label": "Hue-", "type": "fn"},
    "RM_SATU": {"label": "Sat+", "type": "fn"},
    "RM_SATD": {"label": "Sat-", "type": "fn"},
    "RM_VALU": {"label": "Val+", "type": "fn", "tip": "Brightness up"},
    "RM_VALD": {"label": "Val-", "type": "fn", "tip": "Brightness down"},
    "RM_SPDU": {"label": "Spd+", "type": "fn", "tip": "Animation speed up"},
    "RM_SPDD": {"label": "Spd-", "type": "fn", "tip": "Animation speed down"},

    # ── Shifted wrappers S(kc) ────────────────────────────────────────────────
    "S(KC_9)":     {"label": "(",  "type": "sym"},
    "S(KC_0)":     {"label": ")",  "type": "sym"},
    "S(KC_COMMA)": {"label": "<",  "type": "sym"},
    "S(KC_DOT)":   {"label": ">",  "type": "sym"},
    "S(KC_QUOTE)": {"label": '"',  "type": "sym"},

    # ── Layer momentary ───────────────────────────────────────────────────────
    "MO(_NAV)": {"label": "NAV", "type": "fn", "tip": "Hold for NAV layer"},
    "MO(_FN)":  {"label": "FN",  "type": "fn", "tip": "Hold for FN layer (RGB / brightness)"},
    "MO(_NUM)": {"label": "NUM", "type": "fn", "tip": "Hold for NUM layer"},
    "MO(_SYM)": {"label": "SYM", "type": "fn", "tip": "Hold for SYM layer"},

    # ── QMK special ───────────────────────────────────────────────────────────
    "EE_CLR":  {"label": "EE",   "sub": "Clr", "type": "fn", "tip": "Clear EEPROM"},
    "QK_BOOT": {"label": "Boot", "type": "fn", "tip": "Enter bootloader"},
    "KC_NO":   {"label": "",     "type": "alpha"},
    "KC_TRNS": {"label": "",     "type": "alpha"},

    # ── Function keys ─────────────────────────────────────────────────────────
    "KC_F1":  {"label": "F1",  "type": "fn"},
    "KC_F2":  {"label": "F2",  "type": "fn"},
    "KC_F3":  {"label": "F3",  "type": "fn"},
    "KC_F4":  {"label": "F4",  "type": "fn"},
    "KC_F5":  {"label": "F5",  "type": "fn"},
    "KC_F6":  {"label": "F6",  "type": "fn"},
    "KC_F7":  {"label": "F7",  "type": "fn"},
    "KC_F8":  {"label": "F8",  "type": "fn"},
    "KC_F9":  {"label": "F9",  "type": "fn"},
    "KC_F10": {"label": "F10", "type": "fn"},
    "KC_F11": {"label": "F11", "type": "fn"},
    "KC_F12": {"label": "F12", "type": "fn"},

    # ── Media / utility ───────────────────────────────────────────────────────
    "KC_MPRV": {"label": "Prev", "type": "fn", "tip": "Previous track"},
    "KC_MPLY": {"label": "Play", "type": "fn", "tip": "Play / Pause"},
    "KC_MNXT": {"label": "Next", "type": "fn", "tip": "Next track"},
    "KC_MUTE": {"label": "Mute", "type": "fn"},
    "KC_PSCR": {"label": "PScr", "type": "fn", "tip": "Print Screen"},

    # ── Layer navigation ──────────────────────────────────────────────────────
    "TO(_LNAV)":    {"label": "Menu",  "type": "fn",  "tip": "Open layer menu"},
    "TO(_DEFAULT)": {"label": "Home",  "type": "fn",  "tip": "Return to DEFAULT layer"},
    "TO(_FN)":      {"label": "FN",    "type": "fn",  "tip": "Swap to FN layer"},
    "TO(_GAME)":    {"label": "Game",  "type": "fn",  "tip": "Swap to GAME layer"},
    "TO(_NAV)":     {"label": "NAV",   "type": "fn",  "tip": "Swap to NAV layer"},
    "TO(_NUM)":     {"label": "NUM",   "type": "fn",  "tip": "Swap to NUM layer"},
    "TO(_SYM)":     {"label": "SYM",   "type": "fn",  "tip": "Swap to SYM layer"},
    "TG(_GAME)":    {"label": "Game",  "type": "fn",  "tip": "Toggle GAME layer"},

    # ── Custom Symphony keycodes ──────────────────────────────────────────────
    "KC_ARROW_FUNC": {"label": "=>",    "type": "fn",
                      "tip": "Custom: tap '=' then '>'"},
    "KC_QUOTE_FUNC": {"label": "'",     "sub": "?", "shifted": '"', "type": "fn",
                      "tip": "Quote (Shift=\", Alt=`)"},
}


# ── Parsing helpers ───────────────────────────────────────────────────────────

def strip_c_comments(src: str) -> str:
    src = re.sub(r"/\*.*?\*/", "", src, flags=re.DOTALL)
    src = re.sub(r"//[^\n]*", "", src)
    return src


def extract_layer_enums(src: str) -> list[tuple[int, str]]:
    """
    Parse `enum layers { _DEFAULT, _NAV, ..., _LAYERS }` and return
    [(0, '_DEFAULT'), (1, '_NAV'), ...] excluding the sentinel.
    """
    m = re.search(r"enum\s+layers\s*\{([^}]+)\}", src)
    if not m:
        raise ValueError("Could not find 'enum layers { ... }' in keymap.c")
    entries = [e.strip() for e in m.group(1).split(",") if e.strip()]
    result = []
    for i, name in enumerate(entries):
        if not name or name == "_LAYERS":
            continue
        result.append((i, name))
    return result


def extract_layout_body(src: str, layer_enum: str) -> str:
    """Return the raw text inside LAYOUT(...) for the given layer enum."""
    pattern = rf"\[{re.escape(layer_enum)}\]\s*=\s*LAYOUT\s*\("
    m = re.search(pattern, src)
    if not m:
        raise ValueError(f"Could not find LAYOUT for layer {layer_enum!r}")

    # Walk forward to find the matching closing paren.
    start = m.end() - 1  # position of opening '('
    depth = 0
    for i, ch in enumerate(src[start:], start):
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                return src[start + 1 : i]
    raise ValueError(f"Unmatched parentheses in LAYOUT for {layer_enum!r}")


def tokenize(body: str) -> list[str]:
    """Split comma-separated tokens while respecting nested parentheses."""
    tokens: list[str] = []
    depth = 0
    current: list[str] = []
    for ch in body:
        if ch == "(":
            depth += 1
            current.append(ch)
        elif ch == ")":
            depth -= 1
            current.append(ch)
        elif ch == "," and depth == 0:
            tok = "".join(current).strip()
            if tok:
                tokens.append(tok)
            current = []
        else:
            current.append(ch)
    tok = "".join(current).strip()
    if tok:
        tokens.append(tok)
    return tokens


# ── KeyDef builder ────────────────────────────────────────────────────────────

def keydef(token: str) -> dict:
    if token not in KEYCODE_MAP:
        print(f"  WARNING: unknown keycode {token!r} — using placeholder label")
        return {"label": token, "type": "alpha"}
    d = dict(KEYCODE_MAP[token])
    # Remove None values so optional fields are absent rather than null.
    return {k: v for k, v in d.items() if v is not None}


# ── Main generator ────────────────────────────────────────────────────────────

def generate(keymap_path: Path, out_path: Path) -> None:
    src = keymap_path.read_text(encoding="utf-8")
    src = strip_c_comments(src)

    layer_enums = extract_layer_enums(src)
    print(f"Found layers: {[name for _, name in layer_enums]}")

    layers = []
    for idx, enum_name in layer_enums:
        body = extract_layout_body(src, enum_name)
        tokens = tokenize(body)
        if len(tokens) != 58:
            raise ValueError(
                f"Layer {enum_name}: expected 58 tokens, got {len(tokens)}.\n"
                f"Tokens: {tokens}"
            )

        keys = {pos: keydef(tok) for pos, tok in zip(POSITIONS, tokens)}
        display_name = enum_name.lstrip("_")
        layers.append({"index": idx, "name": display_name, "keys": keys})
        print(f"  [{idx}] {display_name}: {len(keys)} keys")

    keymap = {
        "id": "lily58",
        "name": "Lily58 Symphony",
        "layout": "lily58_default",
        "layers": layers,
    }

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(
        json.dumps(keymap, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )
    print(f"Written -> {out_path}")


# ── CLI ───────────────────────────────────────────────────────────────────────

def main() -> None:
    repo_root = Path(__file__).parent.parent
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument(
        "--keymap",
        type=Path,
        default=repo_root / "keyboards/splitkb/aurora/lily58/keymaps/Symphony/keymap.c",
        help="Path to keymap.c",
    )
    parser.add_argument(
        "--out",
        type=Path,
        default=repo_root / "keyboards/lily58.json",
        help="Output path for lily58.json",
    )
    args = parser.parse_args()
    generate(args.keymap, args.out)


if __name__ == "__main__":
    main()
