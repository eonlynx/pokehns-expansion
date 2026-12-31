#include "global.h"
#include "tcg_battle_ui.h"
#include "bg.h"
#include "gpu_regs.h"
#include "dma3.h"
#include "gba/io_reg.h"

void TcgCardRaise_Reset(struct TcgCardRaiseState *state)
{
    state->up = FALSE;
    state->animating = FALSE;
    state->anim = 0;
    state->from = 0;
    state->to = 0;
    state->frame = 0;
    state->committedUp = FALSE;
    state->commitPending = FALSE;
    state->tilemapPending = FALSE;
    state->committedAnim = 0;
    state->tilemapDmaCursor = -1;
}

void TcgCardRaise_Begin(struct TcgCardRaiseState *state, bool8 up)
{
    state->from = state->anim;
    state->to = up ? TCG_CARD_RAISE_PX : 0;
    state->frame = 0;
    state->up = TRUE;
    state->anim = state->from;
    state->animating = TRUE;
}

bool8 TcgCardRaise_Tick(struct TcgCardRaiseState *state)
{
    state->frame++;
    if (state->frame >= TCG_CARD_RAISE_FRAMES)
        return TRUE;
    state->anim = state->from
        + ((state->to - state->from) * state->frame)
          / TCG_CARD_RAISE_FRAMES;
    return FALSE;
}

s16 TcgCardRaise_ResolveVOFS(struct TcgCardRaiseState *state, s16 baseVofs)
{
    s16 vofs = baseVofs;

    // Commit a freshly queued BG0 layout in the same VBlank that applies its
    // tilemap DMA. DrawCard can overrun into VBlank; until its tilemap upload
    // is queued, keep using the previously committed raise state so the old
    // map is never shifted with the new layout's offset (which made the card
    // dip 8 px before rising and displaced the action buttons).
    if (state->commitPending)
    {
        state->commitPending = FALSE;
        state->committedUp = state->up;
        state->committedAnim = state->anim;
    }
    else if (state->committedUp && state->up && state->animating)
    {
        state->committedAnim = state->anim;
    }
    if (state->committedUp)
        vofs += state->committedAnim - TCG_CARD_RAISE_PX;
    return vofs;
}

void TcgCardRaise_QueueTilemapCommit(struct TcgCardRaiseState *state)
{
    u16 ime = REG_IME;

    // Queue the BG0 tilemap and arm the matching raise-offset commit as one
    // atomic step so a VBlank cannot observe the new scroll offset with the
    // old map (or the new map with the old offset) while DrawCard is running.
    REG_IME = 0;
    state->tilemapDmaCursor = CopyBgTilemapBufferToVramTracked(0);
    state->commitPending = TRUE;
    REG_IME = ime;
}

bool8 TcgCardRaise_FlushTilemap(struct TcgCardRaiseState *state)
{
    if (!state->tilemapPending)
        return FALSE;
    state->tilemapPending = FALSE;
    TcgCardRaise_QueueTilemapCommit(state);
    return TRUE;
}

bool8 TcgCardRaise_IsTilemapDmaPending(struct TcgCardRaiseState *state)
{
    if (state->tilemapDmaCursor < 0)
        return FALSE;
    if (CheckForSpaceForDma3Request(state->tilemapDmaCursor) != -1)
    {
        state->tilemapDmaCursor = -1;
        return FALSE;
    }
    return TRUE;
}
