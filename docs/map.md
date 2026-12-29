# The original: Scooby & Scrappy Doo

What the player's file has, where, and how the game behaves. Addresses are those of the 48K Spectrum while the game runs. `tools/map/map.json` has the place of every item in the file, `tools/map/items.py` writes it, and `tools/map/check.py` decodes it to `build/map/items/`.

## The file

`SCOS_DOO.TAP`, 47868 bytes: a header, a short BASIC program, and one block with no header. The BASIC program has a loader in machine code that loads the block to 0x4000 and starts it at 0xF045 after a key.

Nothing is packed or changed, except the maps of the levels. So

    offset in the file = 110 + (address - 0x4000)

for 0x4000 to 0xFA8C. The loading screen is the first 6912 bytes.

## Memory

| Address | What |
|---|---|
| 0x4000 | the loading screen |
| 0x5B00 | 128 bytes: what each tile does |
| 0x5B80 | pointers to the plotters, by the second byte of a thing |
| 0x5B90 | the state of the game |
| 0x5BB6 | the strength bar: attribute address and colour of its 4 parts, from the lowest |
| 0x5BC6 | for each of the 4 levels: list of things, map, attribute of the window |
| 0x5BDA | pointers to the 4 sounds |
| 0x5BF5 | the hero's jump, 11 bytes |
| 0x5C00 | a store of tiles that are moved by 4 pixels, and the things while the game runs |
| 0x5F80 | the glove, the first bytes of the hero (0x5F8D) and of the ghost before a level (0x5F99) |
| 0x5FB1 | pointers to the scripts |
| 0x5FF8 | the jump of a walker, 8 bytes |
| 0x6000 | 128 tiles |
| 0x7000 | room for the store and for the map of a level (0x7C00) |
| 0x8400 | each byte with its bits from right to left, for the mirrored plotter |
| 0x8540 | looks: 4 pointers to pictures each |
| 0x8630 | pointers for the runners before a level |
| 0x8640 | the scripts |
| 0x8765 | the things of the levels: 0x8765, 0x88CE, 0x8AE1, 0x8D67 |
| 0x8F89 | the kinds of things |
| 0x9049 | the pictures of the hero and the things |
| 0xB7A9 | the runners before a level |
| 0xBDD1 | the picture of the end, then its colours |
| 0xC2D8 | the maps: 0xC2D8, 0xC780, 0xCD6D, 0xD2EE |
| 0xD86B | texts |
| 0xD974 | code |
| 0xEE00 | the interrupt vector. The interrupt at 0xEFEF does nothing |
| 0xF000 | the names of the keys, three sets of controls, the menu. The window is painted here later, so the menu shows once |
| 0xF2AD | the panel, then its colours |

## Formats

**Tiles.** 16x16, two bytes a row. A set bit is black. Tile 0 is black.

**Pictures of the hero and the things.** 24 pixels wide. For every 8 pixels there is a mask byte, which is ANDed with what is behind, and a pixel byte, which is ORed. Rows go from left to right and from right to left in turn. A set bit is black. A thing that can stand at an odd half cell has a copy of each picture, moved 4 pixels to the right. The copies are exact.

**Panel, runners, end.** Plain rows. A set bit is ink. The panel and the end have their attributes after them.

**Maps.** 8 rows of 256 tiles, row by row. A byte of 1 to 127 is a tile. 0, or a byte with bit 7, is a tile (bits 0 to 6) and a count follows.

**Things of a level.** 5 bytes each, by column, and 0xFF at the end: column of the map, state, line, kind (an offset from 0x8F89), script (an offset from 0x5FB1). The game sets bit 0 of the state while the thing is there.

**Kinds.** 8 bytes: flags, plotter, width, height, look (2 bytes), traits, punches it takes.

