#include "global.h"
#include "tcg_visual.h"
#include "tcg.h"
#include "tcg_message.h"
#include "tcg_battle_ui.h"
#include "battle_bg.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_gfx_sfx_util.h"
#include "battle_bg.h"
#include "battle_interface.h"
#include "challenge_menu.h"
#include "main.h"
#include "palette.h"
#include "pokemon.h"
#include "reshow_battle_screen.h"
#include "sprite.h"
#include "task.h"
#include "gba/io_reg.h"
#include "gpu_regs.h"
#include "constants/battle_anim.h"

// Phase 4 ports the dedicated TCG general animation table. Until then map the
// new protection id to an existing visible general animation in this tree.
#ifndef B_ANIM_PROTECTED_ITSELF
#define B_ANIM_PROTECTED_ITSELF B_ANIM_STATS_CHANGE
#endif

#define TCG_ANIM_QUEUE_SIZE 8
#define TCG_ANIM_MAX_FRAMES 600

struct TcgAnimRequest
{
    enum BattlerId attacker;
    enum BattlerId target;
    u16 animId;
    u16 argument;
    u16 frames;
};

static EWRAM_DATA struct TcgAnimRequest sTcgAnimQueue[TCG_ANIM_QUEUE_SIZE];
static EWRAM_DATA u8 sTcgAnimHead;
static EWRAM_DATA u8 sTcgAnimTail;
static EWRAM_DATA u8 sTcgAnimCount;
static EWRAM_DATA u8 sTcgAnimTaskId;
static EWRAM_DATA u16 sTcgAnimWaitFrames;
// Exclusive owner acquired by TcgAnim_Acquire(). Kept separate from the queue
// count so a caller cannot consume or corrupt queued requests.
static EWRAM_DATA bool8 sTcgAnimOwned;

#define TCG_VISUAL_SETTLE_FRAMES 2
static EWRAM_DATA u8 sTcgVisualSettleMask;
static EWRAM_DATA u8 sTcgVisualSettleTaskId;
static EWRAM_DATA u8 sTcgVisualSettleFrames;

// IngrainHeal (Grass Energy attach) is ~180 frames in the reference because
// reference scripts lazily load sprite assets. This tree still uses explicit
// loadspritegfx and the alternate-frame palette fade, so the legitimate
// animation can exceed 180 frames. Keep the same order-of-magnitude budget as
// the general TCG wait so a healthy animation is never aborted mid-play.
#define TCG_ENERGY_SETTLE_MAX_FRAMES 600
static EWRAM_DATA u8 sTcgEnergySettleMask;
static EWRAM_DATA u8 sTcgEnergySettleTaskId;
static EWRAM_DATA u16 sTcgEnergySettleFrames;

#define TCG_SWITCH_SMOKE_MAX_FRAMES 180
static EWRAM_DATA u8 sTcgSwitchSmokeMask;
static EWRAM_DATA u8 sTcgSwitchSmokeTaskId;
static EWRAM_DATA u16 sTcgSwitchSmokeFrames;
static EWRAM_DATA u8 sTcgSwitchSmokePhase;

#if TCG_DEBUG_LOGS
static void TcgDebugLogActivePos(const char *stage, enum BattlerId battler)
{
    u8 spriteId;

    if (battler >= gBattlersCount)
        return;
    spriteId = gBattlerSpriteIds[battler];
    if (spriteId >= MAX_SPRITES)
        return;
    TCG_LOG("[TCG-VIS] activePos %s b=%u sp=%u auto=%u x=%d y=%d exp=%d/%d x2=%d y2=%d inv=%u obj=%u aff=%u mat=%u [%04X %04X %04X %04X] cb=%08X",
            stage, battler, spriteId, ChallengeMenu_IsAutoBattleActive(),
            gSprites[spriteId].x, gSprites[spriteId].y,
            GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2),
            GetBattlerSpriteDefault_Y(battler),
            gSprites[spriteId].x2, gSprites[spriteId].y2,
            gSprites[spriteId].invisible, gSprites[spriteId].oam.objMode,
            gSprites[spriteId].oam.affineMode, gSprites[spriteId].oam.matrixNum,
            gOamMatrices[gSprites[spriteId].oam.matrixNum & 0x1F].a,
            gOamMatrices[gSprites[spriteId].oam.matrixNum & 0x1F].b,
            gOamMatrices[gSprites[spriteId].oam.matrixNum & 0x1F].c,
            gOamMatrices[gSprites[spriteId].oam.matrixNum & 0x1F].d,
            (u32)gSprites[spriteId].callback);
}
#endif
// H3.69: a retreat starts the vanilla return-to-ball half of the switch, then
// holds the send-out half until the "Go! <name>!" message. The hold mask is
// set by the caller before TcgField_CompleteSwitch() and released when the
// retreat presentation reaches the send-out line.
static EWRAM_DATA u32 sTcgSwitchHoldMask;
static EWRAM_DATA u32 sTcgSwitchSentMask;

static void Task_TcgAnimQueue(u8 taskId);
static void Task_TcgVisualSettle(u8 taskId);
static void Task_TcgEnergySettle(u8 taskId);
static void Task_TcgSwitchSmoke(u8 taskId);
static void Task_TcgHpBarAnim(u8 taskId);
static bool32 TcgBattlerSpriteIsValid(enum BattlerId battler);
static void TcgRestoreActiveSprite(enum BattlerId battler);
static void TcgRestoreAllActiveSprites(void);
static void TcgAnim_ResetForTimeout(void);

// Direct TCG HP mutations (card effects, Powers, Trainer cards, recoil, Bench
// damage) do not pass through the engine's healthbarupdate battle-script
// command. Keep one TCG-owned visual owner that animates the existing engine
// bar renderer from the pre-change HP to the post-change HP while updating the
// numeric label every frame. Multiple mutations to the same Active before the
// task's first tick coalesce into one animation. TCG singles has exactly two
// active battlers (one per side), so compact per-side arrays keep EWRAM small.
#define TCG_HP_ANIM_SLOTS 2
static EWRAM_DATA u8 sTcgHpBarActiveMask;
static EWRAM_DATA u8 sTcgHpBarStartedMask;
static EWRAM_DATA u16 sTcgHpBarStartHp[TCG_HP_ANIM_SLOTS];
static EWRAM_DATA u16 sTcgHpBarTargetHp[TCG_HP_ANIM_SLOTS];
static EWRAM_DATA u8 sTcgHpBarTaskId;

static void TcgHpBarAnim_CancelBattler(enum BattlerId battler)
{
    if (battler < TCG_HP_ANIM_SLOTS)
    {
        sTcgHpBarActiveMask &= ~(1u << battler);
        sTcgHpBarStartedMask &= ~(1u << battler);
    }
}

void TcgHpAnim_Reset(void)
{
    if (sTcgHpBarTaskId < NUM_TASKS
     && gTasks[sTcgHpBarTaskId].isActive
     && gTasks[sTcgHpBarTaskId].func == Task_TcgHpBarAnim)
        DestroyTask(sTcgHpBarTaskId);
    sTcgHpBarTaskId = TASK_NONE;
    sTcgHpBarActiveMask = 0;
    sTcgHpBarStartedMask = 0;
    memset(sTcgHpBarStartHp, 0, sizeof(sTcgHpBarStartHp));
    memset(sTcgHpBarTargetHp, 0, sizeof(sTcgHpBarTargetHp));
}

bool32 TcgHpAnim_IsAnimating(enum BattlerId battler)
{
    return battler < TCG_HP_ANIM_SLOTS
        && (sTcgHpBarActiveMask & (1u << battler)) != 0;
}

static bool32 TcgHpBarAnim_Start(enum BattlerId battler)
{
    u8 healthboxId;
    u16 maxHp;
    s16 delta;

    if (battler >= TCG_HP_ANIM_SLOTS || battler >= gBattlersCount)
        return FALSE;
    healthboxId = gHealthboxSpriteIds[battler];
    if (healthboxId >= MAX_SPRITES || !gSprites[healthboxId].inUse)
        return FALSE;

    LoadBattleBarGfx(0);
    maxHp = GetMonData(GetBattlerMon(battler), MON_DATA_MAX_HP);
    delta = (s16)((s32)sTcgHpBarStartHp[battler] - (s32)sTcgHpBarTargetHp[battler]);
    SetBattleBarStruct(battler, healthboxId, maxHp,
                       sTcgHpBarStartHp[battler], delta);
    sTcgHpBarStartedMask |= (1u << battler);
    return TRUE;
}

