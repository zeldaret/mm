/*
 * File: z_en_light.c
 * Overlay: ovl_En_Light
 * Description: Crackling burning flame or candle flame, with point light and no collision.
 */

#include "z_en_light.h"

#include "ultra64.h"
#include "libc64/qrand.h"

#include "gfx.h"
#include "gfx_setupdl.h"
#include "sfx.h"
#include "sys_matrix.h"
#include "z64play.h"

#include "global.h"
#include "assets/objects/gameplay_keep/gameplay_keep.h"

#define FLAGS 0x00000000

void EnLight_Init(Actor* thisx, PlayState* play);
void EnLight_Destroy(Actor* thisx, PlayState* play);
void EnLight_Update(Actor* thisx, PlayState* play);
void EnLight_Draw(Actor* thisx, PlayState* play);

void EnLight_Update_ToggleFlame(Actor* thisx, PlayState* play);

ActorProfile En_Light_Profile = {
    /**/ ACTOR_EN_LIGHT,
    /**/ ACTORCAT_ITEMACTION,
    /**/ FLAGS,
    /**/ GAMEPLAY_KEEP,
    /**/ sizeof(EnLight),
    /**/ EnLight_Init,
    /**/ EnLight_Destroy,
    /**/ EnLight_Update,
    /**/ EnLight_Draw,
};

typedef struct FlameParams {
    /* 0x0 */ Color_RGBA8 primColor;
    /* 0x4 */ Color_RGB8 envColor;
    /* 0x7 */ u8 scale;
} FlameParams; // size = 0x8

FlameParams sFlameParams[] = {
    { { 255, 200, 0, 255 }, { 255, 0, 0 }, 75 },     //
    { { 255, 235, 175, 255 }, { 255, 0, 0 }, 75 },   // mirrored
    { { 0, 170, 255, 255 }, { 0, 0, 255 }, 75 },     //
    { { 170, 255, 0, 255 }, { 0, 150, 0 }, 75 },     // mirrored
    { { 255, 200, 0, 255 }, { 255, 0, 0 }, 40 },     //
    { { 255, 200, 0, 255 }, { 255, 0, 0 }, 75 },     // mirrored
    { { 170, 255, 0, 255 }, { 0, 150, 0 }, 75 },     //
    { { 0, 170, 255, 255 }, { 0, 0, 255 }, 75 },     // mirrored
    { { 255, 0, 170, 255 }, { 200, 0, 0 }, 75 },     //
    { { 255, 255, 170, 255 }, { 255, 50, 0 }, 75 },  // mirrored
    { { 255, 255, 170, 255 }, { 255, 255, 0 }, 75 }, //
    { { 255, 255, 170, 255 }, { 100, 255, 0 }, 75 }, // mirrored
    { { 255, 170, 255, 255 }, { 255, 0, 100 }, 75 }, //
    { { 255, 170, 255, 255 }, { 100, 0, 255 }, 75 }, // mirrored
    { { 170, 255, 255, 255 }, { 0, 0, 255 }, 75 },   //
    { { 170, 255, 255, 255 }, { 0, 150, 255 }, 75 }, // mirrored
};

