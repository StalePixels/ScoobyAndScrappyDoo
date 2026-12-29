/* Start-up, then the game. Interrupts are off until flow.c turns them on. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "spooge.h"
#include "game/machine.h"
#include "game/pages.h"

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_palette(SET_PLAY, RPC_SELECT_SPRITES_PALETTE_0);
    if (load_group(GROUP_TILES) == SPO_OK && load_group(GROUP_REST) == SPO_OK && load_palette(SET_PLAY, RPC_SELECT_LAYER_2_PALETTE_0) == SPO_OK)
        sp_far16(flow_run, SP_BANK16(BANK_RULES));
    for (;;)
        ;
}