static void Task_TcgHpBarAnim(u8 taskId)
{
    bool32 any = FALSE;

    if (gMain.callback2 != BattleMainCB2
     || gTcgBattleState.phase != TCG_PHASE_BATTLE
     || gBattleOutcome != 0)
    {
        TcgHpAnim_Reset();
        return;
    }

    for (enum BattlerId b = 0; b < gBattlersCount && b < TCG_HP_ANIM_SLOTS; b++)
    {
        u8 healthboxId;
        s16 hpValue;

        if (!(sTcgHpBarActiveMask & (1u << b)))
            continue;
        if (gHealthboxSpriteIds[b] >= MAX_SPRITES
         || !gSprites[gHealthboxSpriteIds[b]].inUse)
        {
            sTcgHpBarActiveMask &= ~(1u << b);
            sTcgHpBarStartedMask &= ~(1u << b);
            continue;
        }
        if (!(sTcgHpBarStartedMask & (1u << b)) && !TcgHpBarAnim_Start(b))
        {
            sTcgHpBarActiveMask &= ~(1u << b);
            continue;
        }

        healthboxId = gHealthboxSpriteIds[b];
        hpValue = MoveBattleBar(b, healthboxId, HEALTH_BAR, 0);
        if (hpValue != -1)
        {
            UpdateHpTextInHealthbox(healthboxId, HP_CURRENT, hpValue,
                                    GetMonData(GetBattlerMon(b), MON_DATA_MAX_HP));
            any = TRUE;
        }
        else
        {
            UpdateHpTextInHealthbox(healthboxId, HP_CURRENT,
                                    sTcgHpBarTargetHp[b],
                                    GetMonData(GetBattlerMon(b), MON_DATA_MAX_HP));
            sTcgHpBarActiveMask &= ~(1u << b);
            sTcgHpBarStartedMask &= ~(1u << b);
        }
    }

    if (!any)
    {
        sTcgHpBarTaskId = TASK_NONE;
        DestroyTask(taskId);
    }
}

void TcgHpAnim_OnMonHpChanged(struct Pokemon *mon, u16 oldHp, u16 newHp)
{
    enum BattlerId battler = MAX_BATTLERS_COUNT;
    u8 slot = 0xFF;

    if (mon == NULL || oldHp == newHp)
        return;
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) || gBattleSpritesDataPtr == NULL)
        return;

    for (u8 s = 0; s < NUM_BATTLE_SIDES; s++)
    {
        enum BattleTrainer trainer = (s == B_SIDE_PLAYER) ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A;
        for (u8 i = 0; i < MAX_FIELD_POKEMON; i++)
        {
            if (mon != &gParties[trainer][i])
                continue;
            slot = i;
            if (i == 0)
                battler = GetBattlerAtPosition(s == B_SIDE_PLAYER
                    ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
            break;
        }
        if (slot != 0xFF)
            break;
    }
    if (slot == 0xFF)
        return;

    if (slot > 0)
    {
        if (gMain.callback2 == BattleMainCB2
         && (gTcgBattleState.phase == TCG_PHASE_BATTLE
          || gTcgBattleState.phase == TCG_PHASE_CHOOSE_ACTIVE))
            UpdateTcgBenchHealthboxes();
        return;
    }

    if (battler >= TCG_HP_ANIM_SLOTS
     || battler >= gBattlersCount
     || gMain.callback2 != BattleMainCB2
     || gTcgBattleState.phase != TCG_PHASE_BATTLE)
        return;
    if (gHealthboxSpriteIds[battler] >= MAX_SPRITES
     || !gSprites[gHealthboxSpriteIds[battler]].inUse)
        return;

    if (!(sTcgHpBarActiveMask & (1u << battler))
     || (sTcgHpBarStartedMask & (1u << battler)))
    {
        sTcgHpBarStartHp[battler] = oldHp;
        sTcgHpBarStartedMask &= ~(1u << battler);
    }
    sTcgHpBarTargetHp[battler] = newHp;
    sTcgHpBarActiveMask |= (1u << battler);

    if (sTcgHpBarTaskId < NUM_TASKS
     && gTasks[sTcgHpBarTaskId].isActive
     && gTasks[sTcgHpBarTaskId].func == Task_TcgHpBarAnim)
        return;

    {
        u8 taskId = CreateTask(Task_TcgHpBarAnim, 1);

        if (taskId >= NUM_TASKS
         || !gTasks[taskId].isActive
         || gTasks[taskId].func != Task_TcgHpBarAnim)
        {
            // No task slot: still snap the bar and label to the final HP so
            // state and presentation stay consistent.
            u8 healthboxId = gHealthboxSpriteIds[battler];
            u16 maxHp = GetMonData(mon, MON_DATA_MAX_HP);

            sTcgHpBarTaskId = TASK_NONE;
            if (healthboxId < MAX_SPRITES && gSprites[healthboxId].inUse)
            {
                LoadBattleBarGfx(0);
                SetBattleBarStruct(battler, healthboxId,
                    maxHp, sTcgHpBarTargetHp[battler], 0);
                MoveBattleBar(battler, healthboxId, HEALTH_BAR, 0);
                UpdateHpTextInHealthbox(healthboxId, HP_CURRENT,
                    sTcgHpBarTargetHp[battler], maxHp);
            }
            TcgHpBarAnim_CancelBattler(battler);
            return;
        }
        sTcgHpBarTaskId = taskId;
    }
}

#if TCG_DEBUG_LOGS
static void TcgAnim_LogActiveOwners(const char *reason)
{
    TCG_LOG("[TCG-ANIM] dump reason=%s active=%d visual=%d sound=%d fade=%d y=%d ty=%d mode=%d fin=%d",
            reason, gAnimScriptActive, gAnimVisualTaskCount, gAnimSoundTaskCount,
            gPaletteFade.active, gPaletteFade.y, gPaletteFade.targetY,
            gPaletteFade.mode, gPaletteFade.softwareFadeFinishing);

    for (u32 t = 0; t < NUM_TASKS; t++)
    {
        if (gTasks[t].isActive)
            TCG_LOG("[TCG-ANIM] dumpTask id=%u func=%08X d0=%d d1=%d",
                    t, (u32)gTasks[t].func,
                    gTasks[t].data[0], gTasks[t].data[1]);
    }

    for (u32 s = 0; s < MAX_SPRITES; s++)
    {
        struct Sprite *sprite = &gSprites[s];

        if (!sprite->inUse)
            continue;
        TCG_LOG("[TCG-ANIM] dumpSprite id=%u cb=%08X x=%d y=%d x2=%d y2=%d inv=%d anim=%u ended=%d aend=%d aff=%u mat=%u",
                s, (u32)sprite->callback, sprite->x, sprite->y,
                sprite->x2, sprite->y2, sprite->invisible,
                sprite->animNum, sprite->animEnded, sprite->affineAnimEnded,
                sprite->oam.affineMode, sprite->oam.matrixNum);
    }
}
#endif

static void TcgBattlerVisual_ForceVisible(u8 side)
{
    enum BattlerId battler;
    u8 spriteId;

    if (side >= NUM_BATTLE_SIDES)
        return;

    battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
        ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
    if (battler >= gBattlersCount)
        return;

    spriteId = gBattlerSpriteIds[battler];
    if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
        gSprites[spriteId].invisible = FALSE;
}

// Hand the blend registers back to the battle style that owns them after a
// vanilla animation. In TCG the bench/message backdrop owns BLDCNT/BLDY for
// the whole battle; clearing them before the restore work risks one full frame
// without bench shadows when the restore crosses VBlank into active display
// (UpdateBlend would only be buffered for the next VBlank).
static void TcgAnim_RestoreBlendOwnership(void)
{
    if ((gBattleTypeFlags & BATTLE_TYPE_TCG) && TcgBattleUi_IsBattleBackdropActive())
    {
        TcgBattleUi_UpdateBlend();
        return;
    }
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
}

