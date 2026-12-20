# LisM: AURA only on Bluetooth profile 2

This firmware routes each changed key or encoder step by the **actual selected
output endpoint**: BLE profile **2** uses the AURA binding; USB and BLE profiles
0, 1, 3, and 4 use the original Mac binding. Profile 2 is the third slot (0/1/2).
There is no separate AURA toggle, saved layer, mode timer, or startup listener.

The unchanged Mac branch is the first binding of each `lism,behavior-host`
node in `config/lism-aura.dtsi`. The keymap keeps its existing eight layers,
combos, tapping timings, mouse behavior, number/symbol positions, and macros.
Tests compare all 320 key bindings with the pre-AURA baseline and also protect
the original macros/combos and all Mac encoder directions.

## Everyday operation on BLE:2

| Operation | Sent action |
| --- | --- |
| Kana thumb tap / hold | Ctrl+Space (English/Japanese candidate) / Ctrl |
| English thumb tap / hold | Existing LANG2 (Android EISU) / Shift |
| Bottom-right tap / hold | Alt+D (user verified voice typing) / Ctrl |
| Middle button (right of the trackball) | Shift+Enter (usually a line break, app dependent) |
| Paste thumb | Ctrl+V; hold remains Ctrl |
| Encoder alone | Existing vertical scroll |
| Hold Enter + encoder | Brightness down/up |
| Hold Space+Enter + encoder | Existing volume down/up, higher priority |
| Hold V + encoder | Alt held + Shift+Tab/Tab (app cycling) |

Command-thumb positions send Ctrl on AURA, retaining the same finger positions
for copying, pasting, undo, find, and browser shortcuts. This does not implement
a universal translation of every Mac navigation chord: e.g. physical Ctrl+arrow
still has Android's semantics. The Enter shortcut layer includes Shift+End for
selection to line end.

## Enter shortcut layer on BLE:2

| Key | Action |
| --- | --- |
| Q | Meta: app launcher |
| W | Consumer Assistant usage 0x01CB: invoke the configured assistant |
| E | Meta+R: recenter (user-reported AURA shortcut; device test pending) |
| R | Reserved for Quick Settings; silent until its XR shortcut is verified |
| T | Meta+/: shortcut helper |
| S | Meta+I: open the Settings app (Android standard; AURA device test pending) |
| D | Meta+Tab: recent-app overview candidate (same position as Mac F3) |
| G | Meta+Ctrl+S: Android screenshot shortcut candidate |
| Z | Consumer AC Back |
| A / J / L | Forward / back / forward in browser (Alt+arrows) |
| Y / U / I / O | Close tab / previous tab / reload / next tab |
| K / M / comma / period | Find / undo / select all / select to line end |
| V / B | Play-pause / mute |
| F / H / N / second lower-left key | Silent: former Mac-only actions not assigned on AURA |
| Other keys | Existing bindings and positions |

Voice typing inserts text into the focused input; the assistant key starts an
AI interaction. They are deliberately separate. The assistant key does not
hardcode Gemini or ChatGPT. Which app opens is an Android-side setting and must
be checked on the actual AURA. Standard Android keys above remain subject to
the AURA firmware's handling.

The user has verified that Enter+W opens ChatGPT with ChatGPT selected as the
device's default assistant. Enter+S sends the standard Android Meta+I Settings
shortcut; its implementation is documented in AOSP
`services/core/java/com/android/server/input/InputGestureManager.java` and
`services/core/java/com/android/server/policy/PhoneWindowManager.java`.
This adds the Settings app separately from the still-reserved Quick Settings key.
The user found Search/Meta+R for recenter in the AURA shortcut list. Enter+E
now sends this chord; test the recenter action on AURA after flashing.
Tidy Up, Quick Settings, and lens tint are not implemented until their
actual AURA commands are identified. Hold Enter + encoder changes display
brightness, not lens tint. Hold Space + encoder retains its original binding.

The XREAL manual describes separate spatial and normal F-key modes. It does not
publish the HID output for its spatial F6/F7 keys. Recenter uses the separately
identified Meta+R chord instead of ordinary F6. Quick Settings remains silent.
Define `LISM_AURA_RECENTER_BINDING` and/or `LISM_AURA_QUICK_SETTINGS_BINDING`
before the `lism-aura.dtsi` include to override their bindings. No change to the
host router or Mac branch is required.

## Reconnect and power cycle

The router checks `zmk_endpoints_selected()` on **every press**, including the
first input after boot, reconnection, sleep, or an output switch. USB fallback
therefore uses Mac bindings even while BLE profile 2 remains selected. If USB
is only charging and the actual output is BLE:2, AURA bindings apply.

For release, the router remembers the branch that handled that press; it never
releases the opposite branch because a host changed while a key was held.
It also correctly handles transparent Mac bindings, virtual encoder positions,
and simultaneous presses from different positions.

ZMK's existing pairing/profile persistence is unchanged. On a power cycle it
restores the **last saved** profile. Upstream v0.3.0 normally waits 60 seconds to
save profile changes: powering off immediately after changing slots can restore
the previously saved slot. Selecting slot 2 again applies AURA bindings
immediately. There is no independent mode that can get out of sync with it.

Do not clear pairings or flash settings_reset for this change. BLE:2 is a slot
rule, not OS detection; another device paired into slot 2 also receives the AURA
bindings. Keep AURA paired in slot 2.

## Build, install, and validate

`python3 -m unittest discover -s tests -v` compiles and exercises the production
C routing code, then checks Mac invariance. GitHub Actions runs this before
the existing five firmware builds.

For the usual right-central trackball setup use
`lism_right_central_trackball.uf2`. This changes only central-side behavior;
the current left peripheral does not need an update. Studio builds are also
built, but previously saved Studio keymap overrides can override compiled
bindings; the normal non-Studio trackball image is the baseline for validation.

Hardware checks still required after flashing: voice typing, English/Japanese,
Shift+Enter in each main app, brightness vs volume, app list vs cycling,
assistant launch, screenshot, disconnect/reconnect, sleep, cold boot, other
Bluetooth slots, USB fallback, click combos, and trackball drag/scroll.
E/R are explicit unresolved functions, not working shortcuts.

References: [ZMK Bluetooth](https://zmk.dev/docs/keymaps/behaviors/bluetooth),
[output selection](https://zmk.dev/docs/keymaps/behaviors/outputs),
[XREAL keyboard functions](https://tutorials.xreal.com/docs/accessories/keyboard/shortcuts-compatibility/),
[Android assistant HID mapping](https://android.googlesource.com/platform/frameworks/base/+/android-14.0.0_r1/data/keyboards/Generic.kl).