**Texts.** The last character has bit 7. Codes: `0 x y` place; `1 a` characters in the attribute `a`; `2 a b` characters of double height, `a` above `b`; `3` no attributes; `4 low high` font. The font is that of the ROM, drawn twice, 1 pixel apart. The frame of the runners' scene has 8 characters of its own at 0x8500.

**Tile bits** at 0x5B00: 0 stops what goes right, 1 stops what goes left, 2 is a floor, 3 is a roof, 4 is a spring, 5 hurts.

## Start and order

1. The menu, over the panel. 1 or fire starts with the controls of now. 2 asks for five keys. 3 is Kempston, when port 0x1F reads 0. 4 is Sinclair: 6 left, 7 right, 9 up, 8 down, 0 fire. The keys at the start are O, P, Q, A and SPACE. The chosen line changes colour. H, E, L and P held together make the lives endless.
2. For each level, the runners: a frame, the ground that rolls 4 pixels each frame, 4 pictures that change every 4 frames, and the ghost, which does a pass of its script each frame. Fire goes on.
3. The level. F stops the game until fire.
4. At the end of a level or of the game, the window dissolves in 8 steps and a text comes. Fire goes on.
5. After level 4 the picture of the end shows. Then, and after the last life, a new game starts at once, not at the menu.

## The window

27x16 cells from column 2, row 1: pixels 16 to 231, lines 8 to 135. Below it is the panel, from line 136: score at row 19, column 15; lives at row 22, column 16; snacks at row 22, column 18; the strength bar at column 25, rows 18 to 21.

A place in the window is 8 pixels to the left of its place on the screen, and 8 lines higher. The hero stays at 0x60. The scroll of the level goes from 0 to 0x0F28 in steps of 4 pixels.

The attributes are bright: black on yellow, cyan, white and cyan, for levels 1 to 4. Set bits are black, so the levels look yellow, cyan or white on black.

## Time

The interrupt paces the game. A pass takes 3 frames of 50 Hz, with sounds too. With 10 or more things in the window a pass can take 4. A pass in which the hero comes back takes 3 more, for the store of tiles. The scene before a level does a pass in 1 frame.

## A pass

In this order: pause, hero, scroll, the safe place, picture of the tiles, new things, hero's picture, each thing (0 to 14) with its picture, sound, then the window goes to the screen.

### The hero

A box of 20x24 at x 0x60. `y` is his head. 0xF0 and more is above the window.

**Sides.** For a way to the right the column is that of x + width, for the left that of x, both minus 8 and divided by 16. All rows from the head to the feet are looked at. When the four low bits of what was found are all set, the bit that hurts does not count.

**Floor and roof.** The feet are at y + height. They stand only on a multiple of 16 that is above line 128. The head is looked at 4 lines above y. Both look at the two tiles from column (x - 8) / 16 on, and the first does not count when x MOD 16 is 4. For a thing with one of the state bits 2 to 4 the first does not count at 12, and the second not at 0.

**Walk.** 4 pixels a pass. Right wins over left. The level ends when he goes right at scroll 0x0F28 with y = 0x48.

**Fall.** 4 lines a pass, or 8 after a jump from a spring until he lands.

**Jump.** With up held: 4 lines 7 times, 2 twice, 1 twice. When up goes off, the head meets a roof, or the 11 passes are over, he comes down by the same steps in the other order, from where he was in the table, and then he falls. From a spring all steps are double.

**Carpet, level 3.** Up lifts him 4 lines a pass to y 0xE8, and without it he sinks 2. He cannot jump.

**Punch.** Fire that goes down is a punch at once: 2 passes, strength 1. Held for 8 passes it fills the bar, and the punch comes when fire goes up, with strength 4. The glove is a box of 6x6, 24 to the right of him, or 12 to the left, and 8 below his head. A punch takes its strength from one thing only.