void TcgAnim_Reset(void)
{
    TCG_LOG("[TCG-ANIM] reset count=%d head=%d tail=%d wait=%d active=%d visual=%d sound=%d",
            sTcgAnimCount, sTcgAnimHead, sTcgAnimTail, sTcgAnimWaitFrames,
            gAnimScriptActive, gAnimVisualTaskCount, gAnimSoundTaskCount);
    if (sTcgAnimTaskId < NUM_TASKS
     && gTasks[sTcgAnimTaskId].isActive
     && gTasks[sTcgAnimTaskId].func == Task_TcgAnimQueue)
        DestroyTask(sTcgAnimTaskId);

    if (sTcgVisualSettleTaskId < NUM_TASKS
     && gTasks[sTcgVisualSettleTaskId].isActive
     && gTasks[sTcgVisualSettleTaskId].func == Task_TcgVisualSettle)
        DestroyTask(sTcgVisualSettleTaskId);

    if (sTcgEnergySettleTaskId < NUM_TASKS
     && gTasks[sTcgEnergySettleTaskId].isActive
     && gTasks[sTcgEnergySettleTaskId].func == Task_TcgEnergySettle)
        DestroyTask(sTcgEnergySettleTaskId);

    if (sTcgSwitchSmokeTaskId < NUM_TASKS
     && gTasks[sTcgSwitchSmokeTaskId].isActive
     && gTasks[sTcgSwitchSmokeTaskId].func == Task_TcgSwitchSmoke)
        DestroyTask(sTcgSwitchSmokeTaskId);

    // If a reset interrupts the smoke, commit any switch it was covering.
    // Otherwise the outgoing sprite would remain visible forever.
    for (u8 side = 0; side < NUM_BATTLE_SIDES; side++)
    {
        if (sTcgSwitchSmokeMask & (1u << side))
        {
            TcgBattlerVisual_SwitchChange(side);
            TcgBattlerVisual_ForceVisible(side);
        }
    }

    sTcgSwitchSmokeTaskId = TASK_NONE;
    sTcgSwitchSmokeMask = 0;
    sTcgSwitchSmokeFrames = 0;
    sTcgSwitchSmokePhase = 0;
    sTcgSwitchHoldMask = 0;
    sTcgSwitchSentMask = 0;
    sTcgAnimOwned = FALSE;
    sTcgAnimTaskId = TASK_NONE;
    sTcgAnimHead = 0;
    sTcgAnimTail = 0;
    sTcgAnimCount = 0;
    sTcgAnimWaitFrames = 0;
    sTcgVisualSettleTaskId = TASK_NONE;
    sTcgVisualSettleMask = 0;
    sTcgVisualSettleFrames = 0;
    sTcgEnergySettleTaskId = TASK_NONE;
    sTcgEnergySettleMask = 0;
    sTcgEnergySettleFrames = 0;

    // The queue watchdog must also release a battle animation whose owner
    // task was lost; otherwise gAnimScriptActive can block the engine forever.
    // Reset the full script stack and deferred monbg trackers. Also clear the
    // per-battler table-animation sentinels: if Task_ClearBitWhenBattleTableAnimDone
    // was lost, animFromTableActive stayed 1 and every AI turn-driver step
    // waited forever after "drew cards".
    BattleAnim_ResetAll();

    if (gBattleSpritesDataPtr != NULL)
    {
        for (u8 b = 0; b < gBattlersCount && b < MAX_BATTLERS_COUNT; b++)
        {
            gBattleSpritesDataPtr->healthBoxesData[b].animFromTableActive = FALSE;
            gBattleSpritesDataPtr->healthBoxesData[b].specialAnimActive = FALSE;
        }
    }

    TcgAnim_RestoreBlendOwnership();
    TcgRestoreAllActiveSprites();
    TcgBench_InvalidateVisualCaches();
    UpdateTcgBenchHealthboxes();
    TcgBattle_EnsureHealthboxPriority();
    TcgUi_RestoreBattlePalettes();
    TcgBattleUi_UpdateBlend();
}

static void TcgAnim_ResetForTimeout(void)
{
    TCG_LOG("[TCG-ANIM] timeoutReset count=%d wait=%d active=%d visual=%d sound=%d",
            sTcgAnimCount, sTcgAnimWaitFrames, gAnimScriptActive,
            gAnimVisualTaskCount, gAnimSoundTaskCount);
    // Release temporary animation tiles/palettes and lost task counters before
    // the normal reset restores the Active sprites, Bench layer and palettes.
    BattleAnim_AbortAll();
    TcgAnim_Reset();
}

void TcgAnim_AbortAndReset(void)
{
    TcgAnim_ResetForTimeout();
}

// H3.84: universal idle-state restore for one Active sprite. Vanilla move
// animations such as Whirlwind can leave x2/y2 displaced, the OAM hidden or a
// rotated/scaled affine matrix behind. Every animation exit runs this.
static bool32 TcgSpriteMatrixIsIdentity(u8 matrixNum)
{
    matrixNum &= 0x1F;
    return gOamMatrices[matrixNum].a == 0x100
        && gOamMatrices[matrixNum].b == 0
        && gOamMatrices[matrixNum].c == 0
        && gOamMatrices[matrixNum].d == 0x100;
}

static void TcgRestoreActiveSprite(enum BattlerId battler)
{
    u8 spriteId;
    u8 healthboxId;

    if (battler >= gBattlersCount)
        return;
    if (!IsBattlerAlive(battler))
    {
        TCG_LOG("[TCG-VIS] restoreSkipDead battler=%d sp=%d hp=%d absent=%02X",
                battler, gBattleMons[battler].species, gBattleMons[battler].hp,
                gAbsentBattlerFlags);
        return;
    }
    if (TcgBattlerVisual_IsSwitchHeld(GetBattlerSide(battler)))
        return; // the retreat hold owns the two switch halves
    if (sTcgSwitchSmokeMask & (1u << GetBattlerSide(battler)))
        return; // the switch task owns reveal order until the ball release
    if (GetBattlerSide(battler) == B_SIDE_OPPONENT
     && !gTcgBattleState.opponentActiveRevealed)
        return; // the rival Active/Trainer reveal owns that box until sent out

    spriteId = gBattlerSpriteIds[battler];
    if (gBattleStruct != NULL
     && spriteId == gBattleStruct->trainerSlideSpriteIds[battler])
        return; // never reshape the Trainer portrait during the intro
    if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
    {
        bool8 posMismatch = FALSE;
#if TCG_DEBUG_LOGS
        posMismatch = gSprites[spriteId].x != GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2)
                   || gSprites[spriteId].y != GetBattlerSpriteDefault_Y(battler);
#endif

        // A move temporarily binds battlers to matrix 0 with affine OFF. If a
        // reset/abort restores the Active mid-move, recover the saved matrix
        // binding before ResetSpriteRotScale writes the identity matrix so
        // the later NORMAL affine restore cannot pick up a stale animated
        // matrix (the post-delay "shrunk Pokémon" regression).
        if (gBattleSpritesDataPtr != NULL
         && gSprites[spriteId].oam.affineMode == ST_OAM_AFFINE_OFF)
            gSprites[spriteId].oam.matrixNum = gBattleSpritesDataPtr->healthBoxesData[battler].matrixNum;

        if (gSprites[spriteId].invisible
         || gSprites[spriteId].x2 != 0
         || gSprites[spriteId].y2 != 0
         || posMismatch
         || gSprites[spriteId].oam.affineMode != ST_OAM_AFFINE_NORMAL
         || gSprites[spriteId].oam.objMode != ST_OAM_OBJ_NORMAL
         || gSprites[spriteId].affineAnimPaused
         || !TcgSpriteMatrixIsIdentity(gSprites[spriteId].oam.matrixNum))
        {
            u8 matrixNum = gSprites[spriteId].oam.matrixNum & 0x1F;

            (void)matrixNum;
            TCG_LOG("[TCG-VIS] restoreReset battler=%d sprite=%d inv=%d x=%d y=%d exp=%d/%d x2=%d y2=%d aff=%d obj=%d paused=%d mat=%d [%04X %04X %04X %04X]",
                    battler, spriteId, gSprites[spriteId].invisible,
                    gSprites[spriteId].x, gSprites[spriteId].y,
                    GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2),
                    GetBattlerSpriteDefault_Y(battler),
                    gSprites[spriteId].x2, gSprites[spriteId].y2,
                    gSprites[spriteId].oam.affineMode,
                    gSprites[spriteId].oam.objMode,
                    gSprites[spriteId].affineAnimPaused, matrixNum,
                    gOamMatrices[matrixNum].a, gOamMatrices[matrixNum].b,
                    gOamMatrices[matrixNum].c, gOamMatrices[matrixNum].d);
            ResetSpriteRotScale(spriteId);
            TCG_LOG("[TCG-VIS] restoreAfter battler=%d x=%d y=%d exp=%d/%d aff=%d obj=%d paused=%d mat=%d [%04X %04X %04X %04X]",
                    battler, gSprites[spriteId].x, gSprites[spriteId].y,
                    GetBattlerSpriteCoord(battler, BATTLER_COORD_X_2),
                    GetBattlerSpriteDefault_Y(battler),
                    gSprites[spriteId].oam.affineMode,
                    gSprites[spriteId].oam.objMode,
                    gSprites[spriteId].affineAnimPaused,
                    gSprites[spriteId].oam.matrixNum & 0x1F,
                    gOamMatrices[gSprites[spriteId].oam.matrixNum & 0x1F].a,
                    gOamMatrices[gSprites[spriteId].oam.matrixNum & 0x1F].b,
                    gOamMatrices[gSprites[spriteId].oam.matrixNum & 0x1F].c,
                    gOamMatrices[gSprites[spriteId].oam.matrixNum & 0x1F].d);
        }

        gSprites[spriteId].invisible = FALSE;
        gSprites[spriteId].x2 = 0;
        gSprites[spriteId].y2 = 0;
        gSprites[spriteId].oam.priority = 1;
        gSprites[spriteId].subpriority = GetBattlerSpriteSubpriority(battler);
    }
#if TCG_DEBUG_LOGS
    TcgDebugLogActivePos("restored", battler);
#endif

    healthboxId = gHealthboxSpriteIds[battler];
    if (healthboxId < MAX_SPRITES && gSprites[healthboxId].inUse)
    {
        TCG_LOG("[TCG-VIS] restoreHealthbox battler=%d side=%d box=%d wasInv=%d revealed=%d",
                battler, GetBattlerSide(battler), healthboxId,
                gSprites[healthboxId].invisible,
                gTcgBattleState.opponentActiveRevealed);
        SetHealthboxSpriteVisible(healthboxId);
    }
}

static void TcgRestoreAllActiveSprites(void)
{
    for (u8 b = 0; b < gBattlersCount && b < MAX_BATTLERS_COUNT; b++)
    {
        TcgRestoreActiveSprite(b);
        if (gBattleSpritesDataPtr != NULL)
            gBattleSpritesDataPtr->battlerData[b].invisible = FALSE;
    }
}

