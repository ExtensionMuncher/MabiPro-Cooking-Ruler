# MabiPro Cooking Ruler

A Windows x64 cooking ruler and searchable cookbook for classic Mabinogi and MabiPro.

## Getting started

Download the latest executable from [GitHub Releases](https://github.com/ExtensionMuncher/MabiPro-Cooking-Ruler/releases). Extract it to a writable folder and run it.

1. Unlock and align the measurement bar with the game's cooking fill bar.
2. Adjust its width if needed (230 px by default).
3. Select a recipe or enter ingredient percentages manually. White labels show cumulative stops; gold labels show individual amounts.
4. Lock the ruler to enable click-through. Use **Show measurement bar** to hide or restore it.

## Cookbook

- 258 research records, including variants; 241 have complete measurements.
- Search by dish, ingredient or stat (e.g. STR, intelligence), and filter by method, Cooking rank, recipe evidence and reported food effects.
- Your rank includes lower-rank recipes unless **Exact rank only** is selected.
- Select a record and choose **Load selected recipe**; incomplete ratios cannot load.
- Green identifies player-reported ratios, amber classic documented ratios, and red less certain or incomplete records.

The cookbook is a research inventory, not a current MabiPro server export. See [the recipe database](data/recipes.json) for sources and evidence. Historical documentation does not establish current-server compatibility.

## Food effects

Results show a compact effect summary; select a recipe for source-separated quality ranges, penalties, duration, satiety, body and gradual effects where documented. Use **Active food effects** for the loaded recipe; manually changed ratios are reference-only. The measurement bar remains unchanged.

Classic Taiwanese guide values are distinguished from later Japanese and Taiwanese references and MabiPro player reports. Food-effect filters include any reported source; a match is not a guarantee of current-server behavior. Unknown values are not zero. Gradual and body coefficients are not instant stat bonuses.

The repository has been renamed. If v1.1 cannot retrieve the update, download v1.2 manually once.
