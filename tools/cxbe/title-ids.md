# Original Xbox title IDs

`cxbe` uses the legacy NXDK ID `0xFFFF0002` when `-TITLEID:` is omitted.
The bundled Make samples and packaging tests share that default.
An explicit `-TITLEID:` takes eight hexadecimal digits with an optional `0x` prefix.
Zero is reserved. To reuse a known ID, pass an exact recorded title name with
`-TITLE:`. This lets a new version of the same title keep its save directory.
For a mismatched name, the error shows a recorded title and its category.
When an ID appears in both categories, the error names an official title first.

The [title dictionary](title-ids.inc) maps each ID to one or more names, each
classified as official or homebrew. Its official entries include retail
games, demos, prerelease builds and Xbox system titles. Homebrew entries
come from published executables, project build definitions, and the bundled
XBDK samples and tests. The host converter bundles the dictionary for offline
builds. Uncataloged homebrew can still collide.

## Adding a title ID

If your project has its own title ID, please submit a pull request to add the
ID and exact XBE title to the dictionary. Cite a public release or build
definition that confirms the ID and title. Keep the dictionary sorted by ID
in uppercase hexadecimal. Add any additional names to the existing entry
and put official names first.

## Official source snapshots

The official entries are the union of these snapshots. Alternate names
from regions and releases are grouped under their shared ID.

- [MobCat's Original Xbox Title ID Database](https://github.com/MobCat/MobCats-original-xbox-game-list/blob/3095f13e170377bf5d8e00ee7b16992f68ccac23/MobCatsOGXboxTitleIDs.db),
  using `Title_ID`, `Title_Name` and `Full_Name`.
- [xemu Xbox Database](https://github.com/xemu-project/xdb/tree/d83d221eb2eea51a6d1d8b60cccff70f1056e6a4/titles),
  using the publisher bytes and title number, with names from `info.json`.
- [Repackinator title catalog](https://github.com/Team-Resurgent/Repackinator/blob/b65f771b274c75ae862639ecb9b929a2649cd434/Repackinator.Core/Resources/RepackList.json),
  using `Title ID` and `Title Name` from the main and alternate lists, with
  `XBE Title` as the fallback name.
- [Xbox Original GameList](https://github.com/jeltaqq/Xbox-Original-GameList/blob/554f57fdfbe576528beb994409c4246dcc905375/Xbox%20Original%20GameList.tsv),
  using `Title ID (Hex)` and the listed title names.

## Homebrew source snapshots

- [XBMC4Gamers URLDownloader](https://www.xbmc4gamers.co.uk/xbox/urldownloader/),
  checked on 2026-12-04. The scan covered the ZIP releases in Applications,
  Dashboards, Emulators and Homebrew. Microsoft Dashboard is an official title.
- [XBMC-Emustation](https://github.com/Rocky5/XBMC-Emustation/tree/7d8606abe6d5dbc9415f6b2f326b578ddcfdfa5a/Mod%20Files)
  and [XBMC4Gamers](https://github.com/Rocky5/XBMC4Gamers/tree/f99d9de56e861adc1c1eaec77f4bbb076b110e95/Mod%20Files)
  distributed executables.
- [Xbox Softmodding Tool](https://github.com/Rocky5/Xbox-Softmodding-Tool/tree/53203aa1c1272468c9374f260233f92557c9f324),
  using the shipped UnleashX, Enigmah-X, NKPatcher Settings and UIX Lite executables.
- [Repackinator](https://github.com/Team-Resurgent/Repackinator/tree/b65f771b274c75ae862639ecb9b929a2649cd434/Repackinator.Core/Resources),
  using the Hermes executables.
- [Sunshine-client](https://github.com/SunshineStream/Sunshine-client),
  using `53554E53` for the `Sunshine` and `Sunshine Demo` Xbox builds.
- [nxdk](https://github.com/XboxDev/nxdk/blob/master/tools/cxbe/Xbe.cpp),
  for the original shared `cxbe` default.
