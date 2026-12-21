# MabiPro Cooking Ruler

A Windows x64 cooking ruler and searchable cookbook for classic Mabinogi and MabiPro.

## Getting started

Download the latest executable from [GitHub Releases](https://github.com/ExtensionMuncher/MabiPro-Cooking/releases). Extract it to a writable folder and run it.

1. Unlock and align the measurement bar with the game's cooking fill bar.
2. Adjust its width if needed (230 px by default).
3. Select a recipe or enter ingredient percentages manually. White labels show cumulative stops; gold labels show individual amounts.
4. Lock the ruler to enable click-through. Use **Show measurement bar** to hide or restore it.

## Cookbook

- 258 research records, including variants; 241 have complete measurements.
- Search by dish or ingredient, and filter by method, Cooking rank and evidence.
- Your rank includes lower-rank recipes unless **Exact rank only** is selected.
- Select a record and choose **Load selected recipe**; incomplete ratios cannot load.
- Green identifies player-reported ratios, amber classic documented ratios, and red less certain or incomplete records.

The cookbook is a research inventory, not a current MabiPro server export. See [the recipe database](data/recipes.json) for sources and evidence. Historical documentation does not establish current-server compatibility.

## Automatic updates

Starting with v1.1, the application checks the project's published GitHub Releases once on startup. **Check for updates** runs the check manually. If a newer compatible release is available, a prompt asks whether to update. Declining leaves the current installation untouched.

With approval, the updater downloads the versioned Windows x64 executable over HTTPS, validates its reported size, SHA-256 digest, embedded version and PE format, and stages it next to the running application. A helper waits for the original process to exit, replaces the executable and restarts it. The previous executable is retained as a `.previous-<process-id>` backup; if the new executable cannot be launched, the helper attempts to restore and restart the previous version.

The existing filename/location is preserved, regardless of its version suffix. Use a writable folder. If an update fails, the previous executable or its backup remains available; rename the backup to an EXE if manual recovery is needed.

The update check accesses the public GitHub repository; no account token or telemetry is collected. Cooking features remain usable offline.

## Publishing future releases

The updater recognizes published, non-prerelease tags matching the embedded version, for example `v1.2`. Attach the standalone EXE using the exact name `MabiProCooking_v1.2.exe` and publish the release. The GitHub release asset must report a SHA-256 digest. Drafts, prereleases, ZIP-only releases and mismatched or unverified assets are skipped. Keep the updater helper protocol and version marker compatible in future builds.

Update `APP_VERSION` in `src/update_model.h`, rebuild, test and attach the matching executable. v1.0 users must install v1.1 manually once.

## Build

See [build instructions](src/BUILD.txt).
