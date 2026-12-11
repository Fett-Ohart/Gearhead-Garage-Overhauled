# Screens and buttons

Button positions come straight from the game code (Ghidra export of ghg.exe):

- **Hotspot buttons**: `FUN_0040e290(rect, x1, y1, x2, y2)` then `FUN_00458301(button, ..., UP, DN, base)`.
  The button is the rectangle cut out of one of three full-screen images: UP (normal), DN (pressed), base (disabled).
- **Image buttons**: `FUN_0045841e(button, UP, DN, DIS)` then `FUN_0040ca20(point, x, y)` + `FUN_00458291`.
- Every button plays `button/button10.wav` (set in `FUN_004584c7`).
- Sign-in mechanic rows: New at x 86, Delete at x 11, rows from y 162 every 24 pixels (`FUN_004318d7`, `FUN_0043090c`).

Pipeline: `tools/extract_ui.py` pulls 45 buttons out of the export into `data/ui/buttons_extracted.json`;
`tools/make_screens.py` adds names and actions (worked out from each button's art) and writes
`data/ui/screens.json`, which `tools/build_assets.py` copies into the pack as `ui/screens.json`.

Behaviour in the engine (`src/ui.*`): down art while the mouse is held on a button, action on release over it,
disabled buttons ignore the mouse, tabs in a group keep the chosen one down.
Working now: moving between sign-in, credits, workshop, car lot, junkyard, auction and catalog. Other buttons
press and click but do nothing yet (logged as "not built yet").