void TcgAnim_RestoreBattleVisuals(void)
{
    if (TcgMessage_BattleIsEnding())
        return;

    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    if (gBattleTypeFlags & BATTLE_TYPE_TCG)
    {
        // Return window ownership to the TCG arena clip (VBlank re-applies it
        // whenever all battle window ranges are zero).
        gBattle_WIN0H = 0;
        gBattle_WIN0V = 0;
        gBattle_WIN1H = 0;
        gBattle_WIN1V = 0;
    }

    // Clear blend effects only. Window registers belong to the battle UI and
    // must not be disabled here. The caller owns the textbox reload and must
    // perform it after the message queue/printers are idle; doing it here was
    // the Attach Energy / Drew Cards softlock regression.
    TcgAnim_RestoreBlendOwnership();

    // Never skip restoration on a callback transition: transitions and menus
    // may call this owner while callback2 is already moving between screens.
    TcgRestoreAllActiveSprites();

    // The bench group lives on its own lower-healthbox layer. A full-screen
    // move animation may have hidden or freed its icons/palettes; rebuild the
    // complete group as soon as the animation layer is idle.
    TcgBench_InvalidateVisualCaches();
    UpdateTcgBenchHealthboxes();
    TcgBattle_EnsureHealthboxPriority();
    TcgBattleUi_RestoreBgControl();
    TcgUi_RestoreBattlePalettes();
    TcgBattleUi_UpdateBlend();
}

// H3.94: absolute visibility guarantee at the exact end of a vanilla move
// animation. Whirlwind's script finishes with AnimTask_SlideOffScreen on
// ANIM_TARGET; that task keeps moving x2 until the target is past the screen.
// Restoring earlier (while the animation script was still alive) was
// overwritten by the slide. Controller_DoMoveAnimation calls this only after
// !gAnimScriptActive, so no later task can displace the Active again.
void TcgAnim_EnsureActiveVisible(void)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TCG) || TcgMessage_BattleIsEnding())
        return;

    TcgAnim_RestoreBlendOwnership();
    TcgRestoreAllActiveSprites();
    TcgBench_InvalidateVisualCaches();
    UpdateTcgBenchHealthboxes();
    TcgBattle_EnsureHealthboxPriority();
    TcgBattleUi_RestoreBgControl();
    TcgUi_RestoreBattlePalettes();
    TcgBattleUi_UpdateBlend();
}

// H3.79: the single owner for restoring the interactive battle layer after an
// animation. Call only when the message queue/printer is idle and a menu is
// about to be built; it intentionally rebuilds BG0, its palette and the
// surrounding window fill so freshly printed move/trainer windows cannot be
// left black by a late animation cleanup.
void TcgAnim_RestoreBattleLayer(void)
{
    if (TcgMessage_BattleIsEnding())
        return;
    TcgAnim_RestoreBattleVisuals();
    LoadBattleTextboxAndBackground();
    TcgBattleBg_ApplyLayout();
    FillAroundBattleWindows();
    TcgUi_RestoreBattlePalettes();
    // LoadBattleTextboxAndBackground replaced BG0's tile data/map, including
    // the B_WIN_MSG window block. Rebuild that window so the visible textbox
    // does not keep a black interior/remnant.
    TcgUi_ClearWindowWithBattleFill(B_WIN_MSG);
}

void TcgAnim_RestoreBattleLayerForAnimation(u16 animationId)
{
    if (TcgMessage_BattleIsEnding())
        return;
    TcgAnim_RestoreBattleVisuals();
    if (!TcgAnim_ChangesBackground(animationId))
        return;
    // The animation script normally restores its own background, but a timeout
    // or abort can leave the temporary backdrop in place. Reload only the BG3
    // environment tiles/palette; do NOT reload BG0's textbox map here because
    // TCG owns its live window tilemap and rebuilding it over the active
    // message/trainer interface corrupts the textbox and bottom background row.
    DrawMainBattleBackground();
    TcgBattleBg_ApplyLayout();
    TcgUi_RestoreBattlePalettes();
    TcgUi_ClearWindowWithBattleFill(B_WIN_MSG);
}

bool32 TcgAnim_IsBusy(void)
{
    if (sTcgAnimOwned || sTcgAnimCount != 0)
        return TRUE;
    if (sTcgAnimTaskId < NUM_TASKS
     && gTasks[sTcgAnimTaskId].isActive
     && gTasks[sTcgAnimTaskId].func == Task_TcgAnimQueue)
        return TRUE;
    return FALSE;
}

bool32 TcgAnim_Acquire(void)
{
    if (sTcgAnimOwned || sTcgAnimCount != 0 || gAnimScriptActive)
        return FALSE;
    sTcgAnimOwned = TRUE;
    return TRUE;
}

void TcgAnim_Release(void)
{
    sTcgAnimOwned = FALSE;
}

static bool32 TcgSpecialAnimationActive(void)
{
    if (gBattleSpritesDataPtr == NULL)
        return FALSE;

    for (u8 b = 0; b < gBattlersCount; b++)
    {
        if (gBattleSpritesDataPtr->healthBoxesData[b].specialAnimActive)
            return TRUE;
    }
    return FALSE;
}

bool32 TcgAnim_Request(enum BattlerId battler, u16 animId)
{
    return TcgAnim_RequestPairWithArg(battler, battler, animId, 0);
}

void TcgAnim_StartTablePair(enum BattlerId attacker, enum BattlerId target, u16 animationId)
{
    u16 argument = 0;

    if (target >= gBattlersCount)
        target = attacker;

    // StatsChange is a no-op with argument 0. Use the standard attack-up
    // sparkle for generic Trainer/Power visuals that request it.
    if (animationId == B_ANIM_STATS_CHANGE)
        argument = STAT_ANIM_PLUS1 + STAT_ATK;

    TryHandleLaunchBattleTableAnimation(target, attacker, target, animationId, argument);
}

void TcgField_RefreshVisuals(void)
{
    TcgSanitizeBattleSpecies();

    for (u8 b = 0; b < gBattlersCount; b++)
    {
        struct Pokemon *mon;
        u16 species, hp;
        bool32 switching;

        if (gBattlerPartyIndexes[b] >= PARTY_SIZE)
            continue;

        mon = GetBattlerMon(b);
        species = GetMonData(mon, MON_DATA_SPECIES);
        hp = GetMonData(mon, MON_DATA_HP);

        SyncBattlerStructFromPartyMon(b);

        if (species == SPECIES_NONE || hp == 0)
            continue;
        if (GetBattlerSide(b) == B_SIDE_OPPONENT
         && !gTcgBattleState.opponentActiveRevealed)
            continue;

        switching = (sTcgSwitchSmokeMask & (1u << GetBattlerSide(b))) != 0;
        // The switch task owns reveal order: keep the outgoing mon (or the
        // freshly created incoming sprite during its ball throw) untouched.
        if (!switching
         && gBattlerSpriteIds[b] < MAX_SPRITES
         && gSprites[gBattlerSpriteIds[b]].inUse)
        {
            gSprites[gBattlerSpriteIds[b]].invisible = FALSE;
            gSprites[gBattlerSpriteIds[b]].x2 = 0;
            gSprites[gBattlerSpriteIds[b]].y2 = 0;
        }
        if (!switching
         && gHealthboxSpriteIds[b] < MAX_SPRITES
         && gSprites[gHealthboxSpriteIds[b]].inUse)
        {
            UpdateHealthboxAttribute(gHealthboxSpriteIds[b], mon, HEALTHBOX_ALL);
            if (GetBattlerSide(b) == B_SIDE_PLAYER || gTcgBattleState.opponentActiveRevealed)
                SetHealthboxSpriteVisible(gHealthboxSpriteIds[b]);
        }
    }

    // Palette reload is deferred until the animation's tags are released.
    TcgBattlerVisual_Settle(B_SIDE_PLAYER);
    TcgBattlerVisual_Settle(B_SIDE_OPPONENT);
    UpdateTcgBenchHealthboxes();
}

bool32 TcgAnim_RequestPairWithArg(enum BattlerId attacker, enum BattlerId target, u16 animId, u16 argument)
{
    struct TcgAnimRequest *request;

    if (attacker >= MAX_BATTLERS_COUNT
     || target >= MAX_BATTLERS_COUNT
     || gBattleOutcome != 0
     || gBattleSpritesDataPtr == NULL)
        return FALSE;

    // Fail closed when the queue is full: never silently discard an older
    // request behind the caller's back.
    if (sTcgAnimCount >= TCG_ANIM_QUEUE_SIZE)
        return FALSE;

    request = &sTcgAnimQueue[sTcgAnimTail];
    request->attacker = attacker;
    request->target = target;
    request->animId = animId;
    request->argument = argument;
    request->frames = 0;
    sTcgAnimTail = (sTcgAnimTail + 1) % TCG_ANIM_QUEUE_SIZE;
    sTcgAnimCount++;
    TCG_LOG("[TCG-ANIM] queueReq attacker=%d target=%d anim=%d arg=%d count=%d",
            attacker, target, animId, argument, sTcgAnimCount);

    if (sTcgAnimTaskId < NUM_TASKS
     && gTasks[sTcgAnimTaskId].isActive
     && gTasks[sTcgAnimTaskId].func == Task_TcgAnimQueue)
        return TRUE;

    {
        u8 taskId = CreateTask(Task_TcgAnimQueue, 1);

        if (taskId >= NUM_TASKS || !gTasks[taskId].isActive || gTasks[taskId].func != Task_TcgAnimQueue)
        {
            sTcgAnimTail = (sTcgAnimTail + TCG_ANIM_QUEUE_SIZE - 1) % TCG_ANIM_QUEUE_SIZE;
            sTcgAnimCount--;
            return FALSE;
        }

        sTcgAnimTaskId = taskId;
        gTasks[taskId].data[0] = 0;
        gTasks[taskId].data[1] = 0;
    }

    return TRUE;
}

