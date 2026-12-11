# Code map of the original (ghg.exe)

The original's source files are known from the file names its debug messages carry
(`E:\Projects\GearheadGarage\Src\...`). MSVC keeps each .cpp file's functions together, so
`tools/codemap.py` places every function either in a named file or in the stretch between two named ones.
Output: `data/codemap.json` (5,659 real functions; per function: address, file or stretch, calls).
Tag names and numbers: [tags.md](tags.md).

## Source files and where they sit (address order)

| Address | File | What it is |
| --- | --- | --- |
| 0x408xxx | RatDepot/debugger.cpp, initter.cpp, ratstr.cpp | Ratloop's base library: logging, start-up, strings |
| 0x41dxxx | VMech/WorkShop/workshop.cpp | workshop screen |
| 0x422xxx | Catalog/catalog.cpp | catalog (buy parts) |
| 0x423xxx-0x427xxx | Auction/auction.cpp, bidpane.cpp | auction and bidding |
| 0x428xxx-0x429xxx | CarLot/carlot.cpp, lotpane.cpp | car lot |
| 0x42cxxx-0x42exxx | JunkYard/junkyard.cpp, yardarea.cpp, yardpane.cpp | junkyard |
| 0x430xxx | SignIn/signin.cpp | sign-in screen |
| 0x436xxx | Decals/globdecal.cpp | decals |
| 0x436c2d-0x4425de | (stretch, 545 functions) | tagged-file reader (0x437xxx), part definitions (0x43fxxx), parts list |
| 0x4425de | auto.cpp | a car in play: fitted parts, condition |
| 0x445200-0x446192 | autodata.cpp | car definition loaded from a .car |
| 0x447309-0x4476e4 | globauto.cpp | list of all car definitions |
| 0x447xxx-0x44axxx | blitfont.cpp, fixfont.cpp | fonts |
| 0x44bxxx-0x450xxx | Job/globjob.cpp, jobgen.cpp | jobs and the random job generator |
| 0x453xxx-0x45dxxx | vsound, sysdiags, cmdline, dialogbox, main | sound, diagnostics, command line, dialogs, main loop |
| 0x4659b6 | paintcolors.cpp | paint colours |
| 0x466xxx-0x46dxxx | pastefuncs, resourcer, videosys, walkabout | 2D helpers, resources, video, camera |
| after 0x46d201 | (3,269 functions) | renderer glue, 3D engine library, C runtime |

mechanic.cpp and partlist.cpp have no named function; they sit in one of the stretches.

## Key functions found

| Address | Name we use | Notes |
| --- | --- | --- |
| 0x445594 | CarData::load | reads CARDATA: CD_ID, CD_NAME, CD_MINSKILL, textures, materials, CD_PARTDATA (one 0xEC-byte PartDef each), meshes, sounds; then links parts to meshes by name |
| 0x43f970 | PartDef::PartDef | constructor of a part definition |
| 0x43fb8d | PartDef::read | reads PD_* tags: name +0x00, id +0x04, REMOVEDEP list +0x0C, ATTACHDEP list +0x4C, COSTMAX +0x8C, COSTMIN +0x90, CUSTOM +0x98, VIC +0x99, SPECIAL +0x9C, MUTEXCSET +0xA0, REGION +0xA4, AMEA +0xA8, MESHNAME +0xAC, MULTIMAT +0xD0, BOLT list +0xD4 |
| 0x433c20 | Tag::id | turns a registered tag name into its number |
| 0x43aea0 | Tag::register | called by ~150 static initialisers, one per tag name |
