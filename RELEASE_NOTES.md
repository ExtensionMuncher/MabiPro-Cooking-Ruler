# MabiPro Cooking Ruler v1.0

First public repository release of the standalone classic Mabinogi/MabiPro cooking utility.

## Features

- Compact cumulative measurement ruler with mandatory adjustable percentage labels and decimal input.
- Draggable transparent topmost overlay with click-through locking, 230 px default width, one-pixel positioning and independent visibility toggle.
- Themed Windows interface and embedded cookbook of 258 research records.
- Rank-aware filtering (known lower ranks included by default; optional exact minimum rank), recipe/ingredient keyword search, method/evidence filters, reset and manual Apply filters.
- Stable recipe identities, automatic filter-state synchronization and delayed-selection handling.
- Nonmodal color-coded evidence labels instead of confirmation dialogs. All 241 complete presets load directly; 17 incomplete records remain blocked.

## Installation

Download the standalone Windows x64 EXE or the ZIP containing the executable, source, cookbook database and verification. No installer is required.

## Verification and limitations

- 3,380 exact/unlocked filter combinations tested against the expected recipe identities.
- All 241 complete presets load; all 17 incomplete presets remain blocked; no confirmation dialogs during preset loading.
- Decimal/cumulative marker calculations, resize, click-through flag, nudge, drag and visibility passed compiled-machine-code/mock Win32 tests.
- Reproducible AMD64 PE32+ GUI build and archive integrity verified.
- Native Windows rendering, real click-through behavior, MabiPro live compatibility and current-server recipe ratios have not been independently tested. No dedicated antivirus scan.
- No network access or updater in v1.0; an optional update checker is a future change.

## Asset checksums (SHA-256)

- `MabiProCooking_v1.0.exe`: `481e5fc4771de5be6ef2c13a56a738cb0a276a4367a1f8263fe87c5aab15d04f`
- `MabiProCooking_v1.0_Windows_x64.zip`: `b497960aa81bd7b23393717aec854489e07892b1b9971f1a77777d38ca0c8f0b`
