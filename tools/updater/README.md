# Updater (1.1 and later)

After 1.0, fixes ship as small update files instead of a whole new download, like the original game's `.upd`
patches and `GHGMultiUpdate.exe`. Players get two files per update:

- `Gearhead-Garage-Overhauled-Update-<ver>-Windows.exe`
- `Gearhead-Garage-Overhauled-Update-<ver>-Linux.sh`

They put the file in (or beside) the game folder and open it. A small window shows the patch notes, an UPDATE
button, a progress bar and plays a quiet tune (MUSIC ON/OFF, remembered). When it's done the button turns into
PLAY. If the game is already up to date the button offers UNDO UPDATE (asks twice). Without a display it falls
back to text mode; `--apply`, `--undo`, `--info`, `--dir <game>` work on the command line too.

## What it does

1. Finds the game: the folder the update file sits in, its parent, or a sub folder one level down; FIND GAME
   opens a folder picker. The game is any folder with `VERSION.txt`.
2. Checks the version: `VERSION.txt` must say one of the versions the patch is for (`version 1.0`).
3. Backs up every file it will replace or remove into `backups/update-<from>-to-<to>/files/` and lists what to
   undo in `undo.json`; a log goes to `update.log` there.
4. Unpacks each changed file, checks its sha256, writes it as `<name>.ghp-new` and renames it over the old one.
   Linux programs get their run permission back.
5. Removes files the new version no longer has.
6. Writes the new `VERSION.txt` last, so a half-done update never claims the new version.

Any failure (game still running on Windows, disk full, a damaged download) puts every file back from the backup
and says "Nothing was changed". `userdata/` (saves, settings) and `backups/` are never touched.

## Making an update

```sh
# once per release, keep the list (1.0's is in gearhead-rebuild-builds/updater/1.0.sha256)
python3 -I tools/updater/make_patch.py --hash-list <release folder> > 1.1.sha256

# build the updater (Linux and Windows) - about 1 minute each
cmake -S tools/updater -B /tmp/upd-linux -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel && ninja -C /tmp/upd-linux
cmake -S tools/updater -B /tmp/upd-win -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel \
      -DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/mingw-w64.cmake && ninja -C /tmp/upd-win
strip /tmp/upd-linux/gh_updater; x86_64-w64-mingw32-strip /tmp/upd-win/gh_updater.exe

# the update itself: only files that differ from the old list go in
python3 -I tools/updater/make_patch.py --old-list 1.0.sha256 --new <new release folder> \
    --from 1.0 --to 1.1 --notes notes-1.1.md --skin tools/updater/skins/classic_crest \
    --linux-bin /tmp/upd-linux/gh_updater --windows-bin /tmp/upd-win/gh_updater.exe --out <dir>
```

`--from` can be given more than once (one 1.2 patch for both 1.0 and 1.1 players, as long as it carries every
file that changed since the oldest). `--music <file.ogg>` or `--no-music` overrides the look's tune.

What's New keeps a running list (Fett, Dec 17): `--history` (default `tools/updater/history.json`) holds every update's notes since
the last major version. Each patch shows its own notes at the top, then the earlier ones newest first, and adds its entry to
the file (commit it). A new major version (2.0) starts the list over. The manifest's `cumulative` flag tells the online
updater to show those notes as they are instead of joining the missed versions.

Patch notes are plain text: `# Heading`, `- bullet`, blank lines. Every patch's notes end with an "About the Windows warning" section (the exe is unsigned: signing needs a
paid Microsoft certificate, so Windows shows "protected your PC"; More info, Run anyway); `--no-windows-note` leaves it out. `--notes` is required and may not be empty,
so every update says what's new.

## The updater in the game folder (Update.exe / Update.sh)

