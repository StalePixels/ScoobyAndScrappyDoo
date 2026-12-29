/* What is in which 8K page, for all of the game. SPO/OGE's own pages are in spooge.h.
 *
 *  32, 33      bank rules: the rules, and the order of the game
 *  34, 35      bank view
 *  36 to 38    the three backdrops
 *  48 to 53    the original's memory, 0x4000 to 0xFA8C        gfx/pictures.json
 *  54 to 66    its pictures in colour                         gfx/pictures.json
 *  67          the rules' page: a level's map, and tables of the original
 *  68 to 72    the sprite patterns, cut from the pictures
 *  73          the ground of the runners
 */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES   16
#define BANK_VIEW    17
#define PAGE_FAR     36
#define PAGE_ORIG    48     /* the page of 0x4000 */
#define PAGE_RULES   67
#define PAGE_CUT     68
#define PAGE_L2      18
#define PAGE_TILEMAP 11

/* A byte of the original is in this page, and here when the page is in MMU2. */
#define ORIG_PAGE(a) ((uint8_t)(PAGE_ORIG - 2 + ((uint16_t)(a) >> 13)))
#define ORIG_AT2(a)  ((uint8_t *)(0x4000 | ((uint16_t)(a) & 0x1FFF)))

#endif
