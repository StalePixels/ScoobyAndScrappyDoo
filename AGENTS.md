# ScoobyAndScrappyDoo

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/ScoobyAndScrappyDoo.nex`. `make release` builds `build/release/ScoobyAndScrappyDoo.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

`docs/map.md` has the original's data and rules. Read it before you change `src/rules/`.

| Path | What it is |
|---|---|
| `src/main.c` | the start: the original, the pictures, then `flow_run` |
| `src/game/` | main memory: the interrupt, the keys, the speaker, and the page plan in `pages.h` |
| `src/rules/rules.c` | bank `rules`, 16: what a pass does. It changes the state and never draws |
| `src/rules/flow.c` | bank `rules`: the menu, the runners, the levels, the ends |
| `src/rules/state.c` | main memory: the state, which the view and the speaker read |
| `src/view/` | bank `view`, 17: all that can be seen |
| `src/far1` to `far3` | the backdrops, `data/backdrop*.bin`, an 8K page each |
| `tools/map/` | the map of the original. `items.py` writes `map.json` and `gfx/pictures.json` |
| `tools/art/` | the programs that paint the pictures and draw the backdrops |

After the start nothing loads from the card. MMU3 has the rules' page: the map of the level, and tables of the original at `facts`, `low_5b` and `low_5f`. MMU2 is free for a short use. The original's memory is in pages 48 to 53, and `orig_copy` reads it.

**Time.** A pass of the rules is 3 frames of 50 Hz, 18 units of 1/300 s. A frame is 6 units, or 5 at 60 Hz, so the speed is the same. The view keeps the places before and after the last pass, and makes a picture between them for each frame. A picture that is late makes the next one go further.

**The level.** Layer 2 is a ring of 256 pixels with the hardware scroll. A column of tiles is drawn when it comes in, outside the window. The interrupt sets the scroll and the edges for the window, and the copper puts them back at line 136 for the panel. Index 227 is transparent, and the tilemap behind shows the backdrop, which scrolls at a quarter of the speed. A tile that stands free gets the tile of the wall beside it behind it: `stands_free` and `walls` in `src/view/tiles.c`, and the same lists in `tools/art/tiles.py`.

**Hero and things.** `things_start` cuts each picture into patterns of 16x16, 8 bits a pixel. The 64 patterns of the hardware are a store of those. The last thing of the list is in front and the hero behind all, as in the original. A picture to the left is the same patterns, mirrored.

**Colours.** One palette for Layer 2 and the sprites: `tools/art/palette.py`, ramps of 8. In level 3 the ramp `castle` gets the colours of the ramp `hall`.

**Texts** come from the player's file, in the letters of the ROM, each drawn twice as the original does.

**Sound.** `noise_play` makes a row of waits and `speaker_play` plays it at 3.5 MHz with interrupts off. It takes 8 ms at most, after the picture of the frame is done.

### The pictures

The original has the rows of the hero and the things from left to right and from right to left in turn. `gfx/pictures.json` cannot say that, so `tools/masks.py png` with no mask shows them mixed up. The masks are right, because they are made from the bytes in the file. After a change in `tools/art/`:

```
python3 tools/art/sprites.py; python3 tools/art/tiles.py; python3 tools/art/big.py
tools/masks.py palette play art/tiles/t01.png
tools/masks.py palette loading art/loading/screen.png
tools/masks.py make
```

Sheets beside the original go to `build/art/`. `tools/art/backdrops.py` writes the backdrops.

### Rules for a change

- `src/rules/rules.c` and `state.c` also compile on a computer with `-DRULES_HOST`, for the test. Keep the Next out of them.
- Faults of the original that a player can see stay, with a comment.
- A variable in a bank has no starting value other than 0.
- `pic_get` writes below 0xE000 only. Give it a `pic_t` on the stack, never one of a bank.
- The interrupt uses only what is in main memory.
- `make` does not compare the pages in `gfx/pictures.json` with those in `src/game/pages.h`. Compare them.
- Run the test that covers the change: `test/README.md`.