void EnLight_Init(Actor* thisx, PlayState* play) {
    s32 pad;
    EnLight* this = (EnLight*)thisx;

    if (!ENLIGHT_IS_POINT_LIGHT_DISABLED(&this->actor)) {
        // The credits check may be a leftover from Ocarina of Time.
        if ((gSaveContext.gameMode == GAMEMODE_END_CREDITS) || ENLIGHT_IS_FLAME_NOT_DRAWN(&this->actor)) {
            Lights_PointNoGlowSetInfo(&this->lightInfo, this->actor.world.pos.x,
                                      (ENLIGHT_IS_CANDLE_FLAME(&this->actor) ? 1 : 40) + (s32)this->actor.world.pos.y,
                                      this->actor.world.pos.z, 255, 255, 180, -1);
        } else {
            Lights_PointGlowSetInfo(&this->lightInfo, this->actor.world.pos.x,
                                    (ENLIGHT_IS_CANDLE_FLAME(&this->actor) ? 1 : 40) + (s32)this->actor.world.pos.y,
                                    this->actor.world.pos.z, 255, 255, 180, -1);
        }
        this->lightNode = LightContext_InsertLight(play, &play->lightCtx, &this->lightInfo);
    }

    Actor_SetScale(&this->actor, sFlameParams[ENLIGHT_GET_TYPE(&this->actor)].scale * 0.0001f);

    this->timer = (s8)(Rand_ZeroOne() * 255.0f);

    if (ENLIGHT_SWITCH_FLAG_TOGGLES_FLAME(&this->actor)) {
        this->actor.update = EnLight_Update_ToggleFlame;
        if (ENLIGHT_SWITCH_FLAG_ON_LIGHTS_FLAME(&this->actor) &&
            Flags_GetSwitch(play, ENLIGHT_SWITCH_FLAG(&this->actor))) {
            Actor_SetScale(&this->actor, 0.0f);
        }
    } else if (ENLIGHT_IS_FLAME_NOT_DRAWN(&this->actor)) {
        this->actor.draw = NULL;
    }
}

void EnLight_Destroy(Actor* thisx, PlayState* play) {
    EnLight* this = (EnLight*)thisx;

    if (!ENLIGHT_IS_POINT_LIGHT_DISABLED(&this->actor)) {
        LightContext_RemoveLight(play, &play->lightCtx, this->lightNode);
    }
}

/**
 * Updates location and flame animation timer.
 */
void EnLight_UpdatePosRot(EnLight* this, PlayState* play) {
    // update yaw for billboard effect
    this->actor.shape.rot.y = BINANG_ROT180(Camera_GetCamDirYaw(GET_ACTIVE_CAM(play)));

    if (this->actor.parent != NULL) {
        Math_Vec3f_Copy(&this->actor.world.pos, &this->actor.parent->world.pos);
        this->actor.world.pos.y += 17.0f;
    }

    this->timer++;
}

void EnLight_Update(Actor* thisx, PlayState* play) {
    EnLight* this = (EnLight*)thisx;

    if (!ENLIGHT_IS_POINT_LIGHT_DISABLED(&this->actor)) {
        FlameParams* flameParams = &sFlameParams[ENLIGHT_GET_TYPE(&this->actor)];
        f32 intensity = (Rand_ZeroOne() * 0.5f) + 0.5f;
        s32 radius = ENLIGHT_IS_CANDLE_FLAME(&this->actor) ? 100 : ENLIGHT_IS_FLAME_NOT_DRAWN(&this->actor) ? 730 : 300;

        Lights_PointSetColorAndRadius(&this->lightInfo, (flameParams->primColor.r * intensity),
                                      (flameParams->primColor.g * intensity), (flameParams->primColor.b * intensity),
                                      radius);
    }

    EnLight_UpdatePosRot(this, play);

    if (!ENLIGHT_IS_CANDLE_FLAME(&this->actor) && !ENLIGHT_IS_POINT_LIGHT_DISABLED(&this->actor)) {
        Actor_PlaySfx(&this->actor, NA_SE_EV_TORCH - SFX_FLAG);
    }
}

/**
 * Actor.update function for instances with flames that can be toggled by a bound switch flag state.
 */
