# Original Xbox title IDs

`cxbe -TITLEID:` takes eight hexadecimal digits with an optional `0x` prefix.
It rejects `00000000` and any match in the two catalogs. If both catalogs
contain an ID, the diagnostic reports the official title. The old `cxbe`
default, `FFFF0002`, is in the homebrew catalog because it has been shared
across nxdk builds.

- [Official title IDs](official-title-ids.inc) include known retail games,
  demos, prerelease builds and Xbox system titles from the source snapshots below.
- [Homebrew title IDs](homebrew-title-ids.inc) come from published XBE
  certificates for homebrew games, ports, emulators, dashboards and tools.

Keep each catalog sorted by ID, with one entry per ID in uppercase hex.
When adding an ID, cite the public release or the source build definition
that establishes it. Both catalogs are included in the host converter, so
packaging uses the same checks offline across platforms. Homebrew has no
exhaustive public registry. Additional releases can use IDs outside these
snapshots, so a successful build does not establish global uniqueness.

## Official source snapshots

The catalog is the union of the original Xbox IDs from these snapshots.
Regional and version duplicates are collapsed by ID.

- [MobCat's Original Xbox Title ID Database](https://github.com/MobCat/MobCats-original-xbox-game-list/blob/3095f13e170377bf5d8e00ee7b16992f68ccac23/MobCatsOGXboxTitleIDs.db),
  using the `Title_ID` column.
- [xemu Xbox Database](https://github.com/xemu-project/xdb/tree/d83d221eb2eea51a6d1d8b60cccff70f1056e6a4/titles),
  using each title's two publisher bytes and 16-bit title number.
- [Repackinator title catalog](https://github.com/Team-Resurgent/Repackinator/blob/b65f771b274c75ae862639ecb9b929a2649cd434/Repackinator.Core/Resources/RepackList.json),
  using the `Title ID` field from the main and alternate lists.
- [Xbox Original GameList](https://github.com/jeltaqq/Xbox-Original-GameList/blob/554f57fdfbe576528beb994409c4246dcc905375/Xbox%20Original%20GameList.tsv),
  using the `Title ID (Hex)` column.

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
- [nxdk](https://github.com/XboxDev/nxdk/blob/master/tools/cxbe/Xbe.cpp),
  for the original shared `cxbe` default.
