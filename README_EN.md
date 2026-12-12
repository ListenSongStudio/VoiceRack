# Voice Rack

A standard 64-bit VST3 plugin container usable in any VST3 host — Reaper, Studio One, Cubase, Audcore, Elgato Wave Link, etc. One instance = one effect chain: serial insert plugins, parallel send plugins, and a bus plugin at the end.

It was originally conceived for Elgato Wave Link, which cannot open multiple effect tracks like other hosts; the container packs a full chaining setup into a single slot. Wave Link has supported VST3 since 3.0, but the plugin has no host-specific dependency.

- Version: `0.20` (VST3, Windows x64) — see `VERSION.md` for the versioning rule and changelog, `更新日志.md` for update summary
- License: **AGPLv3** (see `LICENSE`)

---

## Download & Installation

### Download

Download `VoiceRack-0.18-Win64.zip` (3.12 MB) from the [Releases](https://github.com/ListenSongStudio/VoiceRack/releases) page of this repository.

### One-click install (recommended)

1. Extract the downloaded zip
2. Double-click **`install.bat`**
3. Click **"Yes"** when the permission prompt appears
4. "Installation complete!" means success
5. **Fully quit and reopen your host**, then search for **Voice Rack** in the plugin list

The script installs the plugin to the system VST3 folder, `C:\Program Files\Common Files\VST3\`, so there is no need to locate or copy files manually.

> If the host has not loaded the plugin (not used in the current project), an overwrite takes effect after rescanning plugins in the host. If the host is using the plugin, its file is locked and you must fully quit the host before overwriting. Some hosts only refresh their cache without re-reading the plugin file; those hosts still require a restart.

### Manual install

If you prefer not to run the script, copy manually:

```
Copy the entire "Voice Rack.vst3" folder
  to  C:\Program Files\Common Files\VST3\
```

Three points to note:

- Copy the **entire folder**, not the `.vst3` file inside it
- `VoiceRackScanner.exe` inside the folder **must be copied too** — it is a separate child process used by the plugin menu to scan third-party plugins; without it the menu cannot discover new plugins
- If the host is using the plugin, quit it fully before overwriting; otherwise a rescan is enough

### Uninstall

Delete the `C:\Program Files\Common Files\VST3\Voice Rack.vst3` folder.

### System requirements

- 64-bit Windows
- Any 64-bit host with VST3 support; Wave Link 3.0 or later

---

## Signal Flow

```
Mic input
  → Insert chain (serial, 5 slots by default, unlimited)
  → Single tap at the end of the insert chain
       ├─ dry (0 dB, pass-through branch after the insert chain)
       └─ each send slot (send level −∞…0 dB, plugins expected to be 100% wet)
  → Sum
  → Bus chain (1 slot by default, e.g. for a limiter)
  → Host output
```

- The container itself adds zero latency; reported latency = `max(sum of insert-chain latency, each send branch latency)`, with shorter branches padded internally for alignment
- No parameter automation forwarding; slot toggles and send levels are stored as internal state only
- Host bypass of the plugin = the whole chain goes silent; re-enabling restores it fully

## Interface

- Three zones: Insert · INSERT / Send · SEND / Bus · BUS, each scrolling independently
- Default empty slots 5 / 2 / 1; unlimited slots in every zone
- Slot row buttons: `×` delete → tune → `›` replace
- Tuning opens a separate floating window with the sub-plugin's native UI (the host cannot see plugins inside the container and cannot open them on its behalf)
- Zone-header drag: two dividers adjust the height ratio of adjacent zones, total height unchanged
- Zone-header shape: the main window frame is square-cornered, inner controls keep rounded corners
- Eight-direction resize: minimum 220×280, maximum width 360
- Title bar: logo + `Voice Rack-<version>` + "Contact author"
- Second row: preset dropdown (the whole row is a single control)
- IN / OUT meters at the bottom of the container show the signal the container receives and sends out

## Presets

A preset stores the entire effect chain (plugins and parameters in every slot) in a single file, for saving different tuning setups or sharing with others.

- **Save**: click the preset dropdown on the second row → "Save preset…" → enter a name (default "My Chain") → saved as a `.vrp` file
- **Load**: click a saved preset name in the dropdown to load the whole chain; presets only store the chain and do not change the current window size
- **Import**: click "Import preset…" → select a `.vrp` file someone sent you → added to the local preset list; duplicate names get an automatic suffix (e.g. `My Chain (2)`)
- **Delete**: click "Delete current preset" to delete the one shown in the dropdown directly, with no second confirmation; the effect chain itself is unaffected
- **Storage**: `%APPDATA%\VoiceRack\Presets\`, format `*.vrp` (Voice Rack preset). You can copy `.vrp` files from this folder to others, who load them via "Import preset…"
- **Direct copy**: you can also drop a `.vrp` file into the Presets folder above and it will appear in the preset dropdown on next open — no import or host restart needed. Note that a file with the same name as an existing preset overwrites it; "Import preset…" adds a suffix instead to avoid overwriting

## Third-party Plugin Compatibility

- No manual scanning on first use: the first time you load a plugin into a slot, the container scans the system VST3 folder in the background while the interface stays usable; a progress window shows the name of the plugin currently being scanned and its progress, closes when done, and then opens the plugin menu automatically. Once cached, the menu opens instantly.
- If your plugins live in a non-standard folder, open the plugin menu and use "Scan folders…" to add or remove custom VST3 folders; each change triggers an automatic rescan.
- To scan only your own plugin folders, tick "Custom folders only" in the same submenu. The container then skips the default system VST3 folders and scans only the folders you added. At least one custom folder is required before enabling it; turning it off restores system-folder scanning. Either change triggers an automatic rescan. The Waves enumeration entry is hidden in this mode.
- Scanning runs one plugin at a time in separate child processes; the result is cached as a plugin list, so opening the menu only reads the names in that list and does not load the third-party plugin modules — hence the instant open.
- If a single plugin fails to scan (crashes or times out), only that plugin is affected and it is listed under "View N plugins that could not be scanned" at the bottom of the plugin menu. This is **not a permanent blacklist**: click "Rescan VST3 list…" to retry all plugins; once the plugin is fixed or reinstalled, a rescan makes it available again.
- **Waves**: `WaveShell1-VST3*.vst3` is only a shell; the actual plugins live in a separate Waves plugin folder and only enumerate when they see a real host context. On first use or after a Waves upgrade, "Scan Waves plugins…" appears at the bottom of the plugin menu — click it once to enumerate. The entry hides itself once the result is cached; the enumerated plugins load normally.

## Known Limitations

- Sub-plugin parameters are not exposed to host automation
- No negative latency compensation: latency from sub-plugins is inherited as-is by the whole chain

## Concurrency Safety

While the audio thread renders, all row additions, removals, reordering, toggling, and plugin load/unload happen inside `renderLock`, so a plugin is never destroyed mid-render. The `8h` regression test renders continuously (15360 blocks) while repeatedly reordering, toggling, deleting, and reinstalling rows, asserting that audio never stops and slots end up usable.

---

## Building from Source

Requires MSVC 2022 BuildTools (14.44.35207), Windows SDK 10.0.26100.0, CMake ≥ 3.24, and Ninja. JUCE 8.0.8 is vendored in `vendor/JUCE` — no network access needed.

```bash
# Debug
./build.sh Debug

# Package (Release): --bump is required; the script bumps the version before building
./build.sh Release --bump
```

The single source of truth for the version is `project(VoiceRack VERSION x.y)` in `CMakeLists.txt`; the title bar reads it from a macro. See `VERSION.md` for the rule and a per-change log.

Output:

```
build-release/VoiceRack_artefacts/Release/VST3/Voice Rack.vst3
```

`VoiceRackScanner.exe` is copied into the VST3 bundle automatically. It is a **standalone plugin scanning process**: each plugin runs in its own child process, so a plugin that crashes or hangs affects only itself and cannot bring down the host.

## Tests

```bash
./build-release/VoiceRackTests_artefacts/Release/VoiceRackTests.exe
```

Coverage: bit-exact passthrough of an empty container, default slots in three zones, serial gain, toggling, reordering, delete semantics, dry/wet summing, −∞ send level, three-zone state serialization, old-project completion, real VST3 loading and state restore, and mono-host compatibility (Wave Link's mic input is mono; the container upmixes to stereo internally and folds back).

Offscreen UI screenshots (no host needed):

```bash
VoiceRackTests.exe --snapshot out.png           # empty UI by default
VoiceRackTests.exe --snapshot out.png filled    # insert zone populated
VoiceRackTests.exe --snapshot out.png sends     # all three zones populated
VoiceRackTests.exe --snapshot out.png contact   # contact-author card
```

## Third-party

See `THIRD-PARTY.md`.
