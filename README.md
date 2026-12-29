# Scooby & Scrappy Doo Enhancer

Scooby & Scrappy Doo, by PAL Developments for Hi-Tec Software, a game of 1991 for the ZX Spectrum, as a program of its own for the ZX Spectrum Next. It is the same game: the same four levels, things, rules, timing, controls and sounds. The pictures have 256 colours, with a backdrop behind each level, and everything moves smoothly at 50 or 60 pictures a second. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/runners.png" width="256" height="192" alt="Shaggy rides on Scooby, and a ghost is behind them"> <img src="docs/screenshots/castle.png" width="256" height="192" alt="Scrappy at the castle, and a spook on the ledge above him"> <img src="docs/screenshots/carpet.png" width="256" height="192" alt="Scrappy flies on a carpet through a hall with a spider's web">

Scooby and Shaggy ran from a ghost. You are Scrappy. Go right through the castle, the wood, the halls and the dungeon, and find them. Fists help.

## Get the game

The game is on SPUN, the Next's package manager: [Scooby & Scrappy Doo Enhancer](https://spun.nextbestnetwork.com/catalogue/q892j7). On a Next with SPUN:

```
.spun get q892j7
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/q892j7/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/scooby_and_scrappy_doo](https://www.stalepixels.com/dev/spooge/scooby_and_scrappy_doo/).

## What you need

- A ZX Spectrum Next, with 1 MB or 2 MB.
- `ScoobyAndScrappyDoo.nex`.
- The original tape file, `SCOS_DOO.TAP`, 47868 bytes. The program reads its pictures, levels and texts from it. Put it in the folder of the NEX. When it is not there and the Next is on a WiFi network, the program downloads it at the first start.

You must own the original or be allowed to use it. It belongs to its owners.

## Controls

| What | Keys |
|---|---|
| left, right | O, P |
| jump, and up on the carpet | Q |
| punch | SPACE |
| pause | F, and SPACE to go on |

On the menu, 2 asks for other keys, 3 is a Kempston joystick, 4 is a Sinclair joystick (6, 7, 8, 9 and 0), and 1 or fire starts.

A quick press is a punch. Hold fire until the bar is full, and let go for a big one that throws the hard things out too. Hidden bags of Scooby Snacks can only be seen after a punch. 15 snacks give a life. In the third level Scrappy has a carpet: hold up to fly, let go to sink.

## Build

You need Docker, git, GNU make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/ScoobyAndScrappyDoo.nex
make release    build/release/ScoobyAndScrappyDoo.nex
```

The build does not need the original. The tools for the pictures, the map and the tests read it in `original/`, which git ignores.

## More

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): the original, its data and its rules.
- [gfx/README.md](gfx/README.md): pictures and masks.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
