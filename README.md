# MabiPro Cooking Ruler

A standalone Windows x64 cooking ruler and searchable cookbook for classic Mabinogi and MabiPro. Align the transparent ruler with the game's cooking bar, choose a recipe or enter percentages manually, and stop at the cumulative markers as you add ingredients.

## Download and run

Get the Windows x64 executable from [Releases](https://github.com/ExtensionMuncher/MabiPro-Cooking/releases). No installer, PowerShell launcher, TouchDesigner, or additional runtime is required. Close the settings window to exit.

The executable is unsigned. The project is independent and is not affiliated with Nexon or the MabiPro team.

## Features

- Adjustable ruler width (230 px default, 50–2000 px supported).
- Decimal percentages, individual ingredient amounts and cumulative stop markers.
- Draggable, transparent, always-on-top overlay; click-through locking; one-pixel nudges, recentering and a show/hide checkbox.
- Searchable embedded cookbook of 258 research records, including variants: 241 have complete measurements.
- Search by recipe or ingredient, filter by method, Cooking rank and evidence, and optionally restrict to exact rank.
- Required rank, individual percentages, cumulative stops, source references and evidence status for every record.
- All complete presets load without confirmation popups; incomplete measurements cannot be loaded.

## How to use

1. Run the executable. Unlock the ruler and drag it to align the white 0% and 100% ticks with the cooking fill bar.
2. Adjust its width or use the one-pixel position buttons if needed. Place the rail at the lower edge of the fill bar to keep the labels below the Add buttons.
3. Select your Cooking rank and method, then search or select a recipe. The rank filter includes lower-rank recipes unless **Exact rank only** is checked.
4. Read the evidence badge and recipe notes, then click **Load selected recipe**. You can also enter percentages manually (the sum must be 100%).
5. Lock the overlay to make it click-through. Use the **Show measurement bar** checkbox to hide it without closing the cookbook.

Gold + labels show individual amounts; white labels show cumulative stops. For 47% / 40% / 13%, stop at 47%, 87%, and 100%.

## Recipe provenance

The [recipe database](data/recipes.json) is a research inventory, not an authoritative server export. It includes MabiPro community reports, classic recipe books and older guides, plus separately identified later-source candidates. Each record retains source links and verification metadata. Later recipes may not be available in MabiPro; a historical ratio not independently tested on the current server is not evidence that the dish is absent.

- **Green:** MabiPro player-reported ratio.
- **Amber:** Classic documented ratio, not independently tested on this server.
- **Red:** Less certain ratio or incomplete record; incomplete presets remain disabled.

No recipe is independently verified in the current game by this project.

## Privacy and implementation

Version 1.0 is offline: no networking, telemetry, game-process access, automated input, screen capture, or runtime filesystem writes. There is no auto-updater in this release. The cookbook is embedded at build time. It uses standard Windows DLLs only.

## Build and verification

Build from `src/` using Python 3, GCC and GNU binutils with AMD64 PE linker support. See [build instructions](src/BUILD.txt) and [verification results](VERIFICATION.txt).

The build is a genuine Windows PE32+ GUI executable, generated with GCC's Microsoft x64 ABI and COFF/PE linking, not MinGW/MSVC. It lacks Windows SEH unwind metadata. The executable has deterministic build output. Mock Win32 tests exercise the compiled machine code; actual Windows rendering, DPI/input behavior and live game compatibility remain unverified. No dedicated antivirus scan was performed.

See [release notes](RELEASE_NOTES.md) for v1.0.
