# Tests

All of them need the original in `original/` and Python 3.9 or later. Their output goes to `build/test/`.

| Test | What it checks |
|---|---|
| `rules/compare.py [SEEDS [PASSES]]` | The rules, on this computer, beside the original's code in a small Z80. The state must be equal after each pass. It needs a C compiler, `cc` |
| `rules/original.lua` | For MAME's `spectrum` driver: runs the original from its memory and writes the time of each pass. Its first lines have the variables |
| `sound/noises.c` | The four sounds of the speaker against the original in the same Z80: turns and time. Its first lines have the use; `cc -w -DRULES_HOST -Itest/sound/stub -Isrc -Ilib/gitinit2gameshit/src test/sound/noises.c src/rules/state.c` compiles it |
| `next/next.py look SECONDS KEY=VALUE...` | Runs the game with keys and saves pictures. `look.lua` has the keys |
| `next/next.py ends 48` | Goes through the order of the game: all levels, the last picture, a new game, game over. It saves a picture of each |
| `next/next.py worst 40 level=N scroll=HEX seed=N` | The time of a picture where most things are: levels 0 to 3 at 5d0, 990, 480 and 60 |
| `next/next.py play SECONDS KEY=VALUE...` | Plays by itself, at all four levels, and checks on each picture that sprites, scroll, Layer 2 and patterns are what the state says. It counts late pictures |

`tools/map/check.py` checks the map, and `tools/masks.py check` the masks.

The tests in `next/` start the NEX from NextZXOS on a copy of an SD card, in MAME, and read its memory through the link map. They need:

| Variable | What |
|---|---|
| `SCOOBY_HARNESS` | the folder of pinesy-harness, which makes the copy of the card and starts MAME |
| `SCOOBY_BUILD` | `debug` or `release` (`release`) |
| `PINESY_HARNESS_IMAGES` | a folder for the copies of the card |

A test names a variable or a file that is missing.
