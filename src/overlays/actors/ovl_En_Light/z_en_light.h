#ifndef Z_EN_LIGHT_H
#define Z_EN_LIGHT_H

#include "z64actor.h"
#include "z64light.h"
#include "ultra64.h"

struct EnLight;

#define ENLIGHT_GET_TYPE(thisx) ((thisx)->params & 0xF)
#define ENLIGHT_IS_DRAWN_MIRRORED(thisx) ((thisx)->params & 1)
#define ENLIGHT_SWITCH_FLAG(thisx) (((thisx)->params & 0x7F0) >> 4)
#define ENLIGHT_SWITCH_FLAG_TOGGLES_FLAME(thisx) ((thisx)->params & 0x800)
#define ENLIGHT_SWITCH_FLAG_ON_LIGHTS_FLAME(thisx) ((thisx)->params & 0x1000)
#define ENLIGHT_IS_FLAME_NOT_DRAWN(thisx) ((thisx)->params & 0x2000)
#define ENLIGHT_IS_POINT_LIGHT_DISABLED(thisx) ((thisx)->params & 0x4000)
#define ENLIGHT_IS_CANDLE_FLAME(thisx) ((thisx)->params < 0)

typedef struct EnLight {
    /* 0x000 */ Actor actor;
    /* 0x144 */ u8 timer;
    /* 0x148 */ LightNode* lightNode;
    /* 0x14C */ LightInfo lightInfo;
} EnLight; // size = 0x15C

#endif // Z_EN_LIGHT_H