static void Task_TcgAnimQueue(u8 taskId)
{
    struct TcgAnimRequest request;

    if (sTcgAnimCount == 0)
    {
        sTcgAnimTaskId = TASK_NONE;
        DestroyTask(taskId);
        return;
    }

    if (gMain.callback2 != BattleMainCB2 || !IsBattleAnimScriptIdle())
    {
        sTcgAnimWaitFrames++;
        if (sTcgAnimWaitFrames < TCG_ANIM_MAX_FRAMES)
            return;

        // A broken/foreign animation owner must not block the TCG UI forever.
        // Release its temporary assets and restore the Active before returning
        // control to the menu layer.
#if TCG_DEBUG_LOGS
        TcgAnim_LogActiveOwners("queue-timeout");
#endif
        TcgAnim_ResetForTimeout();
        return;
    }

    request = sTcgAnimQueue[sTcgAnimHead];
    sTcgAnimHead = (sTcgAnimHead + 1) % TCG_ANIM_QUEUE_SIZE;
    sTcgAnimCount--;
    sTcgAnimWaitFrames = 0;

    TCG_LOG("[TCG-ANIM] popReq attacker=%d target=%d anim=%d arg=%d remaining=%d",
            request.attacker, request.target, request.animId, request.argument,
            sTcgAnimCount);
    TryHandleLaunchBattleTableAnimation(request.target, request.attacker,
                                        request.target, request.animId, request.argument);
}

static void TcgSettleBattlerVisual(u8 side)
{
    enum BattlerId battler;
    struct Pokemon *mon;
    u8 spriteId;

    if (side >= NUM_BATTLE_SIDES)
        return;
    if (sTcgSwitchSmokeMask & (1u << side))
        return; // the switch task commits the incoming Active and healthbox

    battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
        ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
    if (battler >= gBattlersCount)
        return;
    if (GetBattlerSide(battler) == B_SIDE_OPPONENT
     && !gTcgBattleState.opponentActiveRevealed)
        return;

    SyncBattlerStructFromPartyMon(battler);
    mon = GetBattlerMon(battler);
    if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE)
        return;

    spriteId = gBattlerSpriteIds[battler];
    if (spriteId < MAX_SPRITES
     && spriteId == gBattleStruct->trainerSlideSpriteIds[battler])
        return; // Never overwrite the rival/player Trainer portrait.

    if (TcgBattlerSpriteIsValid(battler))
    {
        // Reload the palette only after the previous animation has fully
        // released its tags. The sprite already carries paletteNum == battler
        // from its creation; never rewrite palette banks or another sprite.
        BattleLoadMonSpriteGfx(mon, battler);
        gSprites[spriteId].invisible = FALSE;
        gSprites[spriteId].x2 = 0;
        gSprites[spriteId].y2 = 0;
        // Move/table animations use matrix 0 as scratch. The rival Active often
        // owns matrix 0, so a leftover affine matrix makes the sprite render at
        // the wrong position/scale. Restore identity whenever the sprite is at
        // rest (Task_TcgVisualSettle only runs after all animations are idle).
        if (gBattleSpritesDataPtr != NULL
         && gSprites[spriteId].oam.affineMode == ST_OAM_AFFINE_OFF)
            gSprites[spriteId].oam.matrixNum = gBattleSpritesDataPtr->healthBoxesData[battler].matrixNum;
        if (gSprites[spriteId].oam.affineMode != ST_OAM_AFFINE_NORMAL
         || gSprites[spriteId].oam.objMode != ST_OAM_OBJ_NORMAL
         || gSprites[spriteId].affineAnimPaused
         || !TcgSpriteMatrixIsIdentity(gSprites[spriteId].oam.matrixNum))
            ResetSpriteRotScale(spriteId);
    }

    if (gHealthboxSpriteIds[battler] < MAX_SPRITES
     && gSprites[gHealthboxSpriteIds[battler]].inUse)
    {
        UpdateNickInHealthbox(gHealthboxSpriteIds[battler], mon);
        UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], mon, HEALTHBOX_ALL);
    }
}

static void Task_TcgVisualSettle(u8 taskId)
{
    u8 side;

    if (gMain.callback2 != BattleMainCB2 || gMonSpritesGfxPtr == NULL)
    {
        sTcgVisualSettleTaskId = TASK_NONE;
        sTcgVisualSettleMask = 0;
        sTcgVisualSettleFrames = 0;
        DestroyTask(taskId);
        return;
    }

    if (++sTcgVisualSettleFrames < TCG_VISUAL_SETTLE_FRAMES)
        return;
    // A delayed settle is a post-animation palette/visibility refresh. Never
    // run it over an active move/table/special animation: replaying the
    // battler palette and zeroing x2/y2 mid-move can flash or snap the moving
    // Active's own sprite for a frame. Wait until the animation layer is idle.
    if (gAnimScriptActive || TcgAnim_IsBusy() || TcgSpecialAnimationActive()
     || !IsBattleAnimScriptIdle() || gBattleControllerExecFlags != 0)
        return;

    for (side = 0; side < NUM_BATTLE_SIDES; side++)
    {
        if (sTcgVisualSettleMask & (1u << side))
        {
            TcgSettleBattlerVisual(side);
#if TCG_DEBUG_LOGS
            TcgDebugLogActivePos("settle", GetBattlerAtPosition(side == B_SIDE_PLAYER
                ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT));
#endif
        }
    }

    TcgBench_InvalidateVisualCaches();
    UpdateTcgBenchHealthboxes();
    sTcgVisualSettleTaskId = TASK_NONE;
    sTcgVisualSettleMask = 0;
    sTcgVisualSettleFrames = 0;
    DestroyTask(taskId);
}

void TcgBattlerVisual_Settle(u8 side)
{
    u8 taskId;

    if (side >= NUM_BATTLE_SIDES)
        return;
    if (gMain.callback2 != BattleMainCB2 || gMonSpritesGfxPtr == NULL)
        return;

    sTcgVisualSettleMask |= 1u << side;
    sTcgVisualSettleFrames = 0;

    if (sTcgVisualSettleTaskId < NUM_TASKS
     && gTasks[sTcgVisualSettleTaskId].isActive
     && gTasks[sTcgVisualSettleTaskId].func == Task_TcgVisualSettle)
        return;

    taskId = CreateTask(Task_TcgVisualSettle, 1);
    if (taskId >= NUM_TASKS
     || !gTasks[taskId].isActive
     || gTasks[taskId].func != Task_TcgVisualSettle)
    {
        // No task slot: settle immediately rather than waiting forever.
        for (side = 0; side < NUM_BATTLE_SIDES; side++)
        {
            if (sTcgVisualSettleMask & (1u << side))
                TcgSettleBattlerVisual(side);
        }
        sTcgVisualSettleMask = 0;
        sTcgVisualSettleFrames = 0;
        sTcgVisualSettleTaskId = TASK_NONE;
        return;
    }

    sTcgVisualSettleTaskId = taskId;
}

u8 TcgEnergy_GetAnimation(u8 energyType)
{
    // One self-contained type map for player and rival. It deliberately avoids
    // StatsChange, whose BG1/OBJ-window setup can outlive an AI action.
    static const u8 sEnergyAnimations[NUM_ENERGY_TYPES + 1] = {
        [ENERGY_GRASS]     = B_ANIM_INGRAIN_HEAL,
        [ENERGY_FIRE]      = B_ANIM_BEAK_BLAST_SETUP,
        [ENERGY_WATER]     = B_ANIM_AQUA_RING_HEAL,
        [ENERGY_LIGHTNING] = B_ANIM_TOTEM_FLARE,
        [ENERGY_PSYCHIC]   = B_ANIM_MAGIC_ROOM,
        [ENERGY_FIGHTING]  = B_ANIM_FOCUS_PUNCH_SETUP,
        [ENERGY_DARKNESS]  = B_ANIM_SMOKEBALL_ESCAPE,
        [ENERGY_METAL]     = B_ANIM_PROTECTED_ITSELF,
        [ENERGY_COLORLESS] = B_ANIM_SIMPLE_HEAL,
        [NUM_ENERGY_TYPES] = B_ANIM_SALT_CURE_DAMAGE, // Dragon visual (reserved)
    };

    if (energyType > NUM_ENERGY_TYPES)
        return B_ANIM_SIMPLE_HEAL;
    return sEnergyAnimations[energyType];
}