Every patch also drops `Update.exe` and `Update.sh` into the game folder (`make_patch` builds them into the new
release folder before it compares, so they ship like any other changed file; `--no-updater` skips that, but
then later updates can't be run from the folder). Players who never visit GitHub just open `Update.exe` /
`Update.sh`: it reads this repo's GitHub Releases (the repo must be public), keeps every `*.ghpatch` asset of a
published release (drafts and pre-releases are skipped), and

- tries the newest patch first (it may cover several old versions in one step),
- otherwise applies each missed version in order (1.0 -> 1.1 -> 1.2), each with its own backup and undo,
- shows What's New for every version the player missed, newest first, taken from the patches themselves,
  so the notes always match what gets installed.

Downloads go to `backups/downloads/` and are reused. It needs `curl` (built into Windows 10 1803+ and every
Linux desktop). Offline it says so and changes nothing (exit 5).

1.0 shipped without it, so 1.0 players download `Update.exe` / `Update.sh` once from the Releases page (attach
them to the 1.1 release) and put it in the game folder. To build them alone:

```sh
python3 -I tools/updater/make_patch.py --online-updater <dir> \
    --linux-bin /tmp/upd-linux/gh_updater --windows-bin /tmp/upd-win/gh_updater.exe [--repo owner/name]
```

Release checklist for each update: build the patch (`<name>.ghpatch`, `-Linux.sh`, `-Windows.exe`), publish a
GitHub release tagged `v<to>` with at least the `.ghpatch` attached (that's what the in-folder updater reads), and
make the next full release folder from the same tree so it already has `Update.exe` / `Update.sh` and `VERSION.txt`.

## Looks (skins)

Fett picked (Dec 16): **classic_crest** (the 1999 dialog with the Overhauled crest) with the **t2 chip jingle**; that is
the default. The other looks stay available with `--skin`.


`tools/updater/skins/make_skins.py` draws the looks; each is `skins/<name>/skin.json` plus its art. Fonts, music and
sounds are shared (`tools/skins/fonts`, `tools/updater/fonts`, `music/`, `sfx/`) and `make_patch.py` packs only the
ones the look uses. In `skin.json` (design size 600x360, art drawn at 2x):

- `images`: art layers (`file`, `rect`, optional `when`: idle / working / done) or plain boxes (`fill`, `border`, `bevel`).
- `fonts`: name -> `file`, `px`. `texts`: fixed lines with `{game} {have} {from} {to} {date} {pct}`.
- `notes`: the patch notes box (colors, fonts, bullet, scrollbar).
- `progress`: `style` = `blocks` (1999 segmented), `bar` (solid, `image` fill, `stripes`), `gauge` (tach needle)
  or `door` (a roller door rising over a picture); optional `label`.
- `status`: line under the bar, with per-state text (`ready`, `working`, `done`, `uptodate`, `nogame`).
- `buttons`: `main` (UPDATE / WORKING / PLAY / UNDO / FIND GAME / TRY AGAIN), `music`, `quit`; images or
  plain fills with Windows 98 style bevels; every label can be changed.
- `music` (`file`, `volume`), `sfx` (`start`, `done`), `min_seconds` (the bar takes at least this long, so the
  window doesn't just flash), `play_linux` / `play_windows` (what PLAY starts).

Music: `music/make_tunes.py` makes the five original tunes (t1-t5); o1/o2/o4 are the original game's sign-in,
loading and credits loops (cleaned 48 kHz copies). All are leveled quiet (loudest 300 ms about -30 dBFS).

## File format

The update is appended to the end of a carrier (the Windows .exe, the Linux .sh, or a bare `.ghpatch`). The last
32 bytes: `GHPATCH1`, payload offset (u64), payload size (u64), `GHPEND\0\0`. The payload is a u32 length, the
manifest JSON (`format` 1, `game`, `from`, `to`, `title`, `notes`, `date`, `stamp`, `stamp_text`, `files` with
`path`/`old`/`sha`/`size`/`off`/`csize`/`deflate`/`exec`, `deletes`, `ui`), then the files (raw deflate or stored;
`off` counts from the end of the manifest). The Linux .sh is a short shell script that cuts the Linux updater out
of itself into a temp folder and runs it with `--payload <the .sh>`.

## Tests

`python3 -I tools/updater/test_updater.py --bin /tmp/upd-linux/gh_updater --gui`: apply, up to date, undo,
re-apply, failure part way (rolled back exactly), wrong version, no game, damaged and cut downloads, a modded file,
the .sh inside and beside the game folder, and the window pressing UPDATE under xvfb.