void EnLight_Update_ToggleFlame(Actor* thisx, PlayState* play) {
    EnLight* this = (EnLight*)thisx;
    FlameParams* flameParams = &sFlameParams[ENLIGHT_GET_TYPE(&this->actor)];
    f32 intensity;
    f32 scale = this->actor.scale.x / (flameParams->scale * 0.0001f);
    s32 flameBurningSfx = false;

    if (ENLIGHT_SWITCH_FLAG_ON_LIGHTS_FLAME(&this->actor)) {
        if (Flags_GetSwitch(play, ENLIGHT_SWITCH_FLAG(&this->actor))) {
            // Grow Flame
            Math_StepToF(&scale, 1.0f, 0.05f);
            flameBurningSfx = true;
        } else {
            // Shrink Flame
            if (scale < 0.1f) {
                Actor_SetScale(&this->actor, 0.0f);
                scale = 0.0f;
            }
            Math_StepToF(&scale, 0.0f, 0.05f);
        }
    } else /* Switch Flag set puts flame out */ {
        if (Flags_GetSwitch(play, ENLIGHT_SWITCH_FLAG(&this->actor))) {
            // Shrink Flame
            if (scale < 0.1f) {
                Actor_SetScale(&this->actor, 0.0f);
                scale = 0.0f;
            }
            Math_StepToF(&scale, 0.0f, 0.05f);
        } else {
            // Grow Flame
            Math_StepToF(&scale, 1.0f, 0.05f);
            flameBurningSfx = true;
        }
    }

    Actor_SetScale(&this->actor, flameParams->scale * 0.0001f * scale);

    if (!ENLIGHT_IS_POINT_LIGHT_DISABLED(&this->actor)) {
        intensity = (Rand_ZeroOne() * 0.5f) + 0.5f;
        // The radius parameter may be too large to look nice for candle flames
        Lights_PointSetColorAndRadius(&this->lightInfo, (flameParams->primColor.r * intensity),
                                      (flameParams->primColor.g * intensity), (flameParams->primColor.b * intensity),
                                      300.0f * scale);
    }

    EnLight_UpdatePosRot(this, play);

    if (!ENLIGHT_IS_CANDLE_FLAME(&this->actor) && (flameBurningSfx == true)) {
        Actor_PlaySfx(&this->actor, NA_SE_EV_TORCH - SFX_FLAG);
    }
}

/**
 * Draws a billboarded flame sprite.
 */
void EnLight_Draw(Actor* thisx, PlayState* play) {
    s32 pad;
    EnLight* this = (EnLight*)thisx;
    FlameParams* flameParams = &sFlameParams[ENLIGHT_GET_TYPE(&this->actor)];
    Gfx* dList;

    OPEN_DISPS(play->state.gfxCtx);

    Gfx_SetupDL25_Xlu(play->state.gfxCtx);

    if (!ENLIGHT_IS_CANDLE_FLAME(&this->actor)) {
        // Burning flame
        gSPSegment(
            POLY_XLU_DISP++, 0x08,
            Gfx_TwoTexScroll(play->state.gfxCtx, 0, 0, 0, 0x20, 0x40, 1, 0, (this->timer * -20) & 0x1FF, 0x20, 0x80));
        dList = gEffFire1DL;
        gDPSetPrimColor(POLY_XLU_DISP++, 0x80, 0x80, flameParams->primColor.r, flameParams->primColor.g,
                        flameParams->primColor.b, flameParams->primColor.a);
        gDPSetEnvColor(POLY_XLU_DISP++, flameParams->envColor.r, flameParams->envColor.g, flameParams->envColor.b, 0);
    } else {
        // Candle flame
        gSPSegment(POLY_XLU_DISP++, 0x08,
                   Gfx_TwoTexScroll(play->state.gfxCtx, 0, 0, 0, 0x10, 0x20, 1, (this->timer * 2) & 0x3F,
                                    (this->timer * -6) & 0x7F, 0x10, 0x20));
        dList = gCandleFlameDL;
        gDPSetPrimColor(POLY_XLU_DISP++, 0xC0, 0xC0, 255, 200, 0, 0);
        gDPSetEnvColor(POLY_XLU_DISP++, 255, 0, 0, 0);
    }

    Matrix_RotateYS(BINANG_ROT180(Camera_GetCamDirYaw(GET_ACTIVE_CAM(play)) - this->actor.shape.rot.y), MTXMODE_APPLY);

    if (ENLIGHT_IS_DRAWN_MIRRORED(&this->actor)) {
        Matrix_RotateYF(M_PIf, MTXMODE_APPLY);
    }

    Matrix_Scale(1.0f, 1.0f, 1.0f, MTXMODE_APPLY);

    MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx);
    gSPDisplayList(POLY_XLU_DISP++, dList);

    CLOSE_DISPS(play->state.gfxCtx);
}