static void Task_TcgEnergySettle(u8 taskId)
{
    u8 side;

    if (gMain.callback2 != BattleMainCB2 || gMonSpritesGfxPtr == NULL)
    {
        sTcgEnergySettleTaskId = TASK_NONE;
        sTcgEnergySettleMask = 0;
        sTcgEnergySettleFrames = 0;
        DestroyTask(taskId);
        return;
    }

    // Give the queued animation time to start before checking idle state.
    if (++sTcgEnergySettleFrames < 2)
        return;

    if (TcgAnim_IsBusy() || !IsBattleAnimScriptIdle())
    {
        if (sTcgEnergySettleFrames < TCG_ENERGY_SETTLE_MAX_FRAMES)
            return;

        // Timeout: abort the stuck animation owner, release temporary
        // tiles/palettes and restore Active sprites/Bench/palettes instead of
        // letting a foreign animation block the settle forever.
        TCG_LOG("[TCG-ENERGY] settleTimeout mask=%02X frames=%d animBusy=%d idle=%d active=%d visual=%d sound=%d",
                sTcgEnergySettleMask, sTcgEnergySettleFrames, TcgAnim_IsBusy(),
                IsBattleAnimScriptIdle(), gAnimScriptActive,
                gAnimVisualTaskCount, gAnimSoundTaskCount);
#if TCG_DEBUG_LOGS
        TcgAnim_LogActiveOwners("energy-timeout");
#endif
        TcgAnim_ResetForTimeout();
        return;
    }

    TCG_LOG("[TCG-ENERGY] settleDone mask=%02X frames=%d",
            sTcgEnergySettleMask, sTcgEnergySettleFrames);
    for (side = 0; side < NUM_BATTLE_SIDES; side++)
    {
        if (sTcgEnergySettleMask & (1u << side))
        {
            TcgBattlerVisual_Settle(side);
            // Some Energy animations (notably the old SmokeBallEscape) could
            // leave the battler hidden; the attach must always end visible.
            TcgBattlerVisual_ForceVisible(side);
        }
    }

    TcgBench_InvalidateVisualCaches();
    UpdateTcgBenchHealthboxes();
    sTcgEnergySettleTaskId = TASK_NONE;
    sTcgEnergySettleMask = 0;
    sTcgEnergySettleFrames = 0;
    DestroyTask(taskId);
}

static void TcgEnergy_StartThemedAnimation(u8 side, u16 animationId, u16 argument)
{
    enum BattlerId battler;
    u8 taskId;

    if (side >= NUM_BATTLE_SIDES)
        return;

    battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
        ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
    if (battler >= gBattlersCount)
        return;

    if (!TcgAnim_RequestPairWithArg(battler, battler, animationId, argument))
    {
        TCG_LOG("[TCG-ENERGY] requestFailed side=%d battler=%d anim=%d arg=%d active=%d visual=%d sound=%d",
                side, battler, animationId, argument, gAnimScriptActive,
                gAnimVisualTaskCount, gAnimSoundTaskCount);
        TcgBattlerVisual_Settle(side);
        return;
    }

    TCG_LOG("[TCG-ENERGY] requestQueued side=%d battler=%d anim=%d arg=%d",
            side, battler, animationId, argument);

    sTcgEnergySettleMask |= 1u << side;
    sTcgEnergySettleFrames = 0;

    if (sTcgEnergySettleTaskId < NUM_TASKS
     && gTasks[sTcgEnergySettleTaskId].isActive
     && gTasks[sTcgEnergySettleTaskId].func == Task_TcgEnergySettle)
        return;

    taskId = CreateTask(Task_TcgEnergySettle, 1);
    if (taskId >= NUM_TASKS
     || !gTasks[taskId].isActive
     || gTasks[taskId].func != Task_TcgEnergySettle)
    {
        for (side = 0; side < NUM_BATTLE_SIDES; side++)
        {
            if (sTcgEnergySettleMask & (1u << side))
                TcgBattlerVisual_Settle(side);
        }
        sTcgEnergySettleMask = 0;
        sTcgEnergySettleFrames = 0;
        sTcgEnergySettleTaskId = TASK_NONE;
        return;
    }

    sTcgEnergySettleTaskId = taskId;
}

void TcgEnergy_PlayAttachAnimation(u8 side, u8 slot, u8 energyType)
{
    if (side >= NUM_BATTLE_SIDES)
        return;

    TCG_LOG("[TCG-ENERGY] attachAnim side=%d slot=%d type=%d anim=%d",
            side, slot, energyType, TcgEnergy_GetAnimation(energyType));

    // Bench slots have no full battler sprite. Bounce only that slot's icon and
    // HP label; never the shared Bench frame or the visible Active.
    if (slot > 0)
    {
        TcgBench_PlaySlotFeedback(side, slot);
        return;
    }

    TcgEnergy_StartThemedAnimation(side, TcgEnergy_GetAnimation(energyType), 0);
}

void TcgEnergy_PlayGenerateAnimation(u8 side, u8 energyType)
{
    // Use the same type-themed table as attachment. The old fixed TotemFlare
    // was queued before the turn message but was not a reliable visible
    // announcement on the active battler in every turn-start context.
    if (energyType >= NUM_ENERGY_TYPES)
        energyType = ENERGY_COLORLESS;
    TcgEnergy_StartThemedAnimation(side, TcgEnergy_GetAnimation(energyType), 0);
}

bool32 TcgAnim_ChangesBackground(u16 animId)
{
    switch (animId)
    {
    case B_ANIM_RAIN_CONTINUES:
    case B_ANIM_SUN_CONTINUES:
    case B_ANIM_SANDSTORM_CONTINUES:
    case B_ANIM_HAIL_CONTINUES:
    case B_ANIM_SNOW_CONTINUES:
    case B_ANIM_FOG_CONTINUES:
    case B_ANIM_RESTORE_BG:
    case B_ANIM_TRICK_ROOM:
    case B_ANIM_WONDER_ROOM:
    case B_ANIM_MAGIC_ROOM:
    case B_ANIM_SWAMP:
    case B_ANIM_SEA_OF_FIRE:
    case B_ANIM_RAINBOW:
    case B_ANIM_TAILWIND:
    case B_ANIM_ZMOVE_ACTIVATE:
    case B_ANIM_ULTRA_BURST:
    case B_ANIM_MAX_SET_WEATHER:
    case B_ANIM_TOTEM_FLARE:
    case B_ANIM_BEAK_BLAST_SETUP:
    case B_ANIM_MEGA_EVOLUTION:
    case B_ANIM_PRIMAL_REVERSION:
    case B_ANIM_STRONG_WINDS:
        return TRUE;
    default:
        return FALSE;
    }
}

static bool32 TcgBattlerSpriteIsValid(enum BattlerId battler)
{
    u8 spriteId;
    enum BattlerPosition position;

    if (gMonSpritesGfxPtr == NULL)
        return FALSE;

    spriteId = gBattlerSpriteIds[battler];
    if (spriteId >= MAX_SPRITES || !gSprites[spriteId].inUse)
        return FALSE;

    // A stale gBattlerSpriteIds slot can be reused by a trainer, an animation
    // or a healthbox. Copying a 64x64 mon picture into that sprite would
    // overwrite neighbouring OBJ tiles (the black fire/trainer corruption).
    if (gSprites[spriteId].data[0] != battler)
        return FALSE;

    position = GetBattlerPosition(battler);
    if (gSprites[spriteId].images != gMonSpritesGfxPtr->frameImages[position])
        return FALSE;

    if (gSprites[spriteId].oam.paletteNum != battler)
        return FALSE;

    return TRUE;
}