**Hurt.** A tile that hurts, or a thing that touches him. He is thrown up and down by a script and loses a life when he is out of the window at the bottom, line 128 to 143. He comes back at the safe place: where he stood on a tile last. Then nothing hurts him for 32 passes and he blinks. When he falls out of the window while nothing hurts him, he is thrown all the same. When the 32 passes are over, the tile under his feet is looked at.

### Things

At most 15. When the scroll reaches a multiple of 16, the records of the column that comes in start: column 14 of the window at its x 0xE0 for a way to the right, column 0 at x 0 for the left. A thing from the right goes left. A record that is there already does not start again. A thing goes away 128 pixels outside the window, and can come again. One that falls out at the bottom, or is thrown out, does not come again in this level.

State bits of a record: 1 a step falls to pieces, 2 jumps at once, 3 jumps at an edge, 4 turns at an edge, 5 moves by its script, 6 the script moves it up and down only, 7 is a wall.

Traits: 0 is a step to stand on, 1 waits for a punch and is not seen, 2 is a prize, 3 goes through walls, 4 is a snack, 5 gives 500 and not 250.

**Walkers** go 4 pixels a pass and turn at a wall. Without a floor they fall 4 lines a pass, turn, or jump by the table at 0x5FF8. After a jump that finds no floor they fall. They do not move sideways while they fall.

**Scripts.** One step a pass.

| Code | What |
|---|---|
| 0x10 n w | go the way w for n passes |
| 0x20 n | n bytes back from the byte n |
| 0x30 n m | m bytes back from the byte m, n times |
| 0x40 s | speed up and down |
| 0x50 look f | another look, and the three low flags |
| 0x60 | the other way round |
| 0x70 a b | go on at b when the byte at a is not 0. No script has it |
| 0x80 | it goes away, and can come again |
| other | go this way for one pass |

Ways: 1 right, 2 left, 4 down, 8 up. Sideways it is 4 pixels a pass always.

**Touch.** Two boxes touch when their columns overlap, and when their lines overlap or meet. A box above the window is cut at line 0.

- A wall only tells the hero on which side it is, and he cannot go there in the next pass.
- A step holds the hero when his feet are exactly on its top and he is not going up. It does not take him with it. A step that falls to pieces loses 2 lines every 4 passes from then on.
- A prize gives its points and shows them for 16 passes. A snack counts too. 15 snacks give a life, up to 9.
- Every other thing hurts.

**A punch** takes its strength from the punches that a thing takes. At 0 the thing is thrown up and down out of the level, for 150 points. Things with 0 from the start do not feel it. A hidden thing can be seen after a punch.

### Pictures

A look has 4 pointers. With flag 2 the pictures are at once two frames, 4 passes each; the frame counts once a pass for things. The hero has 4 frames with 2 passes each, and his frame goes on only when his feet move him. Flag 1 is a picture by itself. A way to the left is the same picture, mirrored in its 24 pixels; one from a look of two is then drawn 4 pixels further to the left.

### Random numbers

None. Two sounds take their noise from the refresh register.

## Sounds

One in a pass, the first that asked. All on the speaker, and the game waits for them. A sound turns the speaker over `n` times. Between two turns it counts down from `b`, 13 T-states each, and about 26 around it.

| Number | When | n | b |
|---|---|---|---|
| 1 | he goes up or down | 10 | y + 0x40 |
| 2 | a prize | 64 | 64, 63, 62 ... 1 |
| 3 | a punch | 64 | noise, 0 to 31 by steps: the refresh register divided by 4; 0 is 256 |
| 4 | every fourth pass of a walk, not in level 3 | 32 | the same noise |

## Faults that a player can see

The new game has them too.

- On a step, the game does not look for a spring but at what another test left. While fire is down and he stands still, a jump from a step is twice as high.
- The hero does not move with a step.
- A thing that falls out of the level is gone until the next game.

One is not in the new game. After the last level, the original looks at fire to wait until it is up, but the jump for that goes to the next instruction. So the picture of the end goes away at once, because fire is still down from the text before. The new game waits.
