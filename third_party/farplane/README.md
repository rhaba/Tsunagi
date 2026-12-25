# FarplaneUI and the themed menus

A Tsunagi release has two parts from Spongeh's other repositories in it, loaded by the default `scripts\boot.txt`:

| Part | Where in Tsunagi | Licence |
|------|------------------|---------|
| FarplaneUI | `plugins\vanacore\FarplaneUI.dll`, `resources\farplaneui\` | MIT (`licenses/`, with the notices of what's in it) |
| ChadcoreMenu in FarplaneUI's themes, a modified copy of [ChadcoreMenu](https://github.com/ChadBrowick/Chadcore-Menus) by ChadBrowick, based on YunaUI by Yunas - https://github.com/YunasXI/yunaui | `addons\vanacore\chadcoremenu\` | GPL-3.0 (its `LICENSE`; `CHANGES.md` has what was changed) |

They aren't in this repository. `files.json` names one zip for each, its SHA-256, and the pre-release here that has them;
`tools/release.ps1` downloads them into `bin/` (or takes them from there) and stops if one isn't exactly that file.

For newer ones: `tools/pack_farplane.ps1` makes the zips in `build\farplane` and rewrites `files.json`. Put the zips on a new
pre-release with the tag it names, never over an old one, then commit `files.json`.