void TcgBattlerVisual_SwitchChange(u8 side)
{
    enum BattlerId battler;
    struct Pokemon *mon;
    u8 spriteId;

    if (side >= NUM_BATTLE_SIDES)
        return;

    battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
        ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
    if (battler >= gBattlersCount)
        return;

    // TCG invariant shared by every caller: the Active is party[0]. This also
    // protects the direct TcgField_PlayBasic() path.
    gBattlerPartyIndexes[battler] = 0;
    SyncBattlerStructFromPartyMon(battler);
    mon = GetBattlerMon(battler);

    // The hand/party menu frees the battle sprite buffers. The reshow path
    // rebuilds the sprite from the swapped party, so there is nothing to
    // commit while the battle screen is not running.
    if (gMain.callback2 != BattleMainCB2 || gMonSpritesGfxPtr == NULL)
        return;

    if (TcgBattlerSpriteIsValid(battler))
    {
        TcgHpBarAnim_CancelBattler(battler);
        // Use the exact evolution path: decompress the new species into the
        // EWRAM frame buffer, copy frame 0 to the existing OAM tiles, load the
        // OBJ palette and restart the sprite animation at frame 0. This is the
        // operation that already works for B_ANIM_FORM_CHANGE. It never writes
        // paletteNum or another sprite's palette bank.
        BattleLoadMonSpriteGfx(mon, battler);
        HandleSpeciesGfxDataChange(battler, battler, SPECIES_GFX_CHANGE_FORM_CHANGE_INSTANT);

        // A switch is not a Transform. Do not leave transform state behind.
        if (gBattleSpritesDataPtr != NULL)
            gBattleSpritesDataPtr->battlerData[battler].transformSpecies = SPECIES_NONE;

        spriteId = gBattlerSpriteIds[battler];
        if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
        {
            gSprites[spriteId].data[2] = GetMonData(mon, MON_DATA_SPECIES);
            gSprites[spriteId].invisible = FALSE;
            gSprites[spriteId].x2 = 0;
            gSprites[spriteId].y2 = 0;
        }
    }
    else
    {
        // Never DMA into a stale/reused sprite. If the slot still holds the
        // battler's own 64x64 image (only the palette binding is wrong), free
        // that sprite; otherwise leave the trainer/animation sprite untouched.
        spriteId = gBattlerSpriteIds[battler];
        if (spriteId < MAX_SPRITES
         && gSprites[spriteId].inUse
         && gSprites[spriteId].data[0] == battler
         && gSprites[spriteId].images == gMonSpritesGfxPtr->frameImages[GetBattlerPosition(battler)])
        {
            FreeSpriteOamMatrix(&gSprites[spriteId]);
            DestroySprite(&gSprites[spriteId]);
        }

        gBattlerSpriteIds[battler] = MAX_SPRITES;
        CreateBattlerSprite(battler);
        spriteId = gBattlerSpriteIds[battler];
        if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
            gSprites[spriteId].invisible = FALSE;
    }

    if (gHealthboxSpriteIds[battler] < MAX_SPRITES
     && gSprites[gHealthboxSpriteIds[battler]].inUse)
    {
        UpdateNickInHealthbox(gHealthboxSpriteIds[battler], mon);
        UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], mon, HEALTHBOX_ALL);
        // H3.69: the retreat hold hides the outgoing healthbox; every commit
        // path (normal send-out, TcgAnim_Reset, reshow fallback) must leave
        // the incoming Active's healthbox visible again.
        SetHealthboxSpriteVisible(gHealthboxSpriteIds[battler]);
    }
    UpdateTcgBenchHealthboxes();

    // B_ANIM_SMOKEBALL_ESCAPE ends with `invisible ANIM_ATTACKER`. Any path
    // that commits the switch must leave the incoming Pokémon visible.
    TcgBattlerVisual_ForceVisible(side);
#if TCG_DEBUG_LOGS
    TcgDebugLogActivePos("switch-change", battler);
#endif
}

// H3.69: split a switch into its two presentation halves. Holding after the
// return-to-ball animation lets Retreat keep the outgoing Active alone during
// "<old>, that's enough! Come back!" and release the send-out exactly when the
// caller shows "Go! <new>!". Any other switch path never sets the hold mask,
// so its transition remains the original single-shot sequence.
void TcgBattlerVisual_HoldSwitchAfterReturn(u8 side)
{
    if (side < NUM_BATTLE_SIDES)
        sTcgSwitchHoldMask |= 1u << side;
}

void TcgBattlerVisual_ReleaseSwitch(u8 side)
{
    if (side < NUM_BATTLE_SIDES)
        sTcgSwitchHoldMask &= ~(1u << side);
}

bool32 TcgBattlerVisual_IsSwitchHeld(u8 side)
{
    return side < NUM_BATTLE_SIDES && (sTcgSwitchHoldMask & (1u << side)) != 0;
}

void TcgBattlerVisual_PlaySwitchTransition(u8 side)
{
    u8 taskId;

    if (side >= NUM_BATTLE_SIDES)
        return;

    if (gMain.callback2 != BattleMainCB2 || gMonSpritesGfxPtr == NULL)
    {
        // No battle screen to animate; the reshow path owns the sprite. Commit
        // anyway so the current battle state and healthbox are already new.
        TcgBattlerVisual_SwitchChange(side);
        TcgBattlerVisual_ForceVisible(side);
        return;
    }

    sTcgSwitchSmokeMask |= 1u << side;
    // A new request for this side always starts from the return half.
    sTcgSwitchSentMask &= ~(1u << side);
    if (sTcgSwitchSmokeTaskId < NUM_TASKS
     && gTasks[sTcgSwitchSmokeTaskId].isActive
     && gTasks[sTcgSwitchSmokeTaskId].func == Task_TcgSwitchSmoke)
        return;

    sTcgSwitchSmokeFrames = 0;
    sTcgSwitchSmokePhase = 0;
    taskId = CreateTask(Task_TcgSwitchSmoke, 1);
    if (taskId >= NUM_TASKS
     || !gTasks[taskId].isActive
     || gTasks[taskId].func != Task_TcgSwitchSmoke)
    {
        // Task table exhausted: never leave the old sprite because the smoke
        // could not be scheduled. Commit every pending side immediately.
        for (side = 0; side < NUM_BATTLE_SIDES; side++)
        {
            if (sTcgSwitchSmokeMask & (1u << side))
            {
                TcgBattlerVisual_SwitchChange(side);
                TcgBattlerVisual_ForceVisible(side);
            }
        }
        sTcgSwitchSmokeTaskId = TASK_NONE;
        sTcgSwitchSmokeMask = 0;
        sTcgSwitchSmokeFrames = 0;
        sTcgSwitchSmokePhase = 0;
        sTcgSwitchHoldMask = 0;
        sTcgSwitchSentMask = 0;
        return;
    }

    sTcgSwitchSmokeTaskId = taskId;
}

