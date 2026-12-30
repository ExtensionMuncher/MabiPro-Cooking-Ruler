# MabiPro Cooking Ruler

A Windows x64 cooking ruler and searchable cookbook for classic Mabinogi and MabiPro.

## Getting started

Download the latest executable from [Releases](https://github.com/ExtensionMuncher/MabiPro-Cooking-Ruler/releases), place it in a writable folder and run it.

1. Unlock and align the ruler with the game's cooking fill bar.
2. Adjust its width if needed (230 px by default).
3. Select a recipe or enter percentages manually. White labels show cumulative stops; gold labels show individual ingredient amounts.
4. Lock the ruler to enable click-through. Use **Show measurement bar** to hide or restore it.

## Cookbook

- 216 dishes and 357 recipe records, including variants; 340 have complete measurements.
- Search by dish, ingredient or stat, and filter by cooking method, rank, evidence and food effects.
- Your cooking rank includes lower ranks unless **Exact rank only** is selected.
- Select a dish and choose its measurement variant, then select **Load selected recipe**.
- **Recipe**, **Effects** and **Sources** share the same proportional-font presentation and section hierarchy. **Recipe** shows the ingredients and cumulative stops in aligned columns. **Effects** is the only view showing stat values; it uses proportional text, color-coded signed values, aligned quality columns and separated source sections. It also shows satiety, gradual effects, body changes and duration context. **Sources** contains the detailed provenance.
- **Active food effects** opens the loaded recipe's effects. If you manually edit the percentages, the reported effects remain reference values only.
- Light mode is the first-run default; switch to dark mode in the header. Your theme choice is remembered on startup. Drag the bottom window edge to expand the cookbook.

Historical recipes and later references are labeled distinctly from MabiPro player reports. Unknown values are not zero, and historical retail evidence is not current-server verification. Incomplete ratios cannot be loaded. The cookbook retains uncertain records and variations for reference, without interrupting cooking with confirmation dialogs.

The [recipe database](data/recipes.json) includes the original 258 IDs, historical source details and source-specific observations. No universal buff duration is assumed.

## Updates

The updater checks the current repository's releases. Version 1.1 users who downloaded before the repository rename must update manually once.

## Build from source

See [BUILD.txt](src/BUILD.txt) for the offline Windows x64 build and regression commands.