static void Task_TcgSwitchSmoke(u8 taskId)
{
    u8 side;

    if (gMain.callback2 != BattleMainCB2 || gMonSpritesGfxPtr == NULL)
    {
        for (side = 0; side < NUM_BATTLE_SIDES; side++)
        {
            if (sTcgSwitchSmokeMask & (1u << side))
            {
                TcgBattlerVisual_SwitchChange(side);
                TcgBattlerVisual_ForceVisible(side);
            }
        }
        sTcgSwitchSmokeTaskId = TASK_NONE;
        sTcgSwitchSmokeMask = 0;
        sTcgSwitchSmokeFrames = 0;
        sTcgSwitchSmokePhase = 0;
        sTcgSwitchHoldMask = 0;
        sTcgSwitchSentMask = 0;
        DestroyTask(taskId);
        return;
    }

    sTcgSwitchSmokeFrames++;

    switch (sTcgSwitchSmokePhase)
    {
    case 0:
        // Never launch a special animation on top of another owner. Wait for
        // the general/special animation layer to become idle first.
        if ((TcgAnim_IsBusy() || TcgSpecialAnimationActive() || gAnimScriptActive
          || !IsBattleAnimScriptIdle())
         && sTcgSwitchSmokeFrames < TCG_SWITCH_SMOKE_MAX_FRAMES)
            return;
        if (TcgAnim_IsBusy() || TcgSpecialAnimationActive() || gAnimScriptActive
         || !IsBattleAnimScriptIdle())
        {
            TcgAnim_ResetForTimeout();
            return;
        }

        // Vanilla return-to-ball animation. This is a SPECIAL animation, so it
        // must be launched through InitAndLaunchSpecialAnimation(); the general
        // TCG queue would index the general table and play SubstituteFade.
        for (side = 0; side < NUM_BATTLE_SIDES; side++)
        {
            enum BattlerId battler;

            if (!(sTcgSwitchSmokeMask & (1u << side)))
                continue;

            battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
                ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
            if (battler < gBattlersCount)
            {
                InitAndLaunchSpecialAnimation(battler, battler, battler,
                    side == B_SIDE_PLAYER
                        ? B_ANIM_SWITCH_OUT_PLAYER_MON
                        : B_ANIM_SWITCH_OUT_OPPONENT_MON);
            }
        }
        sTcgSwitchSmokePhase = 1;
        sTcgSwitchSmokeFrames = 0;
        return;

    case 1:
        // Wait for the return animation, then commit the incoming species and
        // launch the vanilla Poké Ball send-out (also a SPECIAL animation).
        if ((TcgSpecialAnimationActive() || TcgAnim_IsBusy() || !IsBattleAnimScriptIdle())
         && sTcgSwitchSmokeFrames < TCG_SWITCH_SMOKE_MAX_FRAMES)
            return;
        if (TcgSpecialAnimationActive() || TcgAnim_IsBusy() || !IsBattleAnimScriptIdle())
        {
            // The special animation outlived its budget. The timeout reset
            // releases temporary assets, clears specialAnimActive, commits
            // every pending side and forces the incoming sprite visible.
            TcgAnim_ResetForTimeout();
            return;
        }

        {
            bool32 waitingForRelease = FALSE;

            for (side = 0; side < NUM_BATTLE_SIDES; side++)
            {
                enum BattlerId battler;
                u8 oldSpriteId;
                struct Pokemon *mon;

                if (!(sTcgSwitchSmokeMask & (1u << side)))
                    continue;
                if (sTcgSwitchSentMask & (1u << side))
                    continue;

                battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
                    ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
                if (battler >= gBattlersCount)
                    continue;

                // Vanilla return-to-ball completion: free the outgoing sprite
                // and hide its healthbox. This is the end of H3.69 phase 1;
                // with a hold set the incoming Active is not drawn yet.
                oldSpriteId = gBattlerSpriteIds[battler];
                if (oldSpriteId < MAX_SPRITES && gSprites[oldSpriteId].inUse)
                {
                    FreeSpriteOamMatrix(&gSprites[oldSpriteId]);
                    DestroySprite(&gSprites[oldSpriteId]);
                }
                gBattlerSpriteIds[battler] = MAX_SPRITES;
                if (!IsOnPlayerSide(battler))
                    HideBattlerShadowSprite(battler);
                if (gHealthboxSpriteIds[battler] < MAX_SPRITES)
                    SetHealthboxSpriteInvisible(gHealthboxSpriteIds[battler]);

                if (sTcgSwitchHoldMask & (1u << side))
                {
                    waitingForRelease = TRUE;
                    continue;
                }

                // Phase 2: run the same send-out routine used by
                // CONTROLLER_SWITCHINANIM. B_ANIM_BALL_THROW is a catching
                // throw from the player trainer position; it is not the
                // send-out.
                gBattleResources->bufferA[battler][1] = 0;
                mon = GetBattlerMon(battler);
                BattleLoadMonSpriteGfx(mon, battler);
                StartSendOutAnim(battler, FALSE, FALSE, FALSE);
                sTcgSwitchSentMask |= 1u << side;
            }

            if (waitingForRelease)
            {
                // Keep the task alive without invoking the frame budget: the
                // hold is released by the retreat presentation, not by a timer.
                sTcgSwitchSmokeFrames = 0;
                return;
            }
        }
        sTcgSwitchSmokePhase = 2;
        sTcgSwitchSmokeFrames = 0;
        return;

    case 2:
    {
        bool32 ballActive = FALSE;

        if (gBattleSpritesDataPtr != NULL)
        {
            for (u8 s = 0; s < NUM_BATTLE_SIDES; s++)
            {
                enum BattlerId b;

                if (!(sTcgSwitchSmokeMask & (1u << s)))
                    continue;
                b = GetBattlerAtPosition(s == B_SIDE_PLAYER
                    ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
                if (b < gBattlersCount
                 && gBattleSpritesDataPtr->healthBoxesData[b].ballAnimActive)
                {
                    ballActive = TRUE;
                    break;
                }
            }
        }

        if ((ballActive || TcgSpecialAnimationActive() || TcgAnim_IsBusy()
          || !IsBattleAnimScriptIdle())
         && sTcgSwitchSmokeFrames < TCG_SWITCH_SMOKE_MAX_FRAMES)
            return;
        if (ballActive || TcgSpecialAnimationActive() || TcgAnim_IsBusy()
         || !IsBattleAnimScriptIdle())
        {
            TcgAnim_ResetForTimeout();
            return;
        }

        for (side = 0; side < NUM_BATTLE_SIDES; side++)
        {
            enum BattlerId battler;

            if (!(sTcgSwitchSmokeMask & (1u << side)))
                continue;

            battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
                ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
            if (battler >= gBattlersCount)
                continue;

            // Finish the controller-side send-out bookkeeping that
            // BtlController_HandleSwitchInTryShinyAnim() normally performs.
            if (gBattleControllerData[battler] < MAX_SPRITES
             && gSprites[gBattleControllerData[battler]].inUse)
                DestroySprite(&gSprites[gBattleControllerData[battler]]);
            if (!IsOnPlayerSide(battler))
                SetBattlerShadowSpriteCallback(battler,
                    GetMonData(GetBattlerMon(battler), MON_DATA_SPECIES));
            if (gHealthboxSpriteIds[battler] < MAX_SPRITES)
                SetHealthboxSpriteVisible(gHealthboxSpriteIds[battler]);

            TcgBattlerVisual_SwitchChange(side);
            TcgBattlerVisual_ForceVisible(side);

            // AUTO BATTLES must not leave an idle bounce behind: if this battler
            // is KO'd during the opponent's turn, the bounce task keeps resetting
            // y2 and freezes the faint slide.
            if (battler < gBattlersCount
             && !ChallengeMenu_IsAutoBattleActive()
             && IsBattlerAlive(battler))
                DoBounceEffect(battler, BOUNCE_MON, 7, 1);
        }
        sTcgSwitchSmokeTaskId = TASK_NONE;
        sTcgSwitchSmokeMask = 0;
        sTcgSwitchSmokeFrames = 0;
        sTcgSwitchSmokePhase = 0;
        sTcgSwitchHoldMask = 0;
        sTcgSwitchSentMask = 0;
        DestroyTask(taskId);
        return;
    }
    }
}

void TcgBattlerVisual_Refresh(u8 side, u8 mode)
{
    enum BattlerId battler;
    struct Pokemon *mon;
    u8 spriteId;

    if (side >= NUM_BATTLE_SIDES)
        return;

    battler = GetBattlerAtPosition(side == B_SIDE_PLAYER
        ? B_POSITION_PLAYER_LEFT : B_POSITION_OPPONENT_LEFT);
    if (battler >= gBattlersCount)
        return;

    SyncBattlerStructFromPartyMon(battler);
    if (GetBattlerSide(battler) == B_SIDE_OPPONENT
     && !gTcgBattleState.opponentActiveRevealed)
        return;
    if (mode == TCG_VISUAL_EVOLVE || mode == TCG_VISUAL_DEVOLVE)
        TcgClearBattlerEffects(battler);
    mon = GetBattlerMon(battler);

    // The hand/party menu frees the battle sprite buffers. If we are not on
    // the battle screen yet, only the evolution animation is meaningful;
    // CompleteWhenUsedHand()/reshow rebuild the sprite from the swapped party.
    if (gMain.callback2 != BattleMainCB2 || gMonSpritesGfxPtr == NULL)
    {
        if (mode == TCG_VISUAL_EVOLVE || mode == TCG_VISUAL_DEVOLVE)
            TcgAnim_Request(battler, B_ANIM_FORM_CHANGE);
        return;
    }

    // Refresh the staged graphics/palette and visibility. A switch uses
    // TcgBattlerVisual_SwitchChange() instead, which also commits the OAM tiles
    // through the evolution routine; evolution commits them via its animation.
    // Only DMA tiles into the battler's own live sprite; if the cached slot was
    // reused by an animation/healthbox, copying the 64x64 picture would
    // overwrite neighbouring OBJ tiles. Rebuild a missing battler sprite instead.
    if (TcgBattlerSpriteIsValid(battler))
    {
        spriteId = gBattlerSpriteIds[battler];
        BattleLoadMonSpriteGfx(mon, battler);
        // Load the palette and the OAM tiles synchronously. Waiting for
        // B_ANIM_FORM_CHANGE made the result race against the animation queue:
        // the palette could update while the old species tiles stayed visible.
        if (mode == TCG_VISUAL_EVOLVE || mode == TCG_VISUAL_DEVOLVE)
            HandleSpeciesGfxDataChange(battler, battler, SPECIES_GFX_CHANGE_FORM_CHANGE_INSTANT);
        gSprites[spriteId].invisible = FALSE;
        gSprites[spriteId].x2 = 0;
        gSprites[spriteId].y2 = 0;
    }
    else if (mode == TCG_VISUAL_EVOLVE || mode == TCG_VISUAL_DEVOLVE)
    {
        spriteId = gBattlerSpriteIds[battler];
        if (spriteId < MAX_SPRITES
         && gSprites[spriteId].inUse
         && gSprites[spriteId].data[0] == battler
         && gSprites[spriteId].images == gMonSpritesGfxPtr->frameImages[GetBattlerPosition(battler)])
        {
            FreeSpriteOamMatrix(&gSprites[spriteId]);
            DestroySprite(&gSprites[spriteId]);
        }
        gBattlerSpriteIds[battler] = MAX_SPRITES;
        BattleLoadMonSpriteGfx(mon, battler);
        CreateBattlerSprite(battler);
        spriteId = gBattlerSpriteIds[battler];
        if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse)
        {
            StartSpriteAnim(&gSprites[spriteId], 0);
            gSprites[spriteId].invisible = FALSE;
            gSprites[spriteId].x2 = 0;
            gSprites[spriteId].y2 = 0;
        }
    }

    if (gHealthboxSpriteIds[battler] < MAX_SPRITES
     && gSprites[gHealthboxSpriteIds[battler]].inUse)
    {
        UpdateNickInHealthbox(gHealthboxSpriteIds[battler], mon);
        UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], mon, HEALTHBOX_ALL);
        // H3.69: the retreat hold hides the outgoing healthbox; every commit
        // path (normal send-out, TcgAnim_Reset, reshow fallback) must leave
        // the incoming Active's healthbox visible again.
        SetHealthboxSpriteVisible(gHealthboxSpriteIds[battler]);
    }
    UpdateTcgBenchHealthboxes();

    if (mode == TCG_VISUAL_EVOLVE || mode == TCG_VISUAL_DEVOLVE)
        TcgAnim_Request(battler, B_ANIM_FORM_CHANGE);
}
