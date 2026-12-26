/* Board capsule engine: capsule call dispatch, shared capsule effects and helpers. */
#include "dolphin.h"
#define MATH_CPLUSPLUS_INLINE
#include "math.h"
#include "string.h"
#include "humath.h"
#include "game/gamework.h"
/* No Hu3D3Dto2D prototype: the original called it undeclared (implicit int return), as
 * board/shopevent.c does with Hu3D2Dto3D. The unused int result takes a temp id, which sets the
 * scratch registers of the MBCapsuleDebugWarp exit test. */
#define HU3D_3DTO2D_UNDECLARED
#include "game/hu3d.h"
int Hu3D3Dto2D();
#include "game/sprite.h"
#include "game/memory.h"
#include "game/object.h"
#include "game/data.h"
#include "game/frand.h"
#include "game/board/main.h"
#include "game/board/math.h"
#include "game/charman.h"
#include "game/board/camera.h"
//#include "game/board/model.h"
#include "game/esprite.h"
#define MSM_SE_CMN_COIN_GET 0

/* Copies a vector through float registers, as the original particle code does. */
static inline void CapsuleVecCopy(HuVecF *dest, HuVecF *src)
{
    float x;
    float y;
    float z;

    x = src->x;
    y = src->y;
    z = src->z;
    dest->x = x;
    dest->y = y;
    dest->z = z;
}

float MBCapsuleAngleWrap(float a, float b);
float MBCapsuleAngleLerp(float a, float b, float t);
float MBCapsuleAngleSumLerp(float t, float a, float b);
void MBCapsuleVecChase(float weight, HuVecF *src, HuVecF *target, HuVecF *out);
void MBCapsuleVecRotGet(HuVecF *vec, HuVecF *rot);
void MBCapsuleColorLerp(float t, GXColor *a, GXColor *b, GXColor *out);
void MBCapsuleBezierGetV(float t, float *a, float *b, float *c, float *out);
void MBCapsuleBezierNormGetV(float t, float *a, float *b, float *c, float *out);
/* Board engine functions defined in other units (no MP7 board headers yet). */
typedef s16 MBMODELID;
BOOL MBKillCheck(void);
u32 MBRandMod(u32 mod);
float MBCosDeg(float deg);
float MBSinDeg(float deg);

#define MBCapsuleEffRandF() (MBRandMod(1 << 28) * (1.0f / (1 << 28)))

#define DATANUM(dir, file) ((dir) | (file))

#define CAPEVENT_GRAVITY 9.8f
#define CAPEVENT_COIN_GRAVITY 3.266667f

#define CAPEVENT_PROCESS_PRIORITY 8196
#define CAPEVENT_PROCESS_STACK_SIZE 0x8000
#define CAPEVENT_EFFECT_OBJ_PRIORITY ((s16)(1 << 15))
#define CAPEVENT_WORK_OBJ_PRIORITY ((1 << 15) - 1)
#define CAPEVENT_EFFECT_RANDOM_COUNT 1024
#define CAPEVENT_EFFECT_RANDOM_RANGE (1 << 15)
#define CAPEVENT_EFFECT_RANDOM_MASK (CAPEVENT_EFFECT_RANDOM_RANGE - 1)
#define CAPEVENT_EFFECT_RANDOM_DATA_SIZE (1 << 11)
#define CAPEVENT_DISPLAY_LIST_SIZE (1 << 16)

#define CAPEVENT_PARTICLE_ATTR_ZWRITE_OFF (1 << 0)
#define CAPEVENT_PARTICLE_ATTR_FULL_TEXTURE_UV (1 << 1)
#define CAPEVENT_PARTICLE_ATTR_IDENTITY_VIEW (1 << 2)
#define CAPEVENT_PARTICLE_ATTR_ROTATE_3D (1 << 3)
#define CAPEVENT_PARTICLE_ATTR_SCALE_XY (1 << 4)
#define CAPEVENT_PARTICLE_ATTR_UV_LOCKED (1 << 5)
#define CAPEVENT_PARTICLE_ATTR_NO_CULL (1 << 6)
#define CAPEVENT_PARTICLE_ATTR_PASS2 (1 << 7)
#define CAPEVENT_PARTICLE_STATE_LOOP (1 << 0)
#define CAPEVENT_PARTICLE_STATE_STOP_COUNTER (1 << 1)

#define CAPEVENT_DATA_RING_PRIMARY DATANUM(0xf0000, 53)
#define CAPEVENT_DATA_RING_SECONDARY DATANUM(0xf0000, 54)
#define CAPEVENT_DATA_RING_TERTIARY DATANUM(0xf0000, 55)
#define CAPEVENT_DATA_BOOST_EFFECT DATANUM(0xf0000, 57)
#define CAPEVENT_DATA_ELECTRIC_EFFECT DATANUM(0xf0000, 59)
#define CAPEVENT_DATA_RING_HIT_EFFECT DATANUM(0xf0000, 60)
#define CAPEVENT_DATA_CAMERA_TARGET_MODEL DATANUM(0xf0000, 74)
#define CAPEVENT_DATA_CAMERA_TARGET_SPRITE DATANUM(0x50000, 1)

#define CAPEVENT_MESS_BONUS_COIN MESSNUM(MESS_CAPSULE_EX99, 57)
#define CAPEVENT_CAPSULE_VIEW_SPRITE_PRIORITY 2000
#define CAPEVENT_RING_PARTICLE_DISP_ATTR 79
typedef struct CapBonusCoinWork {
    int playerNo;
    int coinNum;
    BOOL highF;
} CAPBONUSCOINWORK;

typedef struct CapEffBoostWork {
    int modelId;
    int particleCount;
    int objIdx;
    ANIMDATA *animP;
} CAPEFFBOOSTWORK;

typedef struct CapEffBoostParticleData {
    s16 mode;
    s16 time;
    s16 timeTotal;
    u8 _unk06[2];
    HuVecF vel;
    float alpha;
    u8 _unk18[4];
    float angleStep;
    u8 _unk20[32];
    float active;
    u8 _unk44[20];
    float angle;
    HuVecF pos;
    GXColor color;
    int _unk6C;
    int pat;
} CAPEFFBOOSTPARTICLEWORK;

typedef struct CapEffExplodeWork {
    int modelId;
    int num;
    int objIdx;
    ANIMDATA *animP;
} CAPEFFEXPLODEWORK;

typedef struct CapEffSnowWork {
    int modelId;
    int num;
    int objIdx;
    ANIMDATA *animP;
} CAPEFFSNOWWORK;

typedef struct CapEffGlowWork {
    int modelId;
    int num;
    int objIdx;
    ANIMDATA *animP;
} CAPEFFGLOWWORK;

typedef struct CapEffGlowParticleData {
    s16 mode;
    s16 glowMode;
    s16 phase;
    s16 cycle;
    HuVecF vel;
    float scale;
    float time;
    float timeStep;
    u8 _unk20[4];
    float gravity;
    float rotStep;
    u8 _unk2C[12];
    float alpha;
    float alphaMax;
    float active;
    float sizeX;
    float sizeY;
    float sizeZ;
    float rotX;
    float rotY;
    float angle;
    HuVecF pos;
    GXColor color;
    GXColor color2;
    int pat;
} CAPEFFGLOWPARTICLEWORK;

typedef struct CapEffSnowParticleWork {
    s16 mode;
    s16 angle;
    u8 _unk04[4];
    float xAmplitude;
    float yVelocity;
    float _unk10;
    float time;
    float timeStep;
    u8 _unk1C[36];
    float active;
    u8 _unk44[24];
    HuVecF pos;
    GXColor color;
    u8 _unk68[8];
} CAPEFFSNOWPARTWORK;

typedef struct CapEffExplodeParticleWork {
    u8 _unk00[32];
    /* 0x20 */ u8 blendMode;
    /* 0x21 */ u8 _unk21;
    /* 0x22 */ u8 _unk22;
    /* 0x23 */ u8 dispAttr;
    /* 0x24 */ u8 _unk24[24];
    /* 0x3C */ ANIMDATA *animP;
    /* 0x40 */ void *data;
} CAPEFFEXPLODEPARTWORK;

typedef struct CapEffExplodeParticleData {
    s16 mode;
    s16 _unk02;
    s16 _unk04;
    u8 _unk06[2];
    HuVecF vel;
    float _unk14;
    float _unk18;
    float angleStep;
    u8 _unk20[24];
    float fadeTime;
    float fadeStep;
    float active;
    u8 _unk44[20];
    float angle;
    HuVecF pos;
    GXColor color;
    int _unk6C;
    int pat;
} CAPEFFEXPLODEPARTICLEWORK;

typedef struct CapEffFireWork {
    int modelId;
    int num;
    int objIdx;
    ANIMDATA *animP;
} CAPEFFFIREWORK;

typedef struct CapEffFireParticleWork {
    /* 0x00 */ s16 mode;
    /* 0x02 */ s16 type;
    /* 0x04 */ s16 _unk04;
    /* 0x06 */ u8 _unk06[2];
    /* 0x08 */ HuVecF vel;
    /* 0x14 */ float alpha;
    /* 0x18 */ float time;
    /* 0x1C */ float timeStep;
    /* 0x20 */ u8 _unk20[4];
    /* 0x24 */ float gravity;
    /* 0x28 */ float angleStep;
    /* 0x2C */ u8 _unk2C[20];
    /* 0x40 */ float active;
    /* 0x44 */ u8 _unk44[20];
    /* 0x58 */ float angle;
    /* 0x5C */ HuVecF pos;
    /* 0x68 */ GXColor color;
    /* 0x6C */ GXColor color2;
    /* 0x70 */ int pat;
} CAPEFFFIREPARTICLEWORK;

typedef struct CapEffShootWork {
    int modelId;
    int num;
    int objIdx;
    ANIMDATA *animP;
} CAPEFFSHOOTWORK;

typedef struct CapEffShootParticleWork {
    /* 0x00 */ s16 mode;
    /* 0x02 */ s16 time;
    /* 0x04 */ s16 timeMax;
    /* 0x06 */ s16 _unk06;
    /* 0x08 */ HuVecF base;
    /* 0x14 */ HuVecF rotA;
    /* 0x20 */ HuVecF rotB;
    /* 0x2C */ float scale;
    /* 0x30 */ float radius;
    /* 0x34 */ u8 _unk34[12];
    /* 0x40 */ float active;
    /* 0x44 */ u8 _unk44[20];
    /* 0x58 */ float angle;
    /* 0x5C */ HuVecF pos;
    /* 0x68 */ GXColor color;
    /* 0x6C */ GXColor color2;
    /* 0x70 */ int pat;
} CAPEFFSHOOTPARTICLEWORK;

typedef struct CapEffBoostParticleWork {
    u8 _unk00[32];
    /* 0x20 */ u8 blendMode;
    /* 0x21 */ u8 _unk21;
    /* 0x22 */ u8 _unk22;
    /* 0x23 */ u8 dispAttr;
} CAPEFFBOOSTPARTWORK;

typedef struct CapEffGlowParticleWork {
    u8 _unk00[32];
    /* 0x20 */ u8 renderBlendMode;
    /* 0x21 */ u8 _unk21;
    /* 0x22 */ u8 counterFlags;
    /* 0x23 */ u8 _unk23[25];
    /* 0x3C */ ANIMDATA *animP;
} CAPEFFGLOWPARTWORK;

typedef struct CapEffDispWork {
    u8 _unk00[4];
    int particleCount;
} CAPEFFDISPWORK;

typedef struct CapEffGlowKinokoParticleSystemWork {
    /* 0x00 */ u8 _unk00[32];
    /* 0x20 */ u8 _unk20;
    /* 0x21 */ u8 _unk21[7];
    /* 0x28 */ s16 num;
    /* 0x2A */ u8 _unk2A[22];
    /* 0x40 */ void *data;
    /* 0x44 */ u8 _unk44[20];
    /* 0x58 */ HuVec2f *grid;
    /* 0x5C */ u8 _unk5C[4];
    /* 0x60 */ int gridNum;
    /* 0x64 */ u8 _unk64[8];
} CAPEFFGLOWKINOKOPARTICLESYSTEMWORK;

typedef struct CapEffParticleSystemWork CAPEFFPARTICLESYSTEMWORK;
typedef void (*CAPEFFPARTICLEHOOK)(HU3D_MODEL *modelP,
    CAPEFFPARTICLESYSTEMWORK *particleP, Mtx mtx);

struct CapEffParticleSystemWork {
    /* 0x00 */ s16 mode;
    /* 0x02 */ s16 phase;
    /* 0x04 */ u8 _unk04[28];
    /* 0x20 */ u8 renderBlendMode;
    /* 0x21 */ u8 renderBlendMode2;
    /* 0x22 */ u8 _unk21;
    /* 0x23 */ u8 renderFlags;
    /* 0x24 */ u8 _unk23[4];
    /* 0x28 */ s16 num;
    /* 0x2C */ int _unk28;
    /* 0x30 */ u32 _unk2C;
    /* 0x34 */ u32 _unk30;
    /* 0x38 */ u32 displayListSize;
    /* 0x3C */ ANIMDATA *animP;
    /* 0x40 */ CAPEFFGLOWPARTICLEWORK *data;
    /* 0x44 */ HuVecF *vertices;
    /* 0x48 */ void *_unk48;
    /* 0x4C */ HuVec2f *texCoords;
    /* 0x50 */ void *displayList;
    /* 0x54 */ CAPEFFPARTICLEHOOK _unk4C;
    /* 0x58 */ HuVec2f *grid;
    /* 0x5C */ HuVecF *baseVtx;
    /* 0x60 */ int gridNum;
    /* 0x64 */ int texBank;
    /* 0x68 */ HU3D_MODEL *_unk5C;
};

typedef struct CapEffRingWork {
    int modelId[3];
    int particleCount;
    int objIdx;
    ANIMDATA *animP[3];
} CAPEFFRINGWORK;

typedef struct CapEffRingParticleWork {
    /* 0x00 */ s16 mode;
    /* 0x02 */ s16 _unk00;
    /* 0x04 */ s16 _unk02;
    /* 0x06 */ u8 _unk06[2];
    /* 0x08 */ HuVecF _unk08;
    /* 0x14 */ float _unk14;
    /* 0x18 */ float _unk18;
    /* 0x1C */ float _unk1C;
    /* 0x20 */ u8 _unk20[32];
    /* 0x40 */ float _unk40;
    /* 0x44 */ u8 _unk44[12];
    /* 0x50 */ HuVecF _unk4C;
    /* 0x5C */ HuVecF _unk58;
    /* 0x68 */ GXColor color;
    /* 0x6C */ int _unk6C;
    /* 0x70 */ int _unk68;
} CAPEFFRINGPARTICLEWORK;

typedef struct CapEffMasuHitParticleWork {
    s16 _unk00;
    s16 _unk02;
    s16 _unk04;
    u8 _unk06[2];
    HuVecF _unk08;
    HuVecF _unk14;
    HuVecF _unk20;
    float _unk2C;
    float _unk30;
    u8 _unk34[12];
    float _unk40;
    u8 _unk44[16];
    float _unk54;
    HuVecF _unk58;
    GXColor color;
    int _unk68;
} CAPEFFMASUHITPARTICLEWORK;

typedef struct CapEffRingHitParticleWork {
    u8 _unk00[32];
    /* 0x20 */ u8 blendMode;
    /* 0x21 */ u8 _unk21;
    /* 0x22 */ u8 _unk22;
    /* 0x23 */ u8 dispAttr;
} CAPEFFRINGHITPARTWORK;

typedef struct CapEffRayParticleWork {
    int index;
    int state;
    int _unk08;
    int _unk0C;
    float _unk10;
    float _unk14;
    HuVecF _unk18;
    HuVecF _unk24;
    HuVecF _unk30;
    HuVecF _unk3C;
    HuVecF vtx[12];
    GXColor color[12];
    HuVecF prevVtx[12];
    GXColor colorLerp[18];
} CAPEFFRAYPARTICLEWORK;

typedef struct CapEffCoinWork {
    int modelId;
    int objIdx;
    int activeF;
    int mode;
    int timeMax;
    int time;
    float rotSpeed;
    float gravity;
    float maxY;
    float fade;
    float fadeStep;
    HuVecF pos;
    HuVecF rot;
    HuVecF scale;
    HuVecF vel;
    OMOBJ *glowObj;
} CAPEFFCOINWORK;

typedef struct CapEffMoveWork {
    int playerNo;
    int state;
    int motNo;
    int nextMotNo;
    BOOL useMotF;
    BOOL useShiftF;
    int minYF;
    float minY;
    float gravityStep;
    HuVecF pos;
    HuVecF velocity;
    HuVecF posStart;
    HuVecF posEnd;
    HuVecF outboundEndPos;
    HuVecF rot;
    int moveTime;
    int time;
    float rotSpeed;
} CAPEFFMOVEWORK;

typedef struct CapModelMotionWork {
    /* 0x00 */ int unk0;
    /* 0x04 */ int modelId;
    /* 0x08 */ int time;
    /* 0x0C */ int unkC;
    /* 0x10 */ int motNo;
    /* 0x14 */ int nextMotNo;
    /* 0x18 */ u32 attr;
    /* 0x1C */ u32 nextAttr;
    /* 0x20 */ BOOL shiftF;
    /* 0x24 */ BOOL nextShiftF;
} CAPMODELMOTIONWORK;

typedef struct CapObjMotionWork {
    int playerNo;
    int modelId;
    int time;
    int motNo;
    int nextMotNo;
    u32 attr;
    u32 _unk18;
    BOOL shiftF;
    BOOL nextAttr;
} CAPOBJMOTIONWORK;

typedef struct CapEffElectricPartWork {
    int activeNo;
    int phase;
    int phaseMax;
    int time;
    int timeMax;
    HuVecF pos0;
    HuVecF pos1;
    HuVecF pos2;
    int _unk38;
    int _unk3C;
    float length;
    HuVecF posHist[6];
    int modelId;
    HuVecF modelPos;
} CAPEFFELECTRICPARTWORK;

typedef struct CapEffElectricWork {
    int modelId;
    int linkModelId;
    int num;
    int objIdx;
    ANIMDATA *animP;
    CAPEFFELECTRICPARTWORK part[32];
} CAPEFFELECTRICWORK;

typedef struct CapEffRayWork {
    int modelId;
    int objIdx;
    float alpha;
    void *displayList;
    int displayListSize;
    CAPEFFRAYPARTICLEWORK *particleP;
} CAPEFFRAYWORK;

typedef struct CapEffMasuParticleWork {
    /* 0x00 */ s16 mode;
    /* 0x02 */ u8 _unk02[0x3E];
    /* 0x40 */ float scale;
    /* 0x44 */ u8 _unk44[0x18];
    /* 0x5C */ HuVecF pos;
    /* 0x68 */ GXColor color;
    /* 0x6C */ int _unk6C;
    /* 0x70 */ int pat;
} CAPEFFMASUPARTICLEWORK;

typedef struct CapEffMasuEntry {
    /* 0x00 */ int activeF;
    /* 0x04 */ int playerNo;
    /* 0x08 */ int unk8;
    /* 0x0C */ int capsuleNo;
    /* 0x10 */ int masuId;
    /* 0x14 */ int unk14;
    /* 0x18 */ int time;
    /* 0x1C */ int timeMax;
    /* 0x20 */ HuVecF cur;
    /* 0x2C */ HuVecF from;
    /* 0x38 */ HuVecF target;
    /* 0x44 */ u8 _unk44[0x18];
} CAPEFFMASUENTRY;

typedef struct CapEffMasuWork {
    /* 0x00 */ int modelId[2];
    /* 0x08 */ int objIdx;
    /* 0x0C */ int num;
    /* 0x10 */ ANIMDATA *animP[2];
    /* 0x18 */ CAPEFFMASUENTRY entry[8];
} CAPEFFMASUWORK;

static const int MasuFileTbl[3] = {DATANUM(0x70000, 0), DATANUM(0x70000, 1), DATANUM(0x70000, 2)};

typedef struct CapEffOpenWork {
    int masuId;
    int timeMax;
    int mode;
    HuVecF pos;
} CAPEFFOPENWORK;

typedef struct CapCoinManWork {
    int objIdx;
    int activeF;
    int screenSpaceF;
    int modelId;
    int playerNo;
    int coinNum;
    int time;
    int timeMax;
    float arcHeight;
    HuVecF pos;
    HuVecF targetPos;
} CAPCOINMANWORK;

typedef struct CapStarManWork {
    int objIdx;
    int activeF;
    int screenSpaceF;
    int modelId;
    int playerNo;
    int starNum;
    int time;
    int timeMax;
    float arcHeight;
    HuVecF pos;
    HuVecF targetPos;
} CAPSTARMANWORK;

typedef struct CapEffCapLoseWork {
    int objIdx;
    int activeF;
    int colorObjId;
    int capsuleNo;
    int _unk10;
    int _unk14;
    int time;
    HuVecF pos;
    HuVecF vel;
} CAPEFFCAPLOSEWORK;

#define CAP_WORK_MAX 128

typedef struct CapsuleMainWork_ CAPSULEMAINWORK;

typedef struct CapsuleFlags_ {
    u8 endF : 1;
    u8 eventF : 1;
    u8 duelReturnF : 1;
    u8 donkeyReturnF : 1;
    u8 koopaReturnF : 1;
    u8 unk0 : 2;
    u8 shockF : 1;
    u8 micReturnF : 1;
    u8 unk1 : 7;
    u8 pad[2];
} CAPSULEFLAGS;


typedef struct CapsuleDataArea_ {
    /* 0x0000 */ int playerMot[128][8];
    /* 0x1000 */ int modelId[128];
    /* 0x1200 */ int sprId[128];
    /* 0x1400 */ void *ptr[128];
    /* 0x1600 */ int masuId[128];
    /* 0x1800 */ HuVecF modelOfs[128];
    /* 0x1E00 */ int playerMasu[8];
    /* 0x1E20 */ HuVecF playerOfs[8];
    /* 0x1E80 */ int asyncStat;
    /* 0x1E84 */ OMOBJ *obj;
} CAPSULEDATAAREA;

struct CapsuleMainWork_ {
    /* 0x0000 */ int playerNo;
    /* 0x0004 */ int targetPlayerNo;
    /* 0x0008 */ int capsuleNo;
    /* 0x000C */ int masuId;
    /* 0x0010 */ int masuIdNext;
    /* 0x0014 */ int unk14;
    /* 0x0018 */ int unk18;
    /* 0x001C */ int unk1C;
    /* 0x0020 */ CAPSULEDATAAREA data;
    /* 0x1EA8 */ CAPSULEFLAGS flags;
    /* 0x1EAC */ char unk1EAC[0x60];
    /* 0x1F0C */ int procNo;
    /* 0x1F10 */ OMOBJ *explodeObj;
    /* 0x1F14 */ OMOBJ *boostObj;
    /* 0x1F18 */ OMOBJ *snowObj;
    /* 0x1F1C */ OMOBJ *glowObj;
    /* 0x1F20 */ OMOBJ *ringObj;
    /* 0x1F24 */ OMOBJ *shootObj;
    /* 0x1F28 */ OMOBJ *coinObj;
    /* 0x1F2C */ OMOBJ *coinManObj;
    /* 0x1F30 */ OMOBJ *starManObj;
    /* 0x1F34 */ OMOBJ *loseObj;
};

typedef struct EvCapsuleData {
    void (*main)(void);
    void (*cleanup)(void);
    void (*trapSetup)(void *);
    int statusDisplayMode;
    int cameraViewMode;
    int bgDataNum;
    int trapCapsuleF;
} EVCAPSULEDATA;


#define CAPEVENT_ELECTRIC_PARTICLE_DISP_ATTR 93
#define CAPEVENT_RING_PARTICLE_DISP_ATTR 79
extern BOOL shadowModelDrawF;
/* Board engine functions defined in other units (no MP7 board headers yet). */
typedef s16 MBMODELID;
void MBStatusPosOnGet(int statusNo, HuVec2f *pos);
void MBStatusPosOffGet(int statusNo, HuVec2f *pos);
void MBStatusPosGet(int playerNo, HuVecF *pos);
void MBStatusMoveSet(int playerNo, HuVecF *posBegin, HuVecF *posEnd, int type, int time);
BOOL MBStatusMoveCheck(int playerNo);
void MBStatusLayoutSet(int statusNo, int layoutNo);
void MBStatusDispSetAll(BOOL dispF);
BOOL MBStatusDispGet(int playerNo);
void MBStatusDispForceSet(int playerNo, BOOL dispF);
void MBStarObjScaleSet(int objNo, float x, float y, float z);
void MBStarObjPosSetV(int objNo, const HuVecF *pos);
void MBStarObjKill(int objNo);
void MBStarObjDispSet(int objNo, BOOL dispF);
int MBStarObjCreate(void);
void MB3DtoPosNorm(HuVecF *worldPos, s16 cameraMask, HuVecF *normPos);
void MBPlayerWinLoseVoicePlay(int playerNo, int motNo, int seId);
int MBPlayerStarGet(int playerNo);
void MBPlayerStarAdd(int playerNo, int starNum);
BOOL MBPlayerRotateCheck(int playerNo);
void MBPlayerRotSetV(int playerNo, const HuVecF *rot);
void MBPlayerRotSet(int playerNo, float rotX, float rotY, float rotZ);
void MBPlayerRotGet(int playerNo, HuVecF *rot);
void MBPlayerMotionTimeSet(int playerNo, float time);
float MBPlayerMotionTimeGet(int playerNo);
void MBPlayerMotionSpeedSet(int playerNo, float speed);
float MBPlayerMotionMaxTimeGet(int playerNo);
int MBPlayerMotionCreate(int playerNo, int dataNum);
void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
int MBPlayerCoinGet(int playerNo);
void MBPlayerCoinAdd(int playerNo, int coinNum);
int MBPlayerCapsuleNumGet(int playerNo);
int MBPlayerCapsuleMaxGet(void);
s8 MBPlayerCapsuleGet(int playerNo, int index);
float MBMotionTimeGet(MBMODELID modelId);
int MBMotionShiftIDGet(MBMODELID modelId);
float MBMotionMaxTimeGet(MBMODELID modelId);
int MBMotionCreate(MBMODELID modelId, int dataNum);
int MBCoinAddExec(int type, int grpNo, int num, int sign, BOOL dispF, BOOL fastF, BOOL rainF, BOOL waitF, int unused, int splitF);
int MBMasuNumGet(void);
void MBMasuLayerSet(int layer);
s16 MBMasuLinkGet(s16 id, int linkNo);
s16 MBMasuLinkNumGet(s16 id);
int MBWinCreate(int type, u32 mess, int speakerNo);
void MBWinWait(s16 winNo);
s16 MBCapsuleMasuPlayerGet(s16 masuId);
/* sprintf is deliberately left undeclared: the original calls it without a variadic prototype (no crclr). */
int MBModelIDGet(int modelId);
MBMODELID MBModelDvdFileCreate(int dataNum, const int *motDataNum, BOOL linkF);
void MBModelKill(MBMODELID modelId);
void MBModelDispSet(MBMODELID modelId, BOOL dispF);
void MBModelLayerSet(MBMODELID modelId, u8 layer);
void MBModelPosGet(MBMODELID modelId, HuVecF *pos);
void MBModelPosSetV(MBMODELID modelId, const HuVecF *pos);
void MBModelPosSet(MBMODELID modelId, float x, float y, float z);
void MBModelAttrSet(MBMODELID modelId, u32 attr);
int MBMotionDvdFileCreate(MBMODELID modelId, int dataNum);
MBMODELID MBModelCreate(int dataNum, const int *motFileTbl, BOOL animOffF);
u32 MBMasuFlagGet(s16 id);
int MBMasuPathNoLoopCheck(s16 id, s16 *linkTbl);
s16 MBMasuLinkSrcGet(s16 id, s16 *linkTbl);
void MBMasuCapsuleSet(s16 id, int capsuleNo);
int MBMasuCapsuleGet(s16 id);
u16 MBMasuMoveFlagGet(s16 id);
void MBCoinMdlScaleSetV(s16 objId, HuVecF *scale);
void MBCoinMdlScaleSet(s16 objId, float x, float y, float z);
void MBCoinMdlRotSetV(s16 objId, HuVecF *rot);
void MBCoinMdlRotSet(s16 objId, float x, float y, float z);
void MBCoinMdlPosSetV(s16 objId, HuVecF *pos);
void MBCoinMdlNumDec(s16 objId);
void MBCoinMdlAlphaSet(s16 objId, float alpha);
void MBCoinCollectEffCreate(HuVecF *pos);
BOOL MBCoinDispKillCheck(s16 no);
int MBCoinDispPlayerCreate(int type, int playerNo, int coinNum, int sign, BOOL playSe);
s16 MBCoinObjCreate2(void);
int MBCoinAddProcExec(int type, int playerNo, int num, int sign, BOOL dispF, BOOL fastF, BOOL rainF, BOOL waitF);
void MBCapsuleObjScaleSet(int id, float x, float y, float z);
void MBCapsuleObjPosSetV(int id, HuVecF *pos);
void MBCapsuleObjPosSet(int id, float x, float y, float z);
void MBCapsuleObjLayerSet(int id, u8 layer);
void MBCapsuleObjKill(int id);
int MBCapsuleObjCreate(int capsuleNo, BOOL createF);
void MBCapsuleObjAlphaSet(int id, u8 alpha);
int MBCapsuleUseEffModeGet(int playerNo);
BOOL MBCapsuleUseEffCreate(int playerNo, int capsuleNo);
u32 MBBranchFlagGet(void);
u16 MBBranchMoveFlagGet(void);
void MBCapSelectMasuInit(void);
void MBCapsulePosSetInit(void);
void Hu3D2Dto3D(HuVecF *src, s16 cameraBit, HuVecF *dst);
#define CAPEVENT_ELECTRIC_PARTICLE_DISP_ATTR 93

#define CAP_EFF_RAND_NEXT() \
    do { \
        if (++MBCapsuleEffNum >= CAPEVENT_EFFECT_RANDOM_COUNT) { \
            MBCapsuleEffNum = 0; \
        } \
    } while (0)
int MBAudFXPlay(int seId);
void MBCameraRotGet(HuVecF *rot);
void MBMasuPosGet(s16 masuId, HuVecF *pos);
void MBPlayerCommonMotionCreate(int playerNo, int motNo);
void MBPlayerCommonMotionKill(int playerNo, int motNo);
void MBPlayerDispSet(int playerNo, BOOL dispF);
MBMODELID MBPlayerModelGet(int playerNo);
void MBPlayerMotIdleSet(int playerNo);
BOOL MBPlayerMotionEndCheck(int playerNo);
void MBPlayerMotionSet(int playerNo, int motNo, u32 attr);
void MBPlayerMotionShiftSet(int playerNo, int motNo, float start, float end, u32 attr);
void MBPlayerPosGet(int playerNo, HuVecF *pos);
void MBPlayerPosSetV(int playerNo, HuVecF *pos);
void MBPlayerRotateStart(int playerNo, s16 endAngle, s16 maxTime);
typedef struct CapVacuumCoin_ {
    /* 0x00 */ int coinId;
    /* 0x04 */ int idx;
    /* 0x08 */ int time;
    /* 0x0C */ int timeMax;
    /* 0x10 */ int delay;
    /* 0x14 */ int unk14;
    /* 0x18 */ int activeF;
    /* 0x1C */ HuVecF pos;
    /* 0x28 */ HuVecF prevPos;
    /* 0x34 */ HuVecF rot;
    /* 0x40 */ HuVecF history[4];
    /* 0x70 */ HuVecF startPos;
    /* 0x7C */ HuVecF control;
    /* 0x88 */ HuVecF endPos;
    /* 0x94 */ float rotZ;
    /* 0x98 */ float spinSpeedSlope;
    /* 0x9C */ float startDrift;
    /* 0xA0 */ float spiralRadius;
    /* 0xA4 */ float scale;
} CAPVACUUMCOIN;

typedef struct CapVacuumCoinWork_ {
    /* 0x0 */ CAPVACUUMCOIN *coin;
    /* 0x4 */ int readyF;
} CAPVACUUMCOINWORK;

typedef struct CapVacuumEffWork_ {
    /* 0x00 */ CAPVACUUMCOIN *coin;
    /* 0x04 */ ANIMDATA *animP;
    /* 0x08 */ int modelId;
    /* 0x0C */ float tpLvl;
    /* 0x10 */ void (*func)(CAPVACUUMCOIN *coin);
} CAPVACUUMEFFWORK;

typedef struct CapEffVacuumParticleWork {
    /* 0x00 */ s16 mode;
    /* 0x02 */ s16 fadeMax;
    /* 0x04 */ s16 fadeStep;
    /* 0x06 */ u8 _unk06[0x3A];
    /* 0x40 */ float active;
    /* 0x44 */ float sizeY;
    /* 0x48 */ u8 _unk48[8];
    /* 0x50 */ HuVecF rot;
    /* 0x5C */ HuVecF pos;
    /* 0x68 */ GXColor color;
    /* 0x6C */ GXColor color2;
    /* 0x70 */ int pat;
} CAPEFFVACUUMPARTICLEWORK;

typedef struct CapsuleFuncEntry_ {
    /* 0x00 */ void (*main)(void);
    /* 0x04 */ void (*cleanup)(void);
    /* 0x08 */ void (*mainHuman)(void);
    /* 0x0C */ void (*land)(CAPSULEMAINWORK *work);
    /* 0x10 */ int statusDispMode;
    /* 0x14 */ int cameraViewMode;
    /* 0x18 */ int dataNum;
    /* 0x1C */ int trapF;
} CAPSULEFUNC;

static CAPSULEFUNC capsuleFunc[54];
static int capsuleMetalTime[8];
static HUPROCESS *capsuleCoinGiveProc[8];
static char capsuleCoinGiveInsertMes[16];
static HUPROCESS *capsuleProc[8];
static OMOBJ *capsuleExplodeEffObj[8];
static OMOBJ *capsuleBoostEffObj[8];
static OMOBJ *capsuleSnowEffObj[8];
static OMOBJ *capsuleGlowEffObj[8];
static OMOBJ *capsuleFireEffObj[8];
static OMOBJ *capsuleRingEffObj[8];
static OMOBJ *capsuleElectricEffObj[8];
static OMOBJ *capsuleStarEffObj[8];
static OMOBJ *capsuleShootEffObj[8];
static OMOBJ *capsuleMasuEffObj[8];
static OMOBJ *capsuleCoinEffObj[8];
static OMOBJ *capsuleCoinManObj[8];
static OMOBJ *capsuleStarManObj[8];
static OMOBJ *capsuleLoseEffObj[8];
static OMOBJ *capsuleModelMotionObj[16];
static OMOBJ *capsulePlayerMotionObj[8];
static OMOBJ *capsulePlayerMoveObj[8];
static HuVecF capsuleVacuumCoinPos[2];
s16 MBCoinObjCreate2(void);
void MBCoinMdlDispSet(s16 coinId, BOOL dispF);
void MBCoinMdlPosSetV(s16 coinId, HuVecF *pos);
void MBCoinMdlRotSetV(s16 coinId, HuVecF *rot);
void MBCoinMdlNumDec(s16 coinId);
typedef void (*CAPSULE_HOOK)(BOOL);
static int CapsuleCoinGiveNum;
static int CapsuleCoinGiveWinId;
static OMOBJ *CapsuleVacuumEffObj;
static OMOBJ *CapsuleVacuumCoinObj;
s16 *MBCapsuleEffData;
u32 MBCapsuleEffNum;
static ANIMDATA *CapsuleElectricEffAnim;
static ANIMDATA *CapsuleRingHitEff2Anim;
static ANIMDATA *CapsuleRingHitEff1Anim;
static ANIMDATA *CapsuleBoostEffAnim;
static CAPSULE_HOOK CapsuleSnapShotHook;
static int capUnk2B30 = 10;
static int capUnk2B34 = 5;
static int spFirePlayerPrev = -1;
int MBBikkuriPlayerPrev = -1;
static int capsuleMasuType = -1;
static int capsuleMasu = -1;
static int capsulePlayer = -1;
static int capsuleMasuPlayer = -1;
static int capsuleEventMasu = -1;
static int capsuleEventPlayer = -1;
static int capsuleEventPrevMasu = -1;
static int capsuleEventPrevPlayer = -1;
#define STATUS_MOVE_SIN 1
#define STATUS_MOVE_REVCOS 2
#define STATUS_LAYOUT_TOP 0
#define MASU_LINK_MAX 5
#define MASU_FLAG_BATTAN 0x4000
#define MSM_SE_CHARVOICE_SAD_MOAN 585
#define MSM_SE_CHARVOICE_HAPPY_CHEER 579


int MBCapsuleModelCreate( CAPSULEDATAAREA *work, int dataNum, int *motFile, BOOL linkF, int delay, BOOL closeDir);

extern s16 print8(s16 x, s16 y, f32 scale, char *str, ...);
extern s32 fontcolor;
#define FONT_COLOR_WHITE 15
#define FONT_COLOR_YELLOW 14
extern u16 HuPadBtn[4];
extern u16 HuPadBtnDown[4];
s8 MBPadStkXGet(int padNo);
s8 MBPadStkYGet(int padNo);

static HuVecF capsuleViewOfs;
void MBMasuPosGet(s16 id, HuVecF *pos);
void MBPlayerPosFixSnapSet(int playerNo, BOOL snapF);
void MBPlayerPosFix2(int playerNo, int masuId, BOOL moveF);
void MBPlayerPosGet(int playerNo, HuVecF *pos);
int MBBoardDataNumGet(int dataNum);

typedef struct CapsuleListEntry_ {
    /* 0x00 */ s8 capsuleNo;
    /* 0x01 */ u8 unk1[15];
} CAPSULELISTENTRY;

int MBCapsuleListCopy(CAPSULELISTENTRY *list);
int MBMasuTypeGet(s16 id);
s16 MBCapsuleUseModeGet(s16 capsuleNo);
char *MBCapsuleNameGet(int capsuleNo);
char *MBPlayerNameGet(int playerNo);
void MBCapsuleMasuParamSet(s16 masuId, s16 capsuleNo, s16 playerNo);
u16 MBPadBtnRep(int padNo);
u16 MBPadBtnDown(int padNo);

static char capsuleDebugPlayerName[0x80];
static char capsuleDebugName[0x80];

/* Adds a glow particle at a randomized offset from posP; type selects its vertical motion, and
 * colorP overrides the random color. */

#define FIRE_RAND_S16(var) \
    CAP_EFF_RAND_NEXT(); \
    var = MBCapsuleEffData[MBCapsuleEffNum]

typedef struct CapPlayerMotionWork {
    /* 0x00 */ int playerNo;
    /* 0x04 */ int unk4;
    /* 0x08 */ int time;
    /* 0x0C */ int delay;
    /* 0x10 */ int motNo;
    /* 0x14 */ int nextMotNo;
    /* 0x18 */ u32 attr;
    /* 0x1C */ int unk1C;
    /* 0x20 */ BOOL shiftF;
    /* 0x24 */ int nextAttr;
} CAPPLAYERMOTIONWORK;

int MBPlayerMotionBackupGet(int playerNo);

/* ---- Capsule dispatch (MP7 work object, partially mapped) ---- */


BOOL MBPlayerGrpCheckSame(int playerNo, int otherNo);
s16 MBCapsuleValuePlayerIdGet(s16 value);
s16 MBCapsuleValueMasuIdGet(s16 value);
BOOL MBCapsuleValidCheck(int capsuleNo);
void *MBMalloc(int size);
BOOL MBPlayerMoveFlagCheck2(int playerNo);
int MBPlayerStatusEffGet(int playerNo);


extern int CapsulePosSetFirstF_802F3CB0;
void MBCapsuleListRead(void);
void MBShopEventEnableSet(BOOL enableF);
int MBCapsuleColCreate(int dataNum);
void MBCapsuleThrowHookSet(void (*hook)(BOOL startF));
void MBCapsuleLaunchEventSet(void (*func)(s32));
void MBCapsuleSelectComGetHookSet(u32 (*hook)(int playerNo));
void MBTeresaEndHookSet(void (*hook)(int playerNo));
void MBDuelReturnHookSet(void (*hook)(int winnerNo));
void MBBikkuriMasuHookSet(BOOL (*hook)(int));
void MBCapsuleTaihouFlagSet(int flag);
void MBCapsuleSpecialInit(void);
void MBBiriQShockFGet(int playerNo, int value);

void MBCapsuleBikkuri(void);
void MBCapsuleBikkuriDestroy(void);
void MBCapsuleBiriQ(void);
void MBCapsuleBiriQDestroy(void);
void MBCapsuleBiriQMetal(void);
void MBCapsuleBiriQMotReset(CAPSULEMAINWORK *work);
void MBCapsuleBomhei(void);
void MBCapsuleBomheiDestroy(void);
void MBCapsuleBomheiMetal(void);
void MBCapsuleBomheiMotReset(CAPSULEMAINWORK *work);
void MBCapsuleBomheiTeam(void);
void MBCapsuleDokan(void);
void MBCapsuleDokanDestroy(void);
void MBCapsuleDokanMetal(void);
void MBCapsuleDokanMotReset(CAPSULEMAINWORK *work);
void MBCapsuleDokanTeam(void);
void MBCapsuleDonkey(void);
void MBCapsuleDonkeyDestroy(void);
void MBCapsuleDossun(void);
void MBCapsuleDossunDestroy(void);
void MBCapsuleDossunMetal(void);
void MBCapsuleDossunMotReset(CAPSULEMAINWORK *work);
void MBCapsuleDossunTeam(void);
void MBCapsuleDuel(void);
void MBCapsuleDuelDestroy(void);
void MBCapsuleFlower(void);
void MBCapsuleFlowerDestroy(void);
void MBCapsuleHammerBro(void);
void MBCapsuleHammerBroDestroy(void);
void MBCapsuleHanachan(void);
void MBCapsuleHanachanDestroy(void);
void MBCapsuleHanachanTeam(void);
void MBCapsuleHone(void);
void MBCapsuleHoneDestroy(void);
void MBCapsuleKamec(void);
void MBCapsuleKamecDestroy(void);
void MBCapsuleKinoko(void);
void MBCapsuleKinokoDestroy(void);
void MBCapsuleKokameck(void);
void MBCapsuleKokameckDestroy(void);
void MBCapsuleKoopa(void);
void MBCapsuleKoopaDestroy(void);
void MBCapsuleMKinoko(void);
void MBCapsuleMKinokoDestroy(void);
void MBCapsuleMic(void);
void MBCapsuleMicDestroy(void);
void MBCapsuleMiniKoopa(void);
void MBCapsuleMiniKoopaDestroy(void);
void MBCapsulePKinoko(void);
void MBCapsulePKinokoDestroy(void);
void MBCapsulePakkun(void);
void MBCapsulePakkunDestroy(void);
void MBCapsuleSKinoko(void);
void MBCapsuleSKinokoDestroy(void);
void MBCapsuleSnapShot(void);
void MBCapsuleSnapShotDestroy(void);
void MBCapsuleSpFire(void);
void MBCapsuleSpFireDestroy(void);
void MBCapsuleTaihou(void);
void MBCapsuleTaihouDestroy(void);
void MBCapsuleTaihouTeam(void);
void MBCapsuleTamagoDestroy(void);
void MBCapsuleTamagoTeam(void);
void MBCapsuleTeresa(void);
void MBCapsuleTeresaDestroy(void);
void MBCapsuleThrowman(void);
void MBCapsuleThrowmanDestroy(void);
void MBCapsuleTogezo(void);
void MBCapsuleTogezoDestroy(void);
void MBCapsuleTogezoMetal(void);
void MBCapsuleTogezoMotReset(CAPSULEMAINWORK *work);
void MBCapsuleTriKinoko(void);
void MBCapsuleTriKinokoDestroy(void);
void MBCapsuleTumuji(void);
void MBCapsuleTumujiDestroy(void);
void MBCapsuleTumujiMetal(void);
void MBCapsuleTumujiMotReset(CAPSULEMAINWORK *work);
void MBCapsuleTumujiTeam(void);
void MBCapsuleVaccum(void);
void MBCapsuleVaccumDestroy(void);
void MBCapsuleYariho(void);
void MBCapsuleYarihoDestroy(void);

void MBCapsuleNullExec(void);
void MBCapsuleNullDestroy(void);
void MBCapsuleDebugCam(void);
void MBCapsuleDebugCamDestroy(void);
void MBCapsuleDebugWarp(void);
void MBCapsuleDebugWarpDestroy(void);
void MBCapsuleDebugSetPos(void);
void MBCapsuleDebugSetPosDestroy(void);
void MBCapsuleDebugSetCapsule(void);
void MBCapsuleDebugSetCapsuleDestroy(void);
static CAPSULEFUNC defCapsuleFunc[54] = {
    {MBCapsuleKinoko, MBCapsuleKinokoDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsuleSKinoko, MBCapsuleSKinokoDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsulePKinoko, MBCapsulePKinokoDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsuleMKinoko, MBCapsuleMKinokoDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsuleHanachan, MBCapsuleHanachanDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsuleTaihou, MBCapsuleTaihouDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsuleHone, MBCapsuleHoneDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsuleNullExec, MBCapsuleNullDestroy, NULL, NULL, 0, 0, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 0, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 0, -1, 0},
    {MBCapsuleHammerBro, MBCapsuleHammerBroDestroy, NULL, NULL, 1, 2, 0x120000, 0},
    {MBCapsulePakkun, MBCapsulePakkunDestroy, NULL, NULL, 1, 2, 0x120000, 0},
    {MBCapsuleYariho, MBCapsuleYarihoDestroy, NULL, NULL, 1, 2, 0x130000, 0},
    {MBCapsuleKamec, MBCapsuleKamecDestroy, NULL, NULL, 1, 2, 0x120000, 0},
    {MBCapsuleKokameck, MBCapsuleKokameckDestroy, NULL, NULL, 1, 2, 0x120000, 0},
    {MBCapsuleThrowman, MBCapsuleThrowmanDestroy, NULL, NULL, 1, 2, 0x120000, 0},
    {MBCapsuleNullExec, MBCapsuleNullDestroy, NULL, NULL, 1, 2, -1, 0},
    {MBCapsuleTeresa, MBCapsuleTeresaDestroy, NULL, NULL, 1, 2, 0x120000, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleTogezo, MBCapsuleTogezoDestroy, MBCapsuleTogezoMetal, MBCapsuleTogezoMotReset, -1, 0, -1, 1},
    {MBCapsuleBiriQ, MBCapsuleBiriQDestroy, MBCapsuleBiriQMetal, MBCapsuleBiriQMotReset, -1, 0, -1, 1},
    {MBCapsuleTumuji, MBCapsuleTumujiDestroy, MBCapsuleTumujiMetal, MBCapsuleTumujiMotReset, -1, 0, -1, 1},
    {MBCapsuleDossun, MBCapsuleDossunDestroy, MBCapsuleDossunMetal, MBCapsuleDossunMotReset, -1, 0, -1, 1},
    {MBCapsuleDokan, MBCapsuleDokanDestroy, MBCapsuleDokanMetal, MBCapsuleDokanMotReset, -1, 0, -1, 1},
    {MBCapsuleBomhei, MBCapsuleBomheiDestroy, MBCapsuleBomheiMetal, MBCapsuleBomheiMotReset, -1, 0, -1, 1},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleSpFire, MBCapsuleSpFireDestroy, NULL, NULL, 0, 1, 0x100000, 0},
    {MBCapsuleFlower, MBCapsuleFlowerDestroy, NULL, NULL, 0, 1, 0x100000, 0},
    {MBCapsuleTamagoTeam, MBCapsuleTamagoDestroy, NULL, NULL, 0, 0, 0x100000, 0},
    {MBCapsuleVaccum, MBCapsuleVaccumDestroy, NULL, NULL, 0, 0, 0x100000, 0},
    {MBCapsuleBikkuri, MBCapsuleBikkuriDestroy, NULL, NULL, 0, 0, 0x100000, 0},
    {MBCapsuleTriKinoko, MBCapsuleTriKinokoDestroy, NULL, NULL, 0, 0, 0x100000, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleMiniKoopa, MBCapsuleMiniKoopaDestroy, NULL, NULL, 1, 2, 0x140000, 0},
    {MBCapsuleDuel, MBCapsuleDuelDestroy, NULL, NULL, 1, 1, 0x100000, 0},
    {MBCapsuleKoopa, MBCapsuleKoopaDestroy, NULL, NULL, 1, 1, 0x110000, 0},
    {MBCapsuleDonkey, MBCapsuleDonkeyDestroy, NULL, NULL, 1, 1, 0x110000, 0},
    {MBCapsuleMic, MBCapsuleMicDestroy, NULL, NULL, 1, 1, 0x100000, 0},
    {MBCapsuleSnapShot, MBCapsuleSnapShotDestroy, NULL, NULL, 1, 1, 0x110000, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleDebugCam, MBCapsuleDebugCamDestroy, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleDebugWarp, MBCapsuleDebugWarpDestroy, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleDebugSetPos, MBCapsuleDebugSetPosDestroy, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleDebugSetCapsule, MBCapsuleDebugSetCapsuleDestroy, NULL, NULL, 0, 1, -1, 0}
};

static CAPSULEFUNC defCapsuleFuncTeam[54] = {
    {MBCapsuleKinoko, MBCapsuleKinokoDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsuleSKinoko, MBCapsuleSKinokoDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsulePKinoko, MBCapsulePKinokoDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsuleMKinoko, MBCapsuleMKinokoDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsuleHanachanTeam, MBCapsuleHanachanDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsuleTaihouTeam, MBCapsuleTaihouDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsuleHone, MBCapsuleHoneDestroy, NULL, NULL, 2, 0, -1, 0},
    {MBCapsuleNullExec, MBCapsuleNullDestroy, NULL, NULL, 0, 0, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 0, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 0, -1, 0},
    {MBCapsuleHammerBro, MBCapsuleHammerBroDestroy, NULL, NULL, 1, 2, 0x120000, 0},
    {MBCapsulePakkun, MBCapsulePakkunDestroy, NULL, NULL, 1, 2, 0x120000, 0},
    {MBCapsuleYariho, MBCapsuleYarihoDestroy, NULL, NULL, 1, 2, 0x130000, 0},
    {MBCapsuleKamec, MBCapsuleKamecDestroy, NULL, NULL, 1, 2, 0x120000, 0},
    {MBCapsuleKokameck, MBCapsuleKokameckDestroy, NULL, NULL, 1, 2, 0x120000, 0},
    {MBCapsuleThrowman, MBCapsuleThrowmanDestroy, NULL, NULL, 1, 2, 0x120000, 0},
    {MBCapsuleNullExec, MBCapsuleNullDestroy, NULL, NULL, 1, 2, -1, 0},
    {MBCapsuleTeresa, MBCapsuleTeresaDestroy, NULL, NULL, 1, 2, 0x120000, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleTogezo, MBCapsuleTogezoDestroy, MBCapsuleTogezoMetal, MBCapsuleTogezoMotReset, -1, 0, -1, 1},
    {MBCapsuleBiriQ, MBCapsuleBiriQDestroy, MBCapsuleBiriQMetal, MBCapsuleBiriQMotReset, -1, 0, -1, 1},
    {MBCapsuleTumujiTeam, MBCapsuleTumujiDestroy, MBCapsuleTumujiMetal, MBCapsuleTumujiMotReset, -1, 0, -1, 1},
    {MBCapsuleDossunTeam, MBCapsuleDossunDestroy, MBCapsuleDossunMetal, MBCapsuleDossunMotReset, -1, 0, -1, 1},
    {MBCapsuleDokanTeam, MBCapsuleDokanDestroy, MBCapsuleDokanMetal, MBCapsuleDokanMotReset, -1, 0, -1, 1},
    {MBCapsuleBomheiTeam, MBCapsuleBomheiDestroy, MBCapsuleBomheiMetal, MBCapsuleBomheiMotReset, -1, 0, -1, 1},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleSpFire, MBCapsuleSpFireDestroy, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleFlower, MBCapsuleFlowerDestroy, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleTamagoTeam, MBCapsuleTamagoDestroy, NULL, NULL, 0, 0, 0x100000, 0},
    {MBCapsuleVaccum, MBCapsuleVaccumDestroy, NULL, NULL, 0, 0, 0x100000, 0},
    {MBCapsuleBikkuri, MBCapsuleBikkuriDestroy, NULL, NULL, 0, 0, -1, 0},
    {MBCapsuleTriKinoko, MBCapsuleTriKinokoDestroy, NULL, NULL, 0, 0, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleMiniKoopa, MBCapsuleMiniKoopaDestroy, NULL, NULL, 1, 2, 0x140000, 0},
    {MBCapsuleDuel, MBCapsuleDuelDestroy, NULL, NULL, 1, 1, 0x100000, 0},
    {MBCapsuleKoopa, MBCapsuleKoopaDestroy, NULL, NULL, 1, 1, 0x110000, 0},
    {MBCapsuleDonkey, MBCapsuleDonkeyDestroy, NULL, NULL, 1, 1, 0x110000, 0},
    {MBCapsuleMic, MBCapsuleMicDestroy, NULL, NULL, 1, 1, 0x100000, 0},
    {MBCapsuleSnapShot, MBCapsuleSnapShotDestroy, NULL, NULL, 1, 1, 0x110000, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {NULL, NULL, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleDebugCam, MBCapsuleDebugCamDestroy, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleDebugWarp, MBCapsuleDebugWarpDestroy, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleDebugSetPos, MBCapsuleDebugSetPosDestroy, NULL, NULL, 0, 1, -1, 0},
    {MBCapsuleDebugSetCapsule, MBCapsuleDebugSetCapsuleDestroy, NULL, NULL, 0, 1, -1, 0}
};

int MBMasuTypeGet(s16 id);
s16 MBCapsuleUseModeGet(s16 value);
BOOL MBPlayerGrpCheckSame(int playerNo, int otherNo);
s32 _CheckFlag(u32 flag);

void MBWalkNumDispSet(int playerNo, BOOL disp);
void *MBPlayerWorkGet(int playerNo);


s16 MBCapsuleImageTypeGet(s16 masuId);
void MBPlayerBiriQSet(int playerNo, BOOL on);
s16 MBCapsuleMasuIdGet(s16 value);
void MBPlayerPosFixSnapSetAll(BOOL on);
void _SetFlag(u32 flag);

#define CAPSULE_EVENT_WORK_INIT(work, player, capsule, masu) \
    work = MBMalloc(sizeof(CAPSULEMAINWORK)); \
    work->playerNo = (player); \
    work->targetPlayerNo = -1; \
    work->capsuleNo = (capsule); \
    work->unk14 = 0; \
    work->unk1C = 0; \
    work->unk18 = 0; \
    work->masuId = (masu); \
    work->masuIdNext = -1

void MBBiriQShock(CAPSULEMAINWORK *work);
void HuPrcEnd(void);

int MBCapsuleBonusCoinGet(int playerNo, int coinNum);
void MBTopWinInsertMesSet(u32 insertMes, int insertMesNo);

static int CapsuleCoinGiveNum;

typedef struct CapsuleCoinGiveWork_ {
    /* 0x0 */ int playerNo;
    /* 0x4 */ int coinNum;
    /* 0x8 */ int sign;
} CAPSULECOINGIVEWORK;

static GXColor ev_CapsuleRandomColorTbl[7] = {{255,127,127,255},{255,127,64,255},{255,255,127,255},{127,255,127,255},{127,127,255,255},{64,64,255,255},{255,127,255,255}};
static HuVecF capsuleViewOfs = {0.0f, 100.0f, 0.0f};
void MBCameraPlayerViewSet(s16 playerNo, const HuVecF *rot, const HuVecF *offset, float zoom,
                           float fov, s16 maxTime);
void MBCameraPlayerViewNextSet(int playerNo, int viewNo);
void MBStatusDispFocusSet(int playerNo, BOOL dispF);


void MBFlowerBegin(int playerNo, int walkNum);
void MBFlowerMain(int playerNo);
void MBTamagoBegin(int playerNo, int walkNum);
void MBTamagoMain(int playerNo);
void MBSpFireStart(int playerNo);
void MBSpFireMain(int playerNo, int walkNum, int firstF);
void MBSpFireEnd(int playerNo);
void MBBikkuriBegin(int playerNo, int flag1, int flag2);
void MBBikkuriMain(int playerNo, int walkNum);
void MBBikkuriEnd(int playerNo);


int MBMotionGet(s16 modelId);
float MBMotionTimeGet(s16 modelId);
void MBMotionSet(s16 modelId, int motNo, u32 attr);
float MBMotionMaxTimeGet(s16 modelId);
void MBMotionTimeSet(s16 modelId, float time);
void MBMotionShiftSet(s16 modelId, int motNo, float start, float end, u32 attr);
int MBMotionEndCheck(s16 modelId);

int MBPlayerGrpFindPlayer(int grp, int index);

#define CAPSULE_PLAYER_WINLOSE(playerNo, teamF, motLoadF, waitF, motNo, seId) \
    do { \
        int p1; \
        int p2; \
        int grp; \
        \
        if (teamF && GWTeamFGet()) { \
            grp = CapsuleGrpGet(playerNo); \
            p1 = playerNo; \
            if (playerNo == MBPlayerGrpFindPlayer(grp, 0)) { \
                p2 = MBPlayerGrpFindPlayer(grp, 1); \
            } else { \
                p2 = MBPlayerGrpFindPlayer(grp, 0); \
            } \
        } else { \
            p1 = playerNo; \
            p2 = -1; \
        } \
        if (motLoadF) { \
            MBPlayerCommonMotionCreate(p1, motNo); \
            if (p2 >= 0) { \
                MBPlayerCommonMotionCreate(p2, motNo); \
            } \
        } \
        MBPlayerWinLoseVoicePlay(p1, motNo, seId); \
        CapsulePlayerMotionAdd(p1, 0, 0, motNo, 1, 0, 0x40000001, 1, 1); \
        if (p2 >= 0) { \
            MBPlayerWinLoseVoicePlay(p2, motNo, seId); \
            CapsulePlayerMotionAdd(p2, 0, 0, motNo, 1, 0, 0x40000001, 1, 1); \
        } \
        if (waitF || motLoadF) { \
            HuPrcSleep(75); \
            if (motLoadF) { \
                MBPlayerCommonMotionKill(p1, motNo); \
                if (p2 >= 0) { \
                    MBPlayerCommonMotionKill(p2, motNo); \
                } \
            } \
        } \
    } while (0)
/* Forward declarations (file is ordered by address). */
int MBCapsuleCall(int playerNo, int value);
int MBCapsuleLandCall(int playerNo, int value);
int MBCapsuleTrapCall(int playerNo, int value);
int MBCapsuleBegin(int playerNo, int prevMasuId, int masuId);
void MBCapsuleEnd(int playerNo);
static int CapsuleCallStart(int playerNo, int value);
static int CapsuleLandCall(int playerNo, int value);
static int CapsuleTrapCall(int playerNo, int value);
static int CapsuleApplyEffStart(int playerNo, int prevMasuId, int masuId);
void MBMasuDuelEvent(int playerNo, int masuId, int flag);
void MBMasuDonkeyEvent(int playerNo);
void MBMasuKoopaEvent(int playerNo);
void MBMasuMicEvent(int playerNo);
void fn_801F7104(void);
void MBMasuDuelReturnEvent(int playerNo);
void MBMasuDonkeyReturnEvent(int playerNo);
void MBMasuKoopaReturnEvent(int playerNo);
void MBMasuMicReturnEvent(int playerNo);
void MBMasuMetalEvent(int playerNo);
void MBCapsuleMetalOnEvent(int playerNo, BOOL flag);
int MBCapsuleMetalTimeGet(int playerNo);
static void CapsuleMetalObj(OMOBJ *obj);
void MBCapsuleBiriQShockEvent(int playerNo);
static void CapsuleBiriQShock(void);
static void CapsuleBiriQShockDestroy(void);
void MBCapsuleSnapShotEvent(void);
BOOL MBCapsuleSnapShotEnableGet(void);
void MBCapsuleSnapShotHookSet(void (*hook)(BOOL on));
void MBCapsuleBonusCoinGive(int playerNo, int coinNum, int sign);
void MBCapsuleCoinGive(int playerNo, int coinNum, int num, int sign);
void MBCapsuleCoinGiveEvent(int playerNo, int coinNum, BOOL waitF, int sign);
BOOL MBCapsuleCoinGiveCheck(int playerNo);
static void CapsuleCoinGiveMain(void);
static void CapsuleCoinGiveDestroy(void);
static void CapsuleCoinGiveWin(void);
void MBCapsuleEventSet(int playerNo, int masuId);
void MBCapsulePrevEventSet(int playerNo, int masuId);
void MBCapsuleKinokoSai(int playerNo);
void fn_801F7CD8(void);
void fn_801F7CDC(void);
int fn_801F7CE0(void);
int fn_801F7CE8(void);
int fn_801F7CF0(void);
int fn_801F7CF8(void);
int fn_801F7D00(void);
int fn_801F7D08(void);
int fn_801F7D10(void);
void fn_801F7D18(void);
void MBCapsuleObjectSetup(void);
void MBCapsuleFuncSet(int capsuleNo, CAPSULEFUNC *func);
static void CapsuleDestroy(void);
static void CapsuleKill(CAPSULEMAINWORK *work);
int MBCapsuleWorkFind(int playerNo);
int MBCapsuleWorkTypeFind(int playerNo, int capsuleNo);
int MBCapsuleWorkMasuFind(int playerNo, int masuId, int capsuleNo);
int MBCapsuleWorkTrapFind(int playerNo, int masuId, int capsuleNo);
static void CapsuleCall(CAPSULEMAINWORK *parent, int waitF);
void MBCapsuleReadyWait(CAPSULEMAINWORK *work);
static void CapsuleDataCreate(CAPSULEDATAAREA *data, int capsuleNo);
static void CapsuleDataKill(CAPSULEDATAAREA *data);
static void CapsuleDataUpdate(OMOBJ *obj);
s16 MBCapsulePlayerMotionCreate(CAPSULEDATAAREA *work, int playerNo, int dataNum);
s16 MBCapsuleCommonMotionCreate(CAPSULEDATAAREA *data, int playerNo, int motNo);
void MBCapsuleCommonMotionKill(CAPSULEDATAAREA *data, int playerNo, int motNo);
int MBCapsuleModelCreate( CAPSULEDATAAREA *work, int dataNum, int *motFile, BOOL linkF, int delay, BOOL dvdF);
void MBCapsuleModelPosSet(CAPSULEDATAAREA *work, int objId, int masuId, HuVecF *pos);
void MBCapsulePlayerPosSet( CAPSULEDATAAREA *work, int playerNo, int masuId, HuVecF *pos);
void MBCapsuleModelClose(CAPSULEDATAAREA *work, int objId);
s16 MBCapsuleSprCreate(CAPSULEDATAAREA *work, unsigned int dataNum, s16 prio, s16 bank);
void MBCapsuleSprClose(CAPSULEDATAAREA *work, s16 sprId);
void *MBCapsuleMalloc(CAPSULEDATAAREA *work, int size);
void MBCapsuleMallocClose(CAPSULEDATAAREA *work, void *ptr);
void MBCapsuleLandExec(int playerNo, int masuId, BOOL createF, BOOL mode, BOOL keepCapsuleF);
static void CapsuleLandMain(void);
static void CapsuleLandDestroy(void);
void MBCapsuleNullExec(void);
void MBCapsuleNullDestroy(void);
void MBCapsuleDebugCam(void);
void MBCapsuleDebugCamDestroy(void);
static void CapsuleDebugWarpPlayer(int playerNo, int masuId);
void MBCapsuleDebugWarp(void);
void MBCapsuleDebugWarpDestroy(void);
void MBCapsuleDebugSetPos(void);
void MBCapsuleDebugSetPosDestroy(void);
void MBCapsuleDebugSetCapsule(void);
void MBCapsuleDebugSetCapsuleDestroy(void);
void MBCapsuleStatusDispSet(int leftPlayer, int rightPlayer, BOOL waitF);
void MBCapsuleDuelStatusOffSet(int leftPlayer, int rightPlayer, BOOL waitF);
void MBCapsuleDuelStatusOnSet(int leftPlayer, int rightPlayer, BOOL waitF);
void MBCapsuleDuelStatusDispSet(int leftPlayer, int rightPlayer, BOOL waitF);
void MBCapsuleStatusDispSetAll(BOOL dispF, BOOL waitF);
BOOL MBCapsuleStatusDispCheck(int playerNo);
void MBPlayerMoveObjInit(void);
void MBPlayerMoveHitCreate(int playerNo, BOOL useMotF, BOOL useShiftF);
void MBPlayerMoveEjectCreate(int playerNo, BOOL useShiftF);
void MBPlayerMoveIdleCreate(int playerNo, int moveTime);
void MBPlayerMoveMinYSet(int playerNo, float minY);
void MBPlayerMoveVelSet(int playerNo, float gravityStep, HuVecF *moveDir);
void MBPlayerMoveObjExec(OMOBJ *obj);
BOOL MBPlayerMoveObjCheck(int playerNo);
void MBPlayerMoveObjClose(int playerNo);
void MBPlayerMoveObjKill(void);
OMOBJ *MBCapsuleExplodeEffCreate(void);
OMOBJ *MBCapsuleExhaustEffCreate(void);
void MBCapsuleExplodeEffUpdate(OMOBJ *obj);
void MBCapsuleExplodeEffKill(OMOBJ *obj);
int MBCapsuleExplodeEffAnimGet(OMOBJ *obj);
void MBCapsuleExplodeEffAnimSet(OMOBJ *obj, int dataNum);
int MBCapsuleExplodeEffAdd(OMOBJ *obj, HuVecF pos, HuVecF vel, float active, float angleStep, float fadeStep, GXColor color);
int MBCapsuleExplodeEffAdd2(OMOBJ *obj, HuVecF *pos, int time, float active, float scale);
void MBCapsuleExplodeEffScaleSet(OMOBJ *obj, int index, float scale);
int MBCapsuleKillerDustEffAdd(OMOBJ *obj, HuVecF pos, HuVecF vel, float active, float angleStep, float distance, float fadeStep, GXColor color);
void MBCapsuleExplodeEffCircleAdd(OMOBJ *obj, HuVecF *posP, float radius, float scale, float angle);
void MBCapsuleDustCloudAdd(OMOBJ *obj, HuVecF *posP);
void MBCapsuleDustExplodeAdd(OMOBJ *obj, HuVecF *posP);
void MBCapsuleDustHeavyAdd(OMOBJ *obj, HuVecF *posP);
void MBCapsuleDustMultiAdd(OMOBJ *obj, HuVecF *posP, HuVecF *rotP, int num);
void MBCapsuleDustHeavyAdd2(OMOBJ *obj, HuVecF *posP, HuVecF *rotP, int num);
OMOBJ *MBCapsuleBoostEffCreate(void);
void MBCapsuleBoostEffUpdate(OMOBJ *obj);
void MBCapsuleBoostEffKill(OMOBJ *obj);
int MBCapsuleBoostEffTimeGet(OMOBJ *obj);
void MBCapsuleBoostEffBlendModeSet(OMOBJ *obj, int blendMode);
int MBCapsuleBoostEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel, float active, float angleStep, int time, GXColor *color);
OMOBJ *MBCapsuleSnowEffCreate(void);
void MBCapsuleSnowEffUpdate(OMOBJ *obj);
void MBCapsuleSnowEffKill(OMOBJ *obj);
int MBCapsuleSnowEffDispGet(OMOBJ *obj);
int MBCapsuleSnowEffAdd(OMOBJ *obj, HuVecF *pos, int time);
OMOBJ *MBCapsuleGlowEffCreate(void);
OMOBJ *MBCapsuleGlowFireEffCreate(void);
OMOBJ *MBCapsuleGlowEffCreate2(void);
void MBCapsuleGlowEffUpdate(OMOBJ *obj);
void MBCapsuleGlowEffKill(OMOBJ *obj);
int MBCapsuleGlowEffDispGet(OMOBJ *obj);
void MBCapsuleGlowEffPatSet(OMOBJ *obj, int renderBlendMode);
void MBCapsuleGlowEffBlendModeSet(OMOBJ *obj, int counterFlags);
void MBCapsuleGlowEffAnimSet(OMOBJ *obj, int dataNum);
void MBCapsuleGlowEffAnimSet2(OMOBJ *obj, int dataNum, int xNum, int yNum);
int MBCapsuleGlowEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel, int time, float scale, float angleStep, float gravityStep, GXColor *color);
void MBCapsuleGlowEffColorSet(OMOBJ *obj, int index, GXColor *color);
void MBCapsuleGlowEffSzeSet(OMOBJ *obj, int index, int pat);
int MBCapsuleKinokoGlowEffAdd(OMOBJ *obj, HuVecF *posP, int time, float scale, float xRange, float yRange, float zRange, int type, GXColor *colorP);
void MBCapsuleKinokoGlowEffAdd2(OMOBJ *obj, HuVecF *posP, int time, float scale, float xRange, float yRange, float zRange, int type);
int MBCapsuleKinokoGlowEffTimeSet(OMOBJ *obj, int index, int motionMode, int phase);
void MBCapsuleCoinGlowEffAdd(OMOBJ *obj, HuVecF *posP, HuVecF *rotP);
void MBCapsuleBomheiGlowEffAdd(OMOBJ *obj, HuVecF *posP, HuVecF *rotP);
OMOBJ *MBCapsuleFireEffCreate(void);
void MBCapsuleFireEffUpdate(OMOBJ *obj);
void MBCapsuleFireEffKill(OMOBJ *obj);
int MBCapsuleFireEffDispGet(OMOBJ *obj);
int MBCapsuleFireEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel, int time, float active, float angleStep, float gravity, int type);
void MBCapsuleFireEffAddMulti(OMOBJ *obj, HuVecF *pos, int time, float active, float scale, int type);
OMOBJ *MBCapsuleRingEffCreate(void);
OMOBJ *MBCapsuleRingHitEffCreate(void);
void MBCapsuleRingEffUpdate(OMOBJ *obj);
void MBCapsuleRingEffKill(OMOBJ *obj);
int MBCapsuleRingEffDispGet(OMOBJ *obj);
int MBCapsuleRingEffAdd(OMOBJ *obj, HuVecF pos, HuVecF rot, HuVecF scale, int unk10, int unk14, int index, GXColor color);
void MBCapsuleRingHitEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *rot, HuVecF *scale);
void MBCapsuleRingEffAnimSet(OMOBJ *obj, int index, int dataNum);
OMOBJ *MBCapsuleElectricEffCreate(void);
void MBCapsuleElectricEffUpdate(OMOBJ *obj);
void MBCapsuleElectricEffKill(OMOBJ *obj);
int MBCapsuleElectricEffDispGet(OMOBJ *obj);
int MBCapsuleElectricEffAdd(OMOBJ *obj, HuVecF *pos, int time, int bank);
void MBCapsuleElectricEffModelSet(OMOBJ *obj, int modelId, int effectId, HuVecF *offset);
OMOBJ *MBCapsuleStarEffCreate(float yOffset, float widthSpread);
void MBCapsuleStarEffUpdate(OMOBJ *obj);
void MBCapsuleStarEffKill(OMOBJ *obj);
void MBCapsuleStarEffDraw(HU3D_MODEL *modelP, Mtx *mtx);
int MBCapsuleStarEffAdd(OMOBJ *obj, HuVecF *unk04, HuVecF *unk08, HuVecF *unk0C, float unk14, int unk10);
void MBCapsuleStarEffAlphaSet(OMOBJ *obj, float alpha);
void MBCapsuleStarEffTransformSet(OMOBJ *obj, HuVecF *pos, HuVecF *rot, Mtx *mtx);
OMOBJ *MBCapsuleShootEffCreate(void);
OMOBJ *MBCapsuleShootEffCreate2(void);
void MBCapsuleShootEffUpdate(OMOBJ *obj);
void MBCapsuleShootEffKill(OMOBJ *obj);
int MBCapsuleShootEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *rotA, HuVecF *rotB, float radius, float particleScale, int time);
void MBCapsuleShootEffTransformSet(OMOBJ *obj, HuVecF *pos, HuVecF *rot, Mtx *mtx);
OMOBJ *MBCapsuleMasuEffCreate(void);
void MBCapsuleMasuEffUpdate(OMOBJ *obj);
void MBCapsuleMasuEffKill(OMOBJ *obj);
int MBCapsuleMasuEffAdd(OMOBJ *obj, int playerNo, int unk, int masuId, int time);
OMOBJ *MBCapsuleCoinEffCreate(void);
void MBCapsuleCoinEffUpdate(OMOBJ *obj);
void MBCapsuleCoinEffKill(OMOBJ *obj);
int MBCapsuleCoinEffNumGet(OMOBJ *obj);
int MBCapsuleCoinEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel, float scale, float gravity, int time, int arg);
BOOL MBCapsuleCoinEffMaxYSet(OMOBJ *obj, int coinNo, float maxY);
void MBCapsuleCoinShardEffAdd(OMOBJ *obj, HuVecF *pos, int num);
void MBCapsuleCoinGlowSet(OMOBJ *obj, OMOBJ *glowObj);
void MBCapsuleCoinAddExec( OMOBJ *obj, int playerNo, int coinNum, BOOL highF);
static void CapsuleCoinAddExec(OMOBJ *obj, int playerNo, int coinNum, BOOL highF, void (*hook)(void));
OMOBJ *MBCapsuleCoinManCreate(void);
void MBCapsuleCoinManUpdate(OMOBJ *obj);
void MBCapsuleCoinManKill(OMOBJ *obj);
int MBCapsuleCoinManNumGet(OMOBJ *obj);
int MBCapsuleCoinManObjAdd(OMOBJ *obj, HuVecF *pos, HuVecF *targetPos, float scale, float arcHeight, int timeMax, int playerNo, int coinNum, int screenSpaceF);
int MBCapsuleCoinManAdd2(OMOBJ *obj, int mode, int playerNo, int coinNum);
int MBCapsuleCoinManAdd(OMOBJ *obj, HuVecF *from, HuVecF *to, int playerNo, BOOL coinNum);
OMOBJ *MBCapsuleStarManCreate(void);
void MBCapsuleStarManUpdate(OMOBJ *obj);
void MBCapsuleStarManKill(OMOBJ *obj);
int MBCapsuleStarManNumGet(OMOBJ *obj);
int MBCapsuleStarManObjAdd(OMOBJ *obj, HuVecF *pos, HuVecF *targetPos, float scale, float arcHeight, int timeMax, int playerNo, int starNum, int screenSpaceF);
int MBCapsuleStarManAdd2(OMOBJ *obj, int mode, int playerNo, int starNum);
int MBCapsuleStarManAdd(OMOBJ *obj, HuVecF *from, HuVecF *to, int playerNo, BOOL starNum);
OMOBJ *MBCapsuleLoseEffCreate(void);
void MBCapsuleLoseEffUpdate(OMOBJ *obj);
void MBCapsuleLoseEffKill(OMOBJ *obj);
int MBCapsuleLoseEffNumGet(OMOBJ *obj);
int MBCapsuleLoseEffObjAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel, float scale, int time, int capsuleNo);
void MBCapsuleLoseEffAdd(OMOBJ *obj, int playerNo, int count, float radius);
static void VacuumEffAdd(CAPVACUUMCOIN *coin, HuVecF *pos, float scale, float spread);
static void VacuumEffAdd2(CAPVACUUMCOIN *coin);
void MBCapsuleVacuumEffCreate(void);
void MBCapsuleVacuumEffUpdate(OMOBJ *obj);
void MBCapsuleVacuumEffKill(void);
void MBCapsuleVacuumEffAdd(HuVecF *pos, BOOL delayF);
void MBCapsuleVacuumEffTPLvlSet(float tpLvl);
void MBCapsuleVacuumCoinCreate(void);
int MBCapsuleVacuumCoinReset(HuVecF *pos, BOOL delayF);
void MBCapsuleVacuumCoinUpdate(OMOBJ *obj);
int MBCapsuleVacuumCoinNumGet(void);
void MBCapsuleVacuumCoinKill(void);
void MBCapsuleVacuumCoinPosSet(HuVecF *start, HuVecF *end);
static s16 CapsuleEffCreate(ANIMDATA *animP, s16 max);
static s16 CapsuleEffLink(s16 srcModelId);
static void CapsuleEffDraw(HU3D_MODEL *modelP, Mtx *mtx);
static void CapsuleEffUpdate(CAPEFFPARTICLESYSTEMWORK *workP, HuVecF *vertexP, Mtx mtxInv, float scale);
static void CapsuleEffDataSet(s16 modelId, HuVecF *vtx, HuVec2f *grid, int gridNum);
static void CapsuleEffGridSet(s16 modelId, int xNum, int yNum, int mode);
static void CapsuleEffVertexCreate(s16 modelId);
void MBCapsuleEffColorSet(GXColor *color, int colorNo);
BOOL MBCapsulePlayerMotShiftCheck(int playerNo);
void MBCapsulePlayerMotShiftSet( int modelId, int motionNo, u32 attr, BOOL shiftF);
void MBCapsulePlayerMotShiftWait( int playerNo, int motionNo, u32 attr, BOOL shiftF);
void MBCapsuleModelMotionSet(int modelId, int time, int motNo, int nextMotNo, u32 attr, u32 nextAttr, BOOL shiftF, BOOL nextShiftF);
void MBCapsuleModelMotionUpdate(OMOBJ *obj);
static inline void CapsulePlayerMotionAdd(int playerNo, int time, int delay, int motNo, int nextMotNo, u32 attr, int unk1C, BOOL shiftF, u32 nextAttr);
void MBCapsulePlayerMotionSet(int playerNo, int time, int motNo, int nextMotNo, u32 attr, int unk1C, BOOL shiftF, u32 nextAttr);
void MBCapsulePlayerMotionSet2(int playerNo, int time, int delay, int motNo, int nextMotNo, u32 attr, int unk1C, BOOL shiftF, u32 nextAttr);
void MBCapsulePlayerMotionUpdate(OMOBJ *obj);
void MBCapsulePlayerIdleWait(int modelId, int motNo, int nextMotNo, u32 attr, BOOL waitF);
void MBCapsulePlayerWinPlay(int playerNo, int teamF, int motLoadF);
void MBCapsulePlayerLosePlay(int playerNo, int teamF, int motLoadF);
void MBCapsulePlayerWinPlay2(int playerNo, int teamF, int motLoadF, int waitF);
void MBCapsulePlayerLosePlay2(int playerNo, int teamF, int motLoadF, int waitF);
void MBCapsulePlayerIdleSet(void);
void MBCapsulePlayerRotate(int playerNo, float angle);
int MBCapsulePlayerSquishSet(int *playerNo, int masuId);
int MBCapsulePlayerSquishVibrateSet(int *out, int masuId, BOOL voiceF);
void MBCapsulePlayerStunSet(int *playerNo, int playerNum, int waitTime);
void MBCapsulePlayerShockSet(int playerNo);
static void CameraViewSet(int playerNo, int viewNo);
static void CameraViewSet2(int playerNo, int viewNo, int camF);
static void CameraViewNextSet(int playerNo, int capsuleNo);
static void StatusDispReset(int playerNo, int capsuleNo);
void MBCapsuleVibrate(int type);
BOOL MBCapsuleCullPlayerCheck(int playerNo);
BOOL MBCapsuleCullCheck(int playerNo, int masuId);
BOOL MBCapsulePointCullCheck(HuVecF *pos);
int MBCapsulePlayerMasuNumGet(int masuId);
int MBCapsulePlayerNoSearch(int playerNo);
int MBCapsulePlayerOrderGet( int *order, int excludePlayer, int priorityPlayer, BOOL orderF);
int MBCapsuleCoinDispExec(int playerNo, int coinNum, BOOL winMotF, BOOL waitF);
BOOL MBCapsuleMasuMoveCheck(int masuId);
s16 MBCapsuleMasuNextGet(s16 masuId, HuVecF *pos);
s16 MBCapsuleMasuFireNextGet(s16 masuId, HuVecF *pos);
s16 MBCapsuleMasuPrevFlagGet(s16 masuId, HuVecF *pos);
s16 MBCapsuleMasuPrevGet(s16 masuId, HuVecF *pos);
int MBCapsuleComBestGet(int playerNo, int selection);
int MBCapsuleComMasuBestGet(int playerNo, int selection, BOOL sameF);
int MBCapsulePlayerBestGet(int playerNo, int selection, int *playerList, int playerNum);
int MBCapsulePlayerRankGet( int playerNo, int selection, int *playerList, int playerNum);
int MBCapsulePlayerCoinSubGet(int playerNo, int coinNum);
float MBCapsuleAngleWrap(float a, float b);
float MBCapsuleAngleLerp(float a, float b, float t);
float MBCapsuleAngleSumLerp(float t, float a, float b);
static float CapsuleRotCamera(float angle);
void MBCapsuleVecChase(float weight, HuVecF *src, HuVecF *target, HuVecF *out);
void MBCapsuleMtxChase(float t, HuVecF *cur, HuVecF *target, HuVecF *out);
void MBCapsuleVecRotGet(HuVecF *vec, HuVecF *rot);
void MBCapsuleColorLerp(float t, GXColor *a, GXColor *b, GXColor *out);
void MBCapsuleHermiteConstGet(float t, float *a, float *b, float *c, float *d);
float MBCapsuleHermiteConstGet2(float t, float a, float b, float c, float d);
void MBCapsuleHermiteGetV(float t, HuVecF *a, HuVecF *b, HuVecF *c, HuVecF *d, HuVecF *out);
float MBCapsuleBezierGet(float t, float a, float b, float c);
void MBCapsuleBezierGetV(float t, float *a, float *b, float *c, float *out);
float MBCapsuleBezierSlopeGet(float t, float a, float b, float c);
void MBCapsuleBezierNormGetV(float t, float *a, float *b, float *c, float *out);


static inline float CapsuleSinDeg(float deg)
{
    return MBSinDeg(deg);
}

static inline float CapsuleCosDeg(float deg)
{
    return MBCosDeg(deg);
}

static inline int CapsuleGrpGet(int playerNo)
{
    return GwPlayer[playerNo].grp;
}

int MBCapsuleCall(int playerNo, int value)
{
    int result = CapsuleCallStart(playerNo, value);
    return result;
}

int MBCapsuleLandCall(int playerNo, int value)
{
    int result;

    if (MBPlayerMoveFlagCheck2(playerNo)) {
        return 0;
    }
    result = CapsuleLandCall(playerNo, value);
    return result;
}

int MBCapsuleTrapCall(int playerNo, int value)
{
    int result;

    if (MBPlayerMoveFlagCheck2(playerNo)) {
        return 0;
    }
    switch (GwPlayer[playerNo].charNo) {
        case 2:
        case 5:
            if (MBPlayerStatusEffGet(playerNo) == 9) {
                return 0;
            }
        case 3:
        case 10:
            if (MBPlayerStatusEffGet(playerNo) == 10) {
                return 0;
            }
        default:
            if (MBPlayerStatusEffGet(playerNo) == 11) {
                return 0;
            }
    }
    result = CapsuleTrapCall(playerNo, value);
    return result;
}

/* Per-step hook while a player walks: dispatches status-effect handlers. */
int MBCapsuleBegin(int playerNo, int prevMasuId, int masuId)
{
    int firstF = 0;
    int result;

    if (MBPlayerMoveFlagCheck2(playerNo)) {
        if (MBPlayerStatusEffGet(playerNo) == 9) {
            MBFlowerBegin(playerNo, masuId);
        }
        return 0;
    }
    if (masuId <= 0) {
        return 0;
    }
    switch (GwPlayer[playerNo].charNo) {
        case 2:
        case 5:
            if (MBPlayerStatusEffGet(playerNo) == 9) {
                MBFlowerBegin(playerNo, masuId);
                return 0;
            }
            break;
        case 3:
        case 10:
            if (MBPlayerStatusEffGet(playerNo) == 10) {
                MBTamagoBegin(playerNo, masuId);
                return 0;
            }
            break;
    }
    if (MBPlayerStatusEffGet(playerNo) == 8) {
        if (spFirePlayerPrev != playerNo) {
            MBSpFireStart(playerNo);
            firstF = 1;
            spFirePlayerPrev = playerNo;
        }
        MBSpFireMain(playerNo, masuId, firstF);
    }
    if (MBPlayerStatusEffGet(playerNo) == 11) {
        if (MBBikkuriPlayerPrev != playerNo) {
            MBBikkuriBegin(playerNo, 0, 1);
            MBBikkuriPlayerPrev = playerNo;
        }
        MBBikkuriMain(playerNo, masuId);
        return 0;
    }
    result = CapsuleApplyEffStart(playerNo, prevMasuId, masuId);
    return result;
}

void MBCapsuleEnd(int playerNo)
{
    spFirePlayerPrev = -1;
    MBBikkuriPlayerPrev = -1;
    switch (GwPlayer[playerNo].charNo) {
        case 2:
        case 5:
            if (MBPlayerStatusEffGet(playerNo) == 9) {
                MBFlowerMain(playerNo);
            }
            break;
        case 3:
        case 10:
            if (MBPlayerStatusEffGet(playerNo) == 10) {
                MBTamagoMain(playerNo);
            }
            break;
    }
    if (MBPlayerStatusEffGet(playerNo) == 8) {
        MBSpFireEnd(playerNo);
    }
    if (MBPlayerStatusEffGet(playerNo) == 11) {
        MBBikkuriEnd(playerNo);
    }
}

static int CapsuleCallStart(int playerNo, int value)
{
    int viewNo;
    int moveF = 0;
    int masuId;
    int targetNo;
    CAPSULEMAINWORK *work;

    masuId = GwPlayer[playerNo].masuId;
    targetNo = (s16)MBCapsuleValuePlayerIdGet(value);
    value = (s16)MBCapsuleValueMasuIdGet(value);
    if (!MBCapsuleValidCheck(value)) {
        return 0;
    }
    omVibrate(playerNo, 20, 4, 4);
    work = MBMalloc(sizeof(CAPSULEMAINWORK));
    work->playerNo = playerNo;
    work->targetPlayerNo = targetNo;
    work->capsuleNo = value;
    work->unk14 = 1;
    work->unk1C = 0;
    work->unk18 = 0;
    work->masuId = GwPlayer[work->playerNo].masuId;
    work->masuIdNext = MBCapsuleMasuNextGet(work->masuId, NULL);
    memset(&work->flags, 0, 4);
    masuId = work->masuId;
    viewNo = MBCameraViewNoGet();
    CameraViewNextSet(work->playerNo, work->capsuleNo);
    StatusDispReset(work->playerNo, work->capsuleNo);
    CapsuleCall(work, 1);
    MBCapsuleStatusDispSetAll(1, 1);
    MBCameraPlayerViewNextSet(work->playerNo, 0);
    if (masuId != GwPlayer[work->playerNo].masuId || work->flags.endF) {
        HuMemDirectFree(work);
        return 0;
    }
    HuMemDirectFree(work);
    return 0;
}

/* Handles landing on a capsule space. Returns 0 when the landing was consumed. */
static int CapsuleLandCall(int playerNo, int value)
{
    int masuId;
    int targetNo;
    int viewNo;
    CAPSULEMAINWORK *work;

    masuId = GwPlayer[playerNo].masuId;
    if (playerNo == capsuleEventPrevPlayer && capsuleEventPrevMasu == GwPlayer[playerNo].masuId) {
        capsuleEventPrevMasu = -1;
        capsuleEventPrevPlayer = -1;
        return 1;
    }
    capsuleEventPrevMasu = -1;
    capsuleEventPrevPlayer = -1;
    if (MBMasuTypeGet(masuId) != 1 && MBMasuTypeGet(masuId) != 2) {
        return 1;
    }
    targetNo = (s16)MBCapsuleValuePlayerIdGet(value);
    value = (s16)MBCapsuleValueMasuIdGet(value);
    if (playerNo < 0 || playerNo >= MBPlayerNum || !MBCapsuleValidCheck(value)) {
        return 1;
    }
    if ((s16)MBCapsuleUseModeGet(value) == 2) {
        return 1;
    }
    if (_CheckFlag(0x1000F) && value == 40) {
        return 0;
    }
    GwPlayer[playerNo].unk1E++;
    if (GwPlayer[playerNo].unk1E > 99) {
        GwPlayer[playerNo].unk1E = 99;
    }
    if (value != 40 && !MBPlayerGrpCheckSame(targetNo, playerNo)) {
        return 1;
    }
    omVibrate(playerNo, 20, 4, 4);
    work = MBMalloc(sizeof(CAPSULEMAINWORK));
    work->playerNo = playerNo;
    work->targetPlayerNo = targetNo;
    work->capsuleNo = value;
    work->unk14 = 0;
    work->unk1C = 0;
    work->unk18 = 0;
    work->masuId = GwPlayer[work->playerNo].masuId;
    work->masuIdNext = MBCapsuleMasuNextGet(work->masuId, NULL);
    memset(&work->flags, 0, 4);
    masuId = GwPlayer[work->playerNo].masuId;
    viewNo = MBCameraViewNoGet();
    MBAudFXPlay(0x457);
    MBCapsuleLandExec(work->playerNo, work->masuId, 1, 1, 1);
    if (capsuleFunc[value].land != NULL) {
        CapsuleDataCreate(&work->data, -1);
        capsuleFunc[value].land(work);
        CapsuleDataKill(&work->data);
        CapsuleKill(work);
    }
    CameraViewNextSet(work->playerNo, work->capsuleNo);
    StatusDispReset(work->playerNo, work->capsuleNo);
    MBPlayerRotateStart(work->playerNo, 0, 15);
    CapsuleCall(work, 1);
    MBCapsuleStatusDispSetAll(1, 1);
    CameraViewSet(work->playerNo, viewNo);
    if (masuId != GwPlayer[work->playerNo].masuId || work->flags.endF) {
        HuMemDirectFree(work);
        return 0;
    }
    HuMemDirectFree(work);
    return 0;
}

/* Handles a trap capsule on the space the player is on. Returns 0 when nothing was triggered. */
static int CapsuleTrapCall(int playerNo, int value)
{
    int masuId;
    int targetNo;
    int viewNo;
    int masuPrev;
    int walkDispF = 0;
    int eventF = 0;
    u32 i;
    CAPSULEMAINWORK *work;

    masuId = GwPlayer[playerNo].masuId;
    if (playerNo == capsuleEventPlayer && capsuleEventMasu == GwPlayer[playerNo].masuId) {
        capsuleEventMasu = -1;
        capsuleEventPlayer = -1;
        return 0;
    }
    capsuleEventMasu = -1;
    capsuleEventPlayer = -1;
    if (playerNo == capsulePlayer && capsuleMasu == GwPlayer[playerNo].masuId) {
        value = (capsuleMasuPlayer << 8) | capsuleMasuType;
        eventF = 1;
    }
    capsuleMasuType = -1;
    capsuleMasu = -1;
    capsulePlayer = -1;
    capsuleMasuPlayer = -1;
    if (MBMasuTypeGet(masuId) != 1 && MBMasuTypeGet(masuId) != 2) {
        return 0;
    }
    targetNo = (s16)MBCapsuleValuePlayerIdGet(value);
    value = (s16)MBCapsuleValueMasuIdGet(value);
    if (playerNo < 0 || playerNo >= MBPlayerNum || !MBCapsuleValidCheck(value)) {
        return 0;
    }
    if ((s16)MBCapsuleUseModeGet(value) != 2) {
        return 0;
    }
    if (!MBPlayerGrpCheckSame(targetNo, playerNo)) {
        return 1;
    }
    if (!eventF) {
        masuPrev = (s16)MBCapsuleMasuPrevFlagGet(masuId, NULL);
        CapsuleApplyEffStart(playerNo, masuPrev, masuId);
        for (i = 1; i <= 30; i++) {
            s16 rot = 30 - i;
            ((s16 *)MBPlayerWorkGet(playerNo))[8] = rot;
            HuPrcVSleep();
        }
    }
    omVibrate(playerNo, 20, 4, 4);
    work = MBMalloc(sizeof(CAPSULEMAINWORK));
    work->playerNo = playerNo;
    work->targetPlayerNo = targetNo;
    work->capsuleNo = value;
    work->unk14 = 0;
    work->unk1C = 0;
    work->unk18 = 1;
    work->masuId = GwPlayer[work->playerNo].masuId;
    work->masuIdNext = MBCapsuleMasuNextGet(work->masuId, NULL);
    memset(&work->flags, 0, 4);
    masuId = GwPlayer[work->playerNo].masuId;
    viewNo = MBCameraViewNoGet();
    if (capsuleFunc[value].land != NULL) {
        CapsuleDataCreate(&work->data, -1);
        capsuleFunc[value].land(work);
        CapsuleDataKill(&work->data);
        CapsuleKill(work);
    }
    if (capsuleFunc[work->capsuleNo].trapF != 0 && (s16)MBCapsuleUseModeGet(value) == 2) {
        if (value == 22 || value == 25) {
            if (GwPlayer[playerNo].walkNum <= 1) {
                MBCapsuleEventSet(playerNo, GwPlayer[playerNo].masuId);
            } else {
                goto notLast;
            }
        } else {
notLast:
            if (GwPlayer[playerNo].walkNum >= 2) {
                MBWalkNumDispSet(work->playerNo, 1);
            }
        }
        HuMemDirectFree(work);
        return 0;
    }
    CameraViewNextSet(work->playerNo, work->capsuleNo);
    StatusDispReset(work->playerNo, work->capsuleNo);
    MBPlayerRotateStart(work->playerNo, 0, 15);
    CapsuleCall(work, 1);
    if (walkDispF) {
        MBWalkNumDispSet(work->playerNo, 1);
    }
    MBCapsuleStatusDispSetAll(1, 1);
    if (GwPlayer[work->playerNo].walkNum > 1) {
        MBCameraViewSet(work->playerNo, 2);
    }
    if (masuId != GwPlayer[work->playerNo].masuId || work->flags.endF) {
        HuMemDirectFree(work);
        return 0;
    }
    HuMemDirectFree(work);
    return 0;
}

/* Applies the effect of a trap capsule that is already on the space the player passes. */
#pragma dont_inline on
static int CapsuleApplyEffStart(int playerNo, int prevMasuId, int masuId)
{
    int targetNo;
    CAPSULEMAINWORK *work;

    if (masuId <= 0) {
        return 0;
    }
    targetNo = (s16)MBCapsuleValuePlayerIdGet(MBMasuCapsuleGet((s16)masuId));
    if ((s16)MBCapsuleImageTypeGet((s16)masuId) != 2) {
        return 0;
    }
    if (!MBPlayerGrpCheckSame(targetNo, playerNo)) {
        return 1;
    }
    MBAudFXPlay(0x457);
    if (GwPlayer[playerNo].biriQF && MBPlayerCoinGet(playerNo) <= 0) {
        MBPlayerBiriQSet(playerNo, 0);
    }
    if (GwPlayer[playerNo].biriQF) {
        capsuleMetalTime[playerNo] = 60;
    }
    work = MBMalloc(sizeof(CAPSULEMAINWORK));
    work->playerNo = playerNo;
    work->targetPlayerNo = -1;
    work->capsuleNo = (s16)MBCapsuleMasuIdGet((s16)masuId);
    work->unk14 = 1;
    work->unk1C = 1;
    work->unk18 = 0;
    work->masuId = prevMasuId;
    work->masuIdNext = masuId;
    MBCapsuleLandExec(work->playerNo, work->masuIdNext, 1, 0, 0);
    if (capsuleFunc[work->capsuleNo].trapF != 0) {
        CapsuleCall(work, 0);
    }
    HuMemDirectFree(work);
    return 1;
}
#pragma dont_inline reset

void MBMasuDuelEvent(int playerNo, int masuId, int flag)
{
    CAPSULEMAINWORK *work;

    CAPSULE_EVENT_WORK_INIT(work, playerNo, 41, masuId);

    work->flags.eventF = flag;
    HuPrcSleep(10);
    _SetFlag(0x10022);
    CapsuleCall(work, 1);
    HuMemDirectFree(work);
}

void MBMasuDonkeyEvent(int playerNo)
{
    CAPSULEMAINWORK *work;

    CAPSULE_EVENT_WORK_INIT(work, playerNo, 43, GwPlayer[playerNo].masuId);

    _SetFlag(0x10022);
    CapsuleCall(work, 1);
    HuMemDirectFree(work);
}

void MBMasuKoopaEvent(int playerNo)
{
    CAPSULEMAINWORK *work;

    CAPSULE_EVENT_WORK_INIT(work, playerNo, 42, GwPlayer[playerNo].masuId);

    _SetFlag(0x10022);
    CapsuleCall(work, 1);
    HuMemDirectFree(work);
}

void MBMasuMicEvent(int playerNo)
{
    CAPSULEMAINWORK *work;

    CAPSULE_EVENT_WORK_INIT(work, playerNo, 44, GwPlayer[playerNo].masuId);

    _SetFlag(0x10022);
    CapsuleCall(work, 1);
    HuMemDirectFree(work);
}

/* Empty in MP7; sits between the Mic landing event and its return event. */
void fn_801F7104(void)
{
}

void MBMasuDuelReturnEvent(int playerNo)
{
    CAPSULEMAINWORK *work;

    CAPSULE_EVENT_WORK_INIT(work, playerNo, 41, GwPlayer[playerNo].masuId);

    work->flags.duelReturnF = 1;
    MBPlayerPosFixSnapSetAll(1);
    CapsuleCall(work, 1);
    HuMemDirectFree(work);
}

void MBMasuDonkeyReturnEvent(int playerNo)
{
    CAPSULEMAINWORK *work;

    CAPSULE_EVENT_WORK_INIT(work, playerNo, 43, GwPlayer[playerNo].masuId);

    work->flags.donkeyReturnF = 1;
    MBPlayerPosFixSnapSetAll(1);
    CapsuleCall(work, 1);
    HuMemDirectFree(work);
}

void MBMasuKoopaReturnEvent(int playerNo)
{
    CAPSULEMAINWORK *work;

    CAPSULE_EVENT_WORK_INIT(work, playerNo, 42, GwPlayer[playerNo].masuId);

    work->flags.koopaReturnF = 1;
    MBPlayerPosFixSnapSetAll(1);
    CapsuleCall(work, 1);
    HuMemDirectFree(work);
}

void MBMasuMicReturnEvent(int playerNo)
{
    CAPSULEMAINWORK *work;

    CAPSULE_EVENT_WORK_INIT(work, playerNo, 44, GwPlayer[playerNo].masuId);

    work->flags.micReturnF = 1;
    MBPlayerPosFixSnapSetAll(1);
    CapsuleCall(work, 1);
    HuMemDirectFree(work);
}

void MBMasuMetalEvent(int playerNo)
{
    MBCapsuleMetalOnEvent(playerNo, 1);
}

/* Starts the metal-state shock; a broke metal player gets BiriQ cleared instead. */
void MBCapsuleMetalOnEvent(int playerNo, BOOL flag)
{
    CAPSULEMAINWORK *work;
    OMOBJ *obj;

    if (MBPlayerCoinGet(playerNo) <= 0 && flag) {
        MBPlayerBiriQSet(playerNo, 0);
        return;
    }
    CAPSULE_EVENT_WORK_INIT(work, playerNo, 21, GwPlayer[playerNo].masuId);
    capsuleMetalTime[playerNo] = 60;
    obj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, CapsuleMetalObj);
    obj->work[0] = playerNo;
    MBBiriQShock(work);
    capsuleMetalTime[playerNo] = 0;
    HuMemDirectFree(work);
}

int MBCapsuleMetalTimeGet(int playerNo)
{
    if (GwPlayer[playerNo].biriQF) {
        return capsuleMetalTime[playerNo];
    }
    return 0;
}

static void CapsuleMetalObj(OMOBJ *obj)
{
    if (MBKillCheck() || --capsuleMetalTime[obj->work[0]] <= 0) {
        capsuleMetalTime[obj->work[0]] = 0;
        omDelObjEx(MBObjMan, obj);
        return;
    }
}

/* Runs the BiriQ shock capsule in its own process on a copy of the work. */
void MBCapsuleBiriQShockEvent(int playerNo)
{
    CAPSULEMAINWORK *work;
    HUPROCESS *proc;
    void *mem;

    CAPSULE_EVENT_WORK_INIT(work, playerNo, 21, GwPlayer[playerNo].masuId);
    work->flags.shockF = 1;
    capsuleMetalTime[playerNo] = 0;
    proc = HuPrcChildCreate(CapsuleBiriQShock, 0x2004, 0x8000, 0, MBMainProc);
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULEMAINWORK), 0x10000000);
    proc->property = mem;
    memcpy(proc->property, work, sizeof(CAPSULEMAINWORK));
    HuPrcDestructorSet2(proc, CapsuleBiriQShockDestroy);
    HuMemDirectFree(work);
}

static void CapsuleBiriQShock(void)
{
    CAPSULEMAINWORK *work = HuPrcCurrentGet()->property;

    MBBiriQShock(work);
    HuPrcEnd();
}

static void CapsuleBiriQShockDestroy(void)
{
    CAPSULEMAINWORK *work = HuPrcCurrentGet()->property;

    HuMemDirectFree(work);
}

/* Runs the snapshot capsule, calling the registered hook before and after. */
void MBCapsuleSnapShotEvent(void)
{
    CAPSULEMAINWORK *work;

    work = MBMalloc(sizeof(CAPSULEMAINWORK));
    work->playerNo = -1;
    work->targetPlayerNo = -1;
    work->capsuleNo = 45;
    work->unk14 = 0;
    work->unk1C = 0;
    work->unk18 = 0;
    work->masuId = -1;
    work->masuIdNext = -1;
    MBPlayerPosFixSnapSetAll(1);
    if (CapsuleSnapShotHook != NULL) {
        CapsuleSnapShotHook(1);
    }
    CapsuleCall(work, 1);
    if (CapsuleSnapShotHook != NULL) {
        CapsuleSnapShotHook(0);
    }
    HuMemDirectFree(work);
}

BOOL MBCapsuleSnapShotEnableGet(void)
{
    int mode = GwSystem.boardNo;

    if (mode == 5) {
        return 0;
    }
    return 1;
}

void MBCapsuleSnapShotHookSet(void (*hook)(BOOL on))
{
    CapsuleSnapShotHook = hook;
}

void MBCapsuleBonusCoinGive(int playerNo, int coinNum, int sign)
{
    MBCapsuleCoinGive(playerNo, coinNum, -1, sign);
}

void MBCapsuleCoinGive(int playerNo, int coinNum, int num, int sign)
{
    int bonus;
    int unused = 0;

    bonus = 0;
    if (num > 0) {
        /* The original passes sign as waitF and TRUE as sign. */
        MBCapsuleCoinGiveEvent(playerNo, num, sign, 1);
    } else if (num != 0) {
        bonus = MBCapsuleBonusCoinGet(playerNo, coinNum);
        if (bonus > 0) {
            MBCapsuleCoinGiveEvent(playerNo, bonus, sign, 1);
        }
    }
}

void MBCapsuleCoinGiveEvent(int playerNo, int coinNum, BOOL waitF, int sign)
{
    void *mem;
    HUPROCESS *proc;
    CAPSULECOINGIVEWORK *work;

    proc = capsuleCoinGiveProc[playerNo] = HuPrcChildCreate(CapsuleCoinGiveMain, 0x2004, 0x8000, 0, MBMainProc);
    HuPrcDestructorSet2(proc, CapsuleCoinGiveDestroy);
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULECOINGIVEWORK), 0x10000000);
    work = proc->property = mem;
    memset(work, 0, sizeof(CAPSULECOINGIVEWORK));
    work->playerNo = playerNo;
    work->coinNum = coinNum;
    work->sign = sign;
    if (waitF) {
        while (!MBCapsuleCoinGiveCheck(playerNo)) {
            HuPrcVSleep();
        }
    }
}

BOOL MBCapsuleCoinGiveCheck(int playerNo)
{
    if (capsuleCoinGiveProc[playerNo] != NULL) {
        return 0;
    }
    return 1;
}

static void CapsuleCoinGiveMain(void)
{
    HUPROCESS *proc = HuPrcCurrentGet();
    CAPSULECOINGIVEWORK *work = proc->property;
    int grp;
    int coinNum;

    CapsuleCoinGiveNum = work->coinNum;
    CapsuleCoinGiveWinId = -1;
    coinNum = work->coinNum;
    grp = CapsuleGrpGet(work->playerNo);
    MBCoinAddExec(0, grp, coinNum, 1, 1, 0, 1, 1, 1, 1);
    CapsuleCoinGiveWin();
    if (CapsuleCoinGiveWinId >= 0) {
        MBWinWait(CapsuleCoinGiveWinId);
    }
    CapsuleCoinGiveWinId = -1;
    HuPrcEnd();
}

static void CapsuleCoinGiveDestroy(void)
{
    HUPROCESS *proc = HuPrcCurrentGet();
    CAPSULECOINGIVEWORK *work = proc->property;

    capsuleCoinGiveProc[work->playerNo] = NULL;
    HuMemDirectFree(work);
}

static void CapsuleCoinGiveWin(void)
{
    CapsuleCoinGiveWinId = MBWinCreate(1, 0x1B0038, -1);
    sprintf(capsuleCoinGiveInsertMes, "%d", CapsuleCoinGiveNum);
    MBTopWinInsertMesSet((u32)capsuleCoinGiveInsertMes, 0);
}

#pragma dont_inline on
void MBCapsuleEventSet(int playerNo, int masuId)
{
    capsuleEventPlayer = playerNo;
    capsuleEventMasu = masuId;
}
#pragma dont_inline reset

void MBCapsulePrevEventSet(int playerNo, int masuId)
{
    capsuleEventPrevPlayer = playerNo;
    capsuleEventPrevMasu = masuId;
}

/* Runs the mushroom capsule event for the player. */
void MBCapsuleKinokoSai(int playerNo)
{
    CAPSULEMAINWORK *work;

    work = MBMalloc(sizeof(CAPSULEMAINWORK));
    work->playerNo = playerNo;
    work->targetPlayerNo = -1;
    work->capsuleNo = 0;
    work->unk14 = 0;
    work->unk1C = 0;
    work->unk18 = 1;
    work->masuId = GwPlayer[playerNo].masuId;
    work->masuIdNext = -1;
    CapsuleCall(work, 1);
    HuMemDirectFree(work);
}

/* Empty and always-true capsule table entries. */
void fn_801F7CD8(void)
{
}

void fn_801F7CDC(void)
{
}

int fn_801F7CE0(void)
{
    return 1;
}

int fn_801F7CE8(void)
{
    return 1;
}

int fn_801F7CF0(void)
{
    return -1;
}

int fn_801F7CF8(void)
{
    return capUnk2B30;
}

int fn_801F7D00(void)
{
    return capUnk2B34;
}

int fn_801F7D08(void)
{
    return capUnk2B30;
}

int fn_801F7D10(void)
{
    return capUnk2B34;
}

void fn_801F7D18(void)
{
}

/* Initializes the capsule engine for a board: copies the capsule function table, clears every
 * effect pool, loads the shared effect sprites and builds the random table used by the fire
 * effects. */
void MBCapsuleObjectSetup(void)
{
    int i;
    void *effData;

    if (!GWTeamFGet()) {
        memcpy(capsuleFunc, defCapsuleFunc, sizeof(capsuleFunc));
    } else {
        memcpy(capsuleFunc, defCapsuleFuncTeam, sizeof(capsuleFunc));
    }
    for (i = 0; i < 8; i++) {
        capsuleProc[i] = NULL;
    }
    for (i = 0; i < 8; i++) {
        capsuleExplodeEffObj[i] = NULL;
        capsuleBoostEffObj[i] = NULL;
        capsuleSnowEffObj[i] = NULL;
        capsuleGlowEffObj[i] = NULL;
        capsuleFireEffObj[i] = NULL;
        capsuleRingEffObj[i] = NULL;
        capsuleElectricEffObj[i] = NULL;
        capsuleStarEffObj[i] = NULL;
        capsuleShootEffObj[i] = NULL;
        capsuleMasuEffObj[i] = NULL;
        capsuleCoinEffObj[i] = NULL;
        capsuleCoinManObj[i] = NULL;
        capsuleStarManObj[i] = NULL;
        capsuleLoseEffObj[i] = NULL;
    }
    MBCapsuleListRead();
    MBShopEventEnableSet(FALSE);
    MBCapsuleColCreate(-1);
    MBCapsuleThrowHookSet(NULL);
    MBCapsuleLaunchEventSet(NULL);
    MBCapsuleSelectComGetHookSet(NULL);
    CapsuleSnapShotHook = NULL;
    MBTeresaEndHookSet(NULL);
    MBDuelReturnHookSet(NULL);
    MBBikkuriMasuHookSet(NULL);
    MBCapsuleTaihouFlagSet(FALSE);
    CapsuleBoostEffAnim = HuSprAnimRead(HuDataReadNum(DATANUM(0xf0000, 57), 0x10000000));
    HuSprAnimLock(CapsuleBoostEffAnim);
    CapsuleRingHitEff1Anim = HuSprAnimRead(HuDataReadNum(DATANUM(0xf0000, 60), 0x10000000));
    HuSprAnimLock(CapsuleRingHitEff1Anim);
    CapsuleRingHitEff2Anim = HuSprAnimRead(HuDataReadNum(DATANUM(0xf0000, 53), 0x10000000));
    HuSprAnimLock(CapsuleRingHitEff2Anim);
    CapsuleElectricEffAnim = HuSprAnimRead(HuDataReadNum(DATANUM(0xf0000, 59), 0x10000000));
    HuSprAnimLock(CapsuleElectricEffAnim);
    MBCapsuleEffNum = 0;
    effData = HuMemDirectMallocNum(HEAP_SYSTEM, CAPEVENT_EFFECT_RANDOM_DATA_SIZE, 0x10000000);
    MBCapsuleEffData = effData;
    for (i = 0; i < CAPEVENT_EFFECT_RANDOM_COUNT; i++) {
        MBCapsuleEffData[i] = frand() & CAPEVENT_EFFECT_RANDOM_MASK;
    }
    capsuleMasuType = -1;
    capsuleMasu = -1;
    capsulePlayer = -1;
    capsuleMasuPlayer = -1;
    capsuleEventMasu = -1;
    capsuleEventPlayer = -1;
    capsuleEventPrevMasu = -1;
    capsuleEventPrevPlayer = -1;
    spFirePlayerPrev = -1;
    MBBikkuriPlayerPrev = -1;
    CapsulePosSetFirstF_802F3CB0 = 0;
    MBCapsuleSpecialInit();
    for (i = 0; i < 8; i++) {
        capsuleCoinGiveProc[i] = NULL;
    }
    for (i = 0; i < 8; i++) {
        capsuleMetalTime[i] = 0;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        MBBiriQShockFGet(i, FALSE);
    }
    for (i = 0; i < 16; i++) {
        capsuleModelMotionObj[i] = NULL;
    }
    for (i = 0; i < 8; i++) {
        capsulePlayerMotionObj[i] = NULL;
    }
}

void MBCapsuleFuncSet(int capsuleNo, CAPSULEFUNC *func)
{
    memcpy(&capsuleFunc[capsuleNo], func, sizeof(CAPSULEFUNC));
}

/* Process destructor: runs the capsule's cleanup, closes data dirs and frees the work. */
static void CapsuleDestroy(void)
{
    HUPROCESS *process = HuPrcCurrentGet();
    CAPSULEMAINWORK *work = process->property;
    void (*cleanup)(void);

    if (work->capsuleNo != -1 && capsuleFunc[work->capsuleNo].cleanup != NULL) {
        cleanup = capsuleFunc[work->capsuleNo].cleanup;
        cleanup();
    }
    HuDataDirClose(0x160000);
    HuDataDirClose(0x100000);
    HuDataDirClose(0x110000);
    HuDataDirClose(0x120000);
    HuDataDirClose(0x130000);
    HuDataDirClose(0x140000);
    HuDataDirClose(0x70000);
    HuDataDirClose(0x40000);
    HuDataDirClose(0x50000);
    HuDataDirClose(0xC20000);
    HuDataDirClose(0xDA0000);
    CapsuleDataKill(&work->data);
    CapsuleKill(work);
    capsuleProc[work->procNo] = NULL;
    _ClearFlag(0x10022);
    HuMemDirectFree(work);
}

/* Kills every particle effect owned by the capsule work. */
#pragma dont_inline on
static void CapsuleKill(CAPSULEMAINWORK *work)
{
    if (!MBKillCheck()) {
        if (work->explodeObj != NULL) {
            MBCapsuleExplodeEffKill(work->explodeObj);
        }
        if (work->boostObj != NULL) {
            MBCapsuleBoostEffKill(work->boostObj);
        }
        if (work->snowObj != NULL) {
            MBCapsuleSnowEffKill(work->snowObj);
        }
        if (work->glowObj != NULL) {
            MBCapsuleGlowEffKill(work->glowObj);
        }
        if (work->ringObj != NULL) {
            MBCapsuleRingEffKill(work->ringObj);
        }
        if (work->shootObj != NULL) {
            MBCapsuleShootEffKill(work->shootObj);
        }
        if (work->coinObj != NULL) {
            MBCapsuleCoinEffKill(work->coinObj);
        }
        if (work->coinManObj != NULL) {
            MBCapsuleCoinManKill(work->coinManObj);
        }
        if (work->starManObj != NULL) {
            MBCapsuleStarManKill(work->starManObj);
        }
        if (work->loseObj != NULL) {
            MBCapsuleLoseEffKill(work->loseObj);
        }
    }
}
#pragma dont_inline reset

/* Returns the capsule type running for the player, or -1. */
int MBCapsuleWorkFind(int playerNo)
{
    int i;
    CAPSULEMAINWORK *work;

    for (i = 0; i < 8; i++) {
        if (capsuleProc[i] != NULL) {
            work = capsuleProc[i]->property;
            if (work->playerNo == playerNo) {
                return work->capsuleNo;
            }
        }
    }
    return -1;
}

/* Returns 0 when the player is running a capsule (of the given type if type is not negative). */
int MBCapsuleWorkTypeFind(int playerNo, int capsuleNo)
{
    int i;
    CAPSULEMAINWORK *work;

    for (i = 0; i < 8; i++) {
        if (capsuleProc[i] != NULL) {
            work = capsuleProc[i]->property;
            if (work->playerNo == playerNo) {
                if (capsuleNo < 0) {
                    return 0;
                }
                if (work->capsuleNo == capsuleNo) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

int MBCapsuleWorkMasuFind(int playerNo, int masuId, int capsuleNo)
{
    int i;
    int playerOk = 0;
    int masuOk = 0;
    int capsuleOk = 0;
    CAPSULEMAINWORK *work;

    for (i = 0; i < 8; i++) {
        if (capsuleProc[i] != NULL) {
            work = capsuleProc[i]->property;
            if (work->playerNo == playerNo || playerNo < 0) {
                playerOk = 1;
            }
            if (work->masuId == masuId || masuId < 0) {
                masuOk = 1;
            }
            if (work->capsuleNo == capsuleNo || capsuleNo < 0) {
                capsuleOk = 1;
            }
            if (playerOk && masuOk && capsuleOk) {
                return 0;
            }
        }
    }
    return 1;
}

int MBCapsuleWorkTrapFind(int playerNo, int masuId, int capsuleNo)
{
    int i;
    int playerOk = 0;
    int masuOk = 0;
    int capsuleOk = 0;
    CAPSULEMAINWORK *work;

    for (i = 0; i < 8; i++) {
        if (capsuleProc[i] != NULL) {
            work = capsuleProc[i]->property;
            if (work->playerNo == playerNo || playerNo < 0) {
                playerOk = 1;
            }
            if (work->masuIdNext == masuId || masuId < 0) {
                masuOk = 1;
            }
            if (work->capsuleNo == capsuleNo || capsuleNo < 0) {
                capsuleOk = 1;
            }
            if (playerOk && masuOk && capsuleOk) {
                return 0;
            }
        }
    }
    return 1;
}

/* Spawns the capsule process for the work copy; waits for it to end if waitF. */
static inline BOOL CapsuleProcEndCheck(int procNo)
{
    if (capsuleProc[procNo] != NULL) {
        return FALSE;
    }
    return TRUE;
}

static void CapsuleCall(CAPSULEMAINWORK *parent, int waitF)
{
    int i;
    int procNo;
    CAPSULEMAINWORK *work;
    void *mem;
    HUPROCESS *proc;

    for (i = 0; i < 8; i++) {
        if (capsuleProc[i] == NULL) {
            break;
        }
    }
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPSULEMAINWORK), 0x10000000);
    work = mem;
    memset(work, 0, sizeof(CAPSULEMAINWORK));
    work->playerNo = parent->playerNo;
    work->targetPlayerNo = parent->targetPlayerNo;
    work->capsuleNo = parent->capsuleNo;
    work->unk14 = parent->unk14;
    work->unk1C = parent->unk1C;
    work->unk18 = parent->unk18;
    work->masuId = parent->masuId;
    work->masuIdNext = parent->masuIdNext;
    work->procNo = i;
    procNo = i;
    memcpy(&work->flags, &parent->flags, 4);
    CapsuleDataCreate(&work->data, work->capsuleNo);
    MBCapsuleReadyWait(work);
    if (capsuleFunc[parent->capsuleNo].main != NULL) {
        if (GwPlayer[work->playerNo].metalF && capsuleFunc[parent->capsuleNo].mainHuman) {
            proc = HuPrcChildCreate(capsuleFunc[parent->capsuleNo].mainHuman, 0x2004, 0x8000, 0, MBMainProc);
            capsuleProc[i] = proc;
        } else {
            proc = HuPrcChildCreate(capsuleFunc[parent->capsuleNo].main, 0x2004, 0x8000, 0, MBMainProc);
            capsuleProc[i] = proc;
        }
        proc->property = work;
        HuPrcDestructorSet2(proc, CapsuleDestroy);
        if (waitF) {
            do {
                HuPrcVSleep();
            } while (!CapsuleProcEndCheck(procNo));
        }
    }
}

#pragma dont_inline on
void MBCapsuleReadyWait(CAPSULEMAINWORK *work)
{
    CAPSULEDATAAREA *data = &work->data;

    if (data != NULL) {
        if (data->asyncStat >= 0) {
            MBDataAsyncWait(data->asyncStat);
            data->asyncStat = -1;
        }
        MBCameraMotionWait();
    }
}
#pragma dont_inline reset

/* Clears the per-capsule resource tables and starts the capsule's data read. */
static void CapsuleDataCreate(CAPSULEDATAAREA *data, int capsuleNo)
{
    int i;
    int j;

    memset(data, 0, sizeof(CAPSULEDATAAREA));
    for (i = 0; i < 128; i++) {
        for (j = 0; j < MBPlayerNum; j++) {
            data->playerMot[i][j] = -1;
        }
        data->modelId[i] = -1;
        data->sprId[i] = -1;
        data->ptr[i] = NULL;
        data->masuId[i] = -1;
        data->modelOfs[i].x = data->modelOfs[i].y = data->modelOfs[i].z = 0;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        data->playerMasu[i] = -1;
        data->playerOfs[i].x = data->playerOfs[i].y = data->playerOfs[i].z = 0;
    }
    data->obj = omAddObjEx(MBObjMan, 0x7FFF, 0, 0, -1, CapsuleDataUpdate);
    data->obj->data = data;
    if (capsuleNo >= 0) {
        if (capsuleNo < 0) {
            data->asyncStat = -1;
        } else if (capsuleFunc[capsuleNo].dataNum != -1) {
            data->asyncStat = MBDataDirReadAsync(capsuleFunc[capsuleNo].dataNum);
        } else {
            data->asyncStat = -1;
        }
    }
}

/* Frees the models, sprites and motions created through the data table. */
static void CapsuleDataKill(CAPSULEDATAAREA *data)
{
    int i;
    int j;

    if (data != NULL) {
        if (data->obj != NULL) {
            data->obj->work[0] = 1;
        }
        for (i = 0; i < 128; i++) {
            if (!MBKillCheck()) {
                for (j = 0; j < MBPlayerNum; j++) {
                    if (data->playerMot[i][j] != -1) {
                        MBPlayerCommonMotionKill(j, data->playerMot[i][j]);
                    }
                }
            }
            if (data->modelId[i] != -1) {
                MBModelKill((s16)data->modelId[i]);
            }
            if (data->sprId[i] != -1) {
                espKill((s16)data->sprId[i]);
            }
            if (data->ptr[i] != NULL) {
                void *ptr = data->ptr[i];
                HuMemDirectFree(ptr);
            }
        }
    }
}

/* Per-frame hook: keeps models and players on top of their tracked spaces. */
static void CapsuleDataUpdate(OMOBJ *obj)
{
    CAPSULEDATAAREA *data = obj->data;
    HuVecF pos;
    int i;

    if (MBKillCheck() || obj->work[0]) {
        obj->data = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    for (i = 0; i < 128; i++) {
        if (data->modelId[i] != -1 && data->masuId[i] != -1) {
            MBMasuPosGet((s16)data->masuId[i], &pos);
            PSVECAdd(&pos, &data->modelOfs[i], &pos);
            MBModelPosSetV((s16)data->modelId[i], &pos);
        }
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (data->playerMasu[i] != -1) {
            MBMasuPosGet((s16)data->playerMasu[i], &pos);
            PSVECAdd(&pos, &data->playerOfs[i], &pos);
            MBPlayerPosSetV(i, &pos);
        }
    }
}

/* Capsule event setup calls this to create a player motion in the first free tracked slot. */
s16 MBCapsulePlayerMotionCreate(CAPSULEDATAAREA *work, int playerNo, int dataNum)
{
    int i;

    for (i = 0; i < CAP_WORK_MAX; i++) {
        if (work->playerMot[i][playerNo] == -1) {
            break;
        }
    }
    if (i >= CAP_WORK_MAX) {
        return -1;
    }
    work->playerMot[i][playerNo] = MBPlayerMotionCreate(playerNo, dataNum);
    HuPrcVSleep();
    return work->playerMot[i][playerNo];
}

/* Loads a common player motion into the data table, reusing an existing slot. */
s16 MBCapsuleCommonMotionCreate(CAPSULEDATAAREA *data, int playerNo, int motNo)
{
    int i;

    for (i = 0; i < 128; i++) {
        if (motNo == data->playerMot[i][playerNo]) {
            return motNo;
        }
        if (data->playerMot[i][playerNo] == -1) {
            break;
        }
    }
    if (i >= 128) {
        return -1;
    }
    MBPlayerCommonMotionCreate(playerNo, motNo);
    data->playerMot[i][playerNo] = motNo;
    HuPrcVSleep();
    return data->playerMot[i][playerNo];
}

void MBCapsuleCommonMotionKill(CAPSULEDATAAREA *data, int playerNo, int motNo)
{
    int i;

    for (i = 0; i < 128; i++) {
        if (motNo == data->playerMot[i][playerNo]) {
            break;
        }
    }
    MBPlayerCommonMotionKill(playerNo, data->playerMot[i][playerNo]);
    data->playerMot[i][playerNo] = -1;
}

/* Creates and tracks a board model (optionally from a DVD file), then loads its motions.
 * Visibility is queued off and then on; without a yield, the hidden state may never be applied.
 * The model is assigned layer 3 before returning. */
int MBCapsuleModelCreate(
    CAPSULEDATAAREA *work,
    int dataNum,
    int *motFile,
    BOOL linkF,
    int delay,
    BOOL dvdF)
{
    int i;
    int objIdx;

    for (objIdx = 0; objIdx < CAP_WORK_MAX; objIdx++) {
        if (work->modelId[objIdx] == -1) {
            break;
        }
    }
    if (objIdx >= CAP_WORK_MAX) {
        return -1;
    }
    if (!dvdF) {
        work->modelId[objIdx] = MBModelCreate(dataNum, NULL, linkF);
    } else {
        work->modelId[objIdx] = MBModelDvdFileCreate(dataNum, NULL, linkF);
    }
    MBModelDispSet(work->modelId[objIdx], FALSE);
    if (delay > 0) {
        HuPrcSleep(delay);
    }
    if (work->modelId[objIdx] != -1 && motFile != NULL) {
        for (i = 0; motFile[i] != -1; i++) {
            if (!dvdF) {
                MBMotionCreate(work->modelId[objIdx], motFile[i]);
            } else {
                MBMotionDvdFileCreate(work->modelId[objIdx], motFile[i]);
            }
            if (delay > 0) {
                HuPrcVSleep();
            }
        }
    }
    MBModelDispSet(work->modelId[objIdx], TRUE);
    MBModelLayerSet(work->modelId[objIdx], 3);
    return work->modelId[objIdx];
}

/* Capsule event setup binds a tracked model to a masu and stores its local position offset. */
void MBCapsuleModelPosSet(CAPSULEDATAAREA *work, int objId, int masuId, HuVecF *pos)
{
    int i;

    for (i = 0; i < CAP_WORK_MAX; i++) {
        if (work->modelId[i] == objId) {
            work->masuId[i] = masuId;
            if (pos != NULL) {
                work->modelOfs[i] = *pos;
            } else {
                work->modelOfs[i].x = work->modelOfs[i].y = work->modelOfs[i].z = 0.0f;
            }
        }
    }
}

/* Tracks a player at a masu with an optional position offset; NULL clears the offset. */
void MBCapsulePlayerPosSet(
    CAPSULEDATAAREA *work, int playerNo, int masuId, HuVecF *pos)
{
    work->playerMasu[playerNo] = masuId;
    if (pos != NULL) {
        work->playerOfs[playerNo] = *pos;
    } else {
        work->playerOfs[playerNo].x = work->playerOfs[playerNo].y =
            work->playerOfs[playerNo].z = 0.0f;
    }
}

/* Capsule event cleanup calls this to kill a tracked board model and release its slot. */
void MBCapsuleModelClose(CAPSULEDATAAREA *work, int objId)
{
    int i;

    if (objId == -1) {
        return;
    }
    for (i = 0; i < CAP_WORK_MAX; i++) {
        if (work->modelId[i] == objId) {
            MBModelKill(objId);
            work->modelId[i] = -1;
        }
    }
}

/* Capsule events call this to create a tracked sprite, initially selecting draw number 32. */
s16 MBCapsuleSprCreate(CAPSULEDATAAREA *work, unsigned int dataNum, s16 prio, s16 bank)
{
    int i;

    for (i = 0; i < CAP_WORK_MAX; i++) {
        if (work->sprId[i] == -1) {
            break;
        }
    }
    if (i >= CAP_WORK_MAX) {
        return -1;
    }
    work->sprId[i] = espEntry(dataNum, prio, bank);
    espDrawNoSet(work->sprId[i], 32);
    return work->sprId[i];
}

/* Capsule event cleanup calls this to kill a tracked sprite and free its slot. */
void MBCapsuleSprClose(CAPSULEDATAAREA *work, s16 sprId)
{
    int i;

    if (sprId == -1) {
        return;
    }
    for (i = 0; i < CAP_WORK_MAX; i++) {
        if (work->sprId[i] == sprId) {
            espKill(sprId);
            work->sprId[i] = -1;
        }
    }
}

/* Capsule events use this to allocate and track temporary overlay memory for teardown. */
void *MBCapsuleMalloc(CAPSULEDATAAREA *work, int size)
{
    int i;
    void *ptr;

    for (i = 0; i < CAP_WORK_MAX; i++) {
        if (work->ptr[i] == NULL) {
            break;
        }
    }
    if (i >= CAP_WORK_MAX) {
        return NULL;
    }
    ptr = HuMemDirectMallocNum(HEAP_HEAP, size, 0x10000000);
    work->ptr[i] = ptr;
    return work->ptr[i];
}

/* Capsule effects release temporary heap data here when it is no longer needed. */
void MBCapsuleMallocClose(CAPSULEDATAAREA *work, void *ptr)
{
    int i;

    if (ptr == NULL) {
        return;
    }
    for (i = 0; i < CAP_WORK_MAX; i++) {
        if (work->ptr[i] == ptr) {
            HuMemDirectFree(ptr);
            work->ptr[i] = NULL;
        }
    }
}

/* Capsule event setup optionally starts an opening effect over frames 0 through 25 and updates the
 * capsule at masuId; mode selects the path, and keepCapsuleF preserves it only when mode is
 * true. */
#pragma dont_inline on
void MBCapsuleLandExec(int playerNo, int masuId, BOOL createF, BOOL mode,
    BOOL keepCapsuleF)
{
    HUPROCESS *process;
    void *workData;
    CAPEFFOPENWORK *workP;
    int capsuleValue;

    if (createF) {
        process = HuPrcChildCreate(
            CapsuleLandMain, CAPEVENT_PROCESS_PRIORITY,
            CAPEVENT_PROCESS_STACK_SIZE, 0, MBMainProc);
        HuPrcDestructorSet2(process, CapsuleLandDestroy);
        workData = HuMemDirectMallocNum(
            HEAP_HEAP, sizeof(CAPEFFOPENWORK), 0x10000000);
        workP = workData;
        process->property = workP;
        memset(workP, 0, sizeof(CAPEFFOPENWORK));
        workP->masuId = masuId;
        workP->timeMax = 25;
        workP->pos.x = workP->pos.y = workP->pos.z = 0.0f;
        if (!mode) {
            workP->pos.y += 100.0f;
            workP->mode = 0;
        } else {
            workP->mode = 1;
        }
    }
    if (mode) {
        if (!keepCapsuleF) {
            MBMasuCapsuleSet((s16)masuId, -1);
        }
    } else {
        capsuleValue = MBMasuCapsuleGet((s16)masuId);
        capsuleMasuType = MBCapsuleValueMasuIdGet((s16)capsuleValue);
        capsuleMasu = masuId;
        capsulePlayer = playerNo;
        capsuleMasuPlayer = MBCapsuleValuePlayerIdGet((s16)capsuleValue);
        MBMasuCapsuleSet((s16)masuId, -1);
    }
}
#pragma dont_inline reset

/* Child process created by MBCapsuleLandExec; animates the capsule opening at its masu. */
static void CapsuleLandMain(void)
{
    HUPROCESS *process;
    CAPEFFOPENWORK *workP;
    OMOBJ *rayObj;
    OMOBJ *ringObj;
    OMOBJ *masuHitObj;
    HuVecF pos;
    HuVecF particlePos;
    HuVecF rot;
    HuVecF vel;
    HuVecF scale;
    GXColor color;
    int i;
    int j;
    float weight;

    process = HuPrcCurrentGet();
    workP = process->property;
    rayObj = MBCapsuleStarEffCreate(1.0f, 0.0f);
    ringObj = MBCapsuleRingEffCreate();
    masuHitObj = MBCapsuleShootEffCreate();
    MBMasuPosGet((s16)workP->masuId, &pos);
    PSVECAdd(&pos, &workP->pos, &pos);
    scale.x = scale.z = 0.0f;
    scale.y = 5.0f;
    PSVECAdd(&pos, &scale, &pos);

    if (workP->mode != 0) {
        rot.x = -90.0f;
        rot.y = rot.z = 0.0f;
        scale.x = 1.0f;
        scale.y = 2.0f;
        scale.z = 100.0f;
        MBCapsuleEffColorSet(&color,
            MBRandMod(CAPEVENT_EFFECT_RANDOM_RANGE));
        MBCapsuleRingEffAdd(
            ringObj, pos, rot, scale, 1, 10, 0, color);
        scale.x = 2.0f;
        scale.y = 2.5f;
        scale.z = 200.0f;
        MBCapsuleEffColorSet(&color,
            MBRandMod(CAPEVENT_EFFECT_RANDOM_RANGE));
        MBCapsuleRingEffAdd(
            ringObj, pos, rot, scale, 3, 10, 1, color);

        for (i = 0; i <= workP->timeMax; i++) {
            weight = cos((M_PI * (90.0f
                * ((float)i / (float)workP->timeMax))) / 180.0);
            MBMasuPosGet((s16)workP->masuId, &pos);
            PSVECAdd(&pos, &workP->pos, &pos);
            for (j = 0; j < 3; j++) {
                particlePos = pos;
                rot.x = 180.0f * (-0.5f
                    + MBCapsuleEffRandF());
                rot.y = 360.0f * MBCapsuleEffRandF();
                rot.z = 180.0f * (-0.5f
                    + MBCapsuleEffRandF());
                vel.x = 180.0f * (-0.5f
                    + MBCapsuleEffRandF());
                vel.y = rot.y + (60.0f * MBCapsuleEffRandF());
                vel.z = 180.0f * (-0.5f
                    + MBCapsuleEffRandF());
                MBCapsuleStarEffAdd(rayObj, &particlePos, &rot, &vel,
                    200.0f * (1.0f
                        + (0.25f * MBCapsuleEffRandF())),
                    10.0f + (5.0f * MBCapsuleEffRandF()));
            }
            MBCapsuleStarEffAlphaSet(rayObj, weight);
            for (j = 0; (float)j < 5.0f * weight; j++) {
                particlePos = pos;
                rot.x = 180.0f * (-0.5f
                    + MBCapsuleEffRandF());
                rot.y = 360.0f * MBCapsuleEffRandF();
                rot.z = 180.0f * (-0.5f
                    + MBCapsuleEffRandF());
                vel.x = 180.0f * (-0.5f
                    + MBCapsuleEffRandF());
                vel.y = 360.0f * MBCapsuleEffRandF();
                vel.z = 180.0f * (-0.5f
                    + MBCapsuleEffRandF());
                MBCapsuleShootEffAdd(masuHitObj, &particlePos, &rot, &vel,
                    100.0f * (2.0f + MBCapsuleEffRandF()),
                    weight * (50.0f * (1.0f
                        + (0.5f * MBCapsuleEffRandF()))),
                    10.0f + (5.0f * MBCapsuleEffRandF()));
            }
            HuPrcVSleep();
        }
    } else {
        MBCameraRotGet(&rot);
        scale.x = 1.0f;
        scale.y = 2.0f;
        scale.z = 100.0f;
        MBCapsuleEffColorSet(&color,
            MBRandMod(CAPEVENT_EFFECT_RANDOM_RANGE));
        MBCapsuleRingEffAdd(
            ringObj, pos, rot, scale, 1, 10, 0, color);
        scale.x = 2.0f;
        scale.y = 2.5f;
        scale.z = 200.0f;
        MBCapsuleEffColorSet(&color,
            MBRandMod(CAPEVENT_EFFECT_RANDOM_RANGE));
        MBCapsuleRingEffAdd(
            ringObj, pos, rot, scale, 3, 10, 1, color);

        for (i = 0; i <= workP->timeMax; i++) {
            weight = cos((M_PI * (90.0f
                * ((float)i / (float)workP->timeMax))) / 180.0);
            MBMasuPosGet((s16)workP->masuId, &pos);
            PSVECAdd(&pos, &workP->pos, &pos);
            for (j = 0; j < 3; j++) {
                particlePos = pos;
                rot.x = 360.0f * MBCapsuleEffRandF();
                rot.y = 360.0f * MBCapsuleEffRandF();
                rot.z = 360.0f * MBCapsuleEffRandF();
                vel.x = rot.x + (60.0f * (-0.5f
                    + MBCapsuleEffRandF()));
                vel.y = rot.y + (60.0f * (-0.5f
                    + MBCapsuleEffRandF()));
                vel.z = rot.z + (60.0f * (-0.5f
                    + MBCapsuleEffRandF()));
                MBCapsuleStarEffAdd(rayObj, &particlePos, &rot, &vel,
                    200.0f * (1.0f
                        + (0.25f * MBCapsuleEffRandF())),
                    10.0f + (5.0f * MBCapsuleEffRandF()));
            }
            MBCapsuleStarEffAlphaSet(rayObj, weight);
            for (j = 0; (float)j < 5.0f * weight; j++) {
                particlePos = pos;
                rot.x = 360.0f * MBCapsuleEffRandF();
                rot.y = 360.0f * MBCapsuleEffRandF();
                rot.z = 360.0f * MBCapsuleEffRandF();
                vel.x = 360.0f * (-0.5f
                    + MBCapsuleEffRandF());
                vel.y = 360.0f * (-0.5f
                    + MBCapsuleEffRandF());
                vel.z = 360.0f * (-0.5f
                    + MBCapsuleEffRandF());
                MBCapsuleShootEffAdd(masuHitObj, &particlePos, &rot, &vel,
                    100.0f * (2.0f + MBCapsuleEffRandF()),
                    weight * (50.0f * (1.0f
                        + (0.5f * MBCapsuleEffRandF()))),
                    10.0f + (5.0f * MBCapsuleEffRandF()));
            }
            HuPrcVSleep();
        }
    }
    MBCapsuleStarEffKill(rayObj);
    MBCapsuleRingEffKill(ringObj);
    MBCapsuleShootEffKill(masuHitObj);
    HuPrcEnd();
}

/* Process destructor for CapsuleLandMain; frees the per-opening effect work block. */
static void CapsuleLandDestroy(void)
{
    HUPROCESS *process = HuPrcCurrentGet();
    void *workP = process->property;

    HuMemDirectFree(workP);
}

/* Used for capsule event entries with no action; ends the current event process. */
void MBCapsuleNullExec(void)
{
    void *workP = HuPrcCurrentGet()->property;

    HuPrcEnd();
}

void MBCapsuleNullDestroy(void)
{
}

/* Debug capsule: free camera. X cycles position/rotate/display modes, Y toggles the target model,
 * L+R exits. */
void MBCapsuleDebugCam(void)
{
    CAPSULEMAINWORK *work;
    MBCAMERA *camera;
    HuVecF center;
    HuVecF rot;
    HuVecF centerOrig;
    HuVecF rotOrig;
    float zoom;
    float zoomOrig;
    float speed;
    float dispX;
    float dispY;
    int modelId;
    int mode;
    BOOL modelDispF;
    int frame;

    work = HuPrcCurrentGet()->property;
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) >= 0) {
        HuPrcVSleep();
    }
    MBCameraMotionWait();
    camera = MBCameraGet();
    center.x = centerOrig.x = camera->center.x + camera->offset.x;
    center.y = centerOrig.y = camera->center.y + camera->offset.y;
    center.z = centerOrig.z = camera->center.z + camera->offset.z;
    rot.x = rotOrig.x = camera->rot.x;
    rot.y = rotOrig.y = camera->rot.y;
    rot.z = rotOrig.z = camera->rot.z;
    zoom = zoomOrig = camera->zoom;
    mode = 0;
    modelDispF = FALSE;
    dispX = 32.0f;
    dispY = 50.0f;
    speed = 1.0f;
    frame = 0;
    modelId = MBCapsuleModelCreate(&work->data, 0xf004a, NULL, FALSE, 2, FALSE);
    MBModelPosSet(modelId, center.x, center.y, center.z);
    MBModelDispSet(modelId, FALSE);
    MBCameraFocusModelSet(modelId);
    do {
        if (HuPadBtnDown[0] & PAD_BUTTON_X) {
            if (++mode > 2) {
                mode = 0;
            }
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_Y) {
            modelDispF ^= TRUE;
        }
        frame++;
        MBModelDispSet(modelId, modelDispF);
        switch (mode) {
            case 0:
                if (HuPadBtn[0] & PAD_TRIGGER_L) {
                    speed = 2.0f;
                } else if (HuPadBtn[0] & PAD_TRIGGER_R) {
                    speed = 0.5f;
                } else {
                    speed = 1.0f;
                }
                if (fabs((double)MBPadStkXGet(0)) > 8.0) {
                    center.x += speed * (0.05f * (float)MBPadStkXGet(0));
                }
                if (fabs((double)MBPadStkYGet(0)) > 8.0) {
                    center.z -= speed * (0.05f * (float)MBPadStkYGet(0));
                }
                if (HuPadBtn[0] & PAD_BUTTON_UP) {
                    center.y += 25.0f * speed;
                }
                if (HuPadBtn[0] & PAD_BUTTON_DOWN) {
                    center.y -= 25.0f * speed;
                }
                if (HuPadBtn[0] & PAD_BUTTON_A) {
                    zoom += 25.0f * speed;
                }
                if (HuPadBtn[0] & PAD_BUTTON_B) {
                    zoom -= 25.0f * speed;
                }
                if (HuPadBtnDown[0] & PAD_BUTTON_START) {
                    center = centerOrig;
                    rot = rotOrig;
                    zoom = zoomOrig;
                }
                fontcolor = FONT_COLOR_WHITE;
                print8(36.0 + dispX, 84.0 + dispY, 1.5f, "\xFD\x01" "POSITION MODE");
                break;
            case 1:
                if (HuPadBtn[0] & PAD_TRIGGER_L) {
                    speed = 2.0f;
                } else if (HuPadBtn[0] & PAD_TRIGGER_R) {
                    speed = 0.5f;
                } else {
                    speed = 1.0f;
                }
                if (fabs((double)MBPadStkXGet(0)) > 8.0) {
                    rot.y += speed * (0.05f * (float)MBPadStkXGet(0));
                }
                if (fabs((double)MBPadStkYGet(0)) > 8.0) {
                    rot.x += speed * (0.05f * (float)MBPadStkYGet(0));
                }
                if (rot.x >= 360.0f) {
                    rot.x -= 360.0f;
                } else if (rot.x < 0.0f) {
                    rot.x += 360.0f;
                }
                if (rot.y >= 360.0f) {
                    rot.y -= 360.0f;
                } else if (rot.y < 0.0f) {
                    rot.y += 360.0f;
                }
                if (HuPadBtn[0] & PAD_BUTTON_A) {
                    zoom += 25.0f * speed;
                }
                if (HuPadBtn[0] & PAD_BUTTON_B) {
                    zoom -= 25.0f * speed;
                }
                if (HuPadBtnDown[0] & PAD_BUTTON_START) {
                    center = centerOrig;
                    rot = rotOrig;
                    zoom = zoomOrig;
                }
                fontcolor = FONT_COLOR_WHITE;
                print8(36.0 + dispX, 84.0 + dispY, 1.5f, "\xFD\x01" "ROTATE MODE");
                break;
            default:
                if (fabs((double)MBPadStkXGet(0)) > 8.0) {
                    dispX += 0.05f * (float)MBPadStkXGet(0);
                }
                if (fabs((double)MBPadStkYGet(0)) > 8.0) {
                    dispY += 0.05f * (float)MBPadStkYGet(0);
                }
                fontcolor = FONT_COLOR_YELLOW;
                print8(36.0 + dispX, 84.0 + dispY, 1.5f, "\xFD\x01" "DISP MODE");
                break;
        }
        print8(36.0 + dispX, 96.0 + dispY, 1.5f, "\xFD\x01" "RX:%.4f RY:%.4f RZ:%.4f", rot.x,
            rot.y, rot.z);
        print8(36.0 + dispX, 108.0 + dispY, 1.5f, "\xFD\x01" "CX:%.4f CY:%.4f CZ:%.4f", center.x,
            center.y, center.z);
        print8(36.0 + dispX, 120.0 + dispY, 1.5f, "\xFD\x01" "ZM:%.4f", zoom);
        MBModelPosSet(modelId, center.x, center.y, center.z);
        MBCameraPosSet(center.x, center.y, center.z);
        MBCameraRotSet(rot.x, rot.y, rot.z);
        MBCameraZoomSet(zoom);
        HuPrcVSleep();
    } while (!((HuPadBtn[0] & PAD_TRIGGER_L) && (HuPadBtn[0] & PAD_TRIGGER_R)));
    MBCameraSkipSet(1);
    MBCameraPosViewSet(&centerOrig, &rotOrig, NULL, zoomOrig, -1.0f, 1);
    MBCameraFocusPlayerSet(work->playerNo);
    HuPrcEnd();
}

void MBCapsuleDebugCamDestroy(void)
{
}

static void CapsuleDebugWarpPlayer(int playerNo, int masuId)
{
    HuVecF pos;

    MBMasuPosGet(masuId, &pos);
    MBPlayerPosFixSnapSet(playerNo, FALSE);
    GwPlayer[playerNo].masuIdNext = masuId;
    GwPlayer[playerNo].masuId = masuId;
    MBPlayerPosSetV(playerNo, &pos);
    MBPlayerPosFixSnapSet(playerNo, TRUE);
    MBPlayerPosFix2(-2, masuId, TRUE);
    HuPrcVSleep();
}

/* Debug capsule: steer a marker along the space graph with the stick; A/B/X/Y warp player 1-4
 * (and their team partner) to the marker; L+R exits. */
void MBCapsuleDebugWarp(void)
{
    CAPSULEMAINWORK *work;
    int modelId;
    int sprId;
    int masuId;
    HuVecF pos;
    HuVecF posNext;
    HuVecF posTmp;
    s16 linkTbl[24];
    float linkAngle[24];
    float stkX;
    float stkY;
    float t;
    int i;
    int j;

    work = HuPrcCurrentGet()->property;
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) >= 0) {
        HuPrcVSleep();
    }
    masuId = GwPlayer[work->playerNo].masuId;
    MBPlayerPosGet(work->playerNo, &pos);
    modelId = MBCapsuleModelCreate(&work->data, 0xf004a, NULL, FALSE, 2, FALSE);
    MBModelPosSet(modelId, pos.x, pos.y, pos.z);
    MBModelDispSet(modelId, FALSE);
    MBCameraModelViewSet(modelId, NULL, &capsuleViewOfs, 3000.0f, -1.0f, TRUE);
    sprId = MBCapsuleSprCreate(&work->data, MBBoardDataNumGet(0x80001), 2000, 0);
    espDispOn(sprId);
    espDrawNoSet(sprId, 0);
    espAttrSet(sprId, 1);
    espPosSet(sprId, 0.0f, 0.0f);
    espBankSet(sprId, 0);
    do {
        for (i = 0, j = 0; i < MBMasuLinkNumGet(masuId); i++, j++) {
            linkTbl[j] = MBMasuLinkGet(masuId, i);
        }
        j += MBMasuLinkSrcGet(masuId, &linkTbl[j]);
        for (i = 0; i < j; i++) {
            MBMasuPosGet(linkTbl[i], &posTmp);
            PSVECSubtract(&posTmp, &pos, &posTmp);
            linkAngle[i] = CapsuleRotCamera(180.0 * (atan2(posTmp.x, posTmp.z) / 3.141592653589793));
        }
        stkX = MBPadStkXGet(0);
        stkY = MBPadStkYGet(0);
        if (fabs(stkX) > 8.0 || fabs(stkY) > 8.0) {
            for (i = 0; i < j; i++) {
                if (fabs(MBCapsuleAngleWrap(linkAngle[i], 180.0 * (atan2(stkX, -stkY) / 3.141592653589793))) < 30.0) {
                    masuId = linkTbl[i];
                    posNext = pos;
                    MBMasuPosGet(masuId, &pos);
                    for (i = 0; i < 18.0f; i++) {
                        t = (float)i / 18.0f;
                        PSVECSubtract(&pos, &posNext, &posTmp);
                        PSVECScale(&posTmp, &posTmp, t);
                        PSVECAdd(&posNext, &posTmp, &posTmp);
                        MBModelPosSetV(modelId, &posTmp);
                        Hu3D3Dto2D(&posTmp, 1, &posTmp);
                        posTmp.x -= 32.0f;
                        posTmp.y -= 16.0f;
                        espPosSet(sprId, posTmp.x, posTmp.y);
                        HuPrcVSleep();
                    }
                    MBModelPosSetV(modelId, &pos);
                }
            }
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_A) {
            if (!GWTeamFGet()) {
                CapsuleDebugWarpPlayer(0, masuId);
            } else {
                CapsuleDebugWarpPlayer(MBPlayerGrpFindPlayer(0, 0), masuId);
                CapsuleDebugWarpPlayer(MBPlayerGrpFindPlayer(0, 1), masuId);
            }
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_B) {
            if (!GWTeamFGet()) {
                CapsuleDebugWarpPlayer(1, masuId);
            } else {
                CapsuleDebugWarpPlayer(MBPlayerGrpFindPlayer(1, 0), masuId);
                CapsuleDebugWarpPlayer(MBPlayerGrpFindPlayer(1, 1), masuId);
            }
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_X) {
            if (!GWTeamFGet()) {
                CapsuleDebugWarpPlayer(2, masuId);
            } else {
                CapsuleDebugWarpPlayer(MBPlayerGrpFindPlayer(2, 0), masuId);
                CapsuleDebugWarpPlayer(MBPlayerGrpFindPlayer(2, 1), masuId);
            }
        }
        if (HuPadBtnDown[0] & PAD_BUTTON_Y) {
            if (!GWTeamFGet()) {
                CapsuleDebugWarpPlayer(3, masuId);
            } else {
                CapsuleDebugWarpPlayer(MBPlayerGrpFindPlayer(3, 0), masuId);
                CapsuleDebugWarpPlayer(MBPlayerGrpFindPlayer(3, 1), masuId);
            }
        }
        Hu3D3Dto2D(&pos, 1, &posTmp);
        posTmp.x -= 32.0f;
        posTmp.y -= 16.0f;
        espPosSet(sprId, posTmp.x, posTmp.y);
        HuPrcVSleep();
    } while (!(HuPadBtn[0] & PAD_TRIGGER_L) || !(HuPadBtn[0] & PAD_TRIGGER_R));
    MBCameraSkipSet(1);
    MBCameraFocusPlayerSet(work->playerNo);
    HuPrcEnd();
}

void MBCapsuleDebugWarpDestroy(void)
{
}

/* Debug capsule event handler that opens the board masu selector, then ends. */
void MBCapsuleDebugSetPos(void)
{
    CAPSULEMAINWORK *work;
    s16 linkTbl[0x200];
    int boardNo;
    int linkMax;
    int linkNum;
    int i;

    work = HuPrcCurrentGet()->property;
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) >= 0) {
        HuPrcVSleep();
    }
    MBCapsulePosSetInit();
    for (i = 1, linkMax = 0; i < MBMasuNumGet(); i++) {
        linkNum = MBMasuLinkSrcGet(i, linkTbl);
        if (linkNum > linkMax) {
            linkMax = linkNum;
        }
    }
    boardNo = GwSystem.boardNo;
    if (boardNo == 1) {
        MBMasuLayerSet(1);
        for (i = 1, linkMax = 0; i < MBMasuNumGet(); i++) {
            linkNum = MBMasuLinkSrcGet(i, linkTbl);
            if (linkNum > linkMax) {
                linkMax = linkNum;
            }
        }
        MBMasuLayerSet(0);
    }
    HuPrcEnd();
}

void MBCapsuleDebugSetPosDestroy(void)
{
}

/* Debug capsule: three-step menu (target player, capsule, confirm) that fills every capsule space
 * on the board with the chosen capsule (or random picks). */
void MBCapsuleDebugSetCapsule(void)
{
    CAPSULEMAINWORK *work;
    CAPSULELISTENTRY listAll[36];
    CAPSULELISTENTRY listSel[36];
    int playerList[8];
    int listNum;
    int selNum;
    int playerNum;
    int step;
    int playerSel;
    int capSel;
    int i;
    int useMode;
    int textX;
    int textY;
    int capsuleNo;

    work = HuPrcCurrentGet()->property;
    MBCapsuleUseEffCreate(work->playerNo, work->capsuleNo);
    while (MBCapsuleUseEffModeGet(work->playerNo) >= 0) {
        HuPrcVSleep();
    }
    listNum = MBCapsuleListCopy(listAll);
    for (i = 0, selNum = 0; i < listNum; i++) {
        useMode = MBCapsuleUseModeGet(listAll[i].capsuleNo);
        if (useMode != 0 && useMode != 3 && useMode != 4) {
            listSel[selNum] = listAll[i];
            selNum++;
        }
    }
    step = 0;
    playerSel = -1;
    capSel = -1;
    do {
        switch (step) {
            case 0:
                if (MBPadBtnRep(0) & PAD_BUTTON_RIGHT) {
                    playerSel++;
                }
                if (MBPadBtnRep(0) & PAD_BUTTON_LEFT) {
                    playerSel--;
                }
                if (playerSel >= MBPlayerNum) {
                    playerSel = MBPlayerNum - 1;
                } else if (playerSel < -2) {
                    playerSel = -2;
                }
                if (playerSel >= 0) {
                    sprintf(capsuleDebugPlayerName, "%s", MBPlayerNameGet(playerSel));
                } else if (playerSel == -1) {
                    sprintf(capsuleDebugPlayerName, "RANDOM");
                } else if (playerSel == -2) {
                    sprintf(capsuleDebugPlayerName, "RANDOM OTHER SELFONE");
                }
                if (MBPadBtnDown(0) & PAD_BUTTON_A) {
                    step++;
                }
                if (MBPadBtnDown(0) & PAD_BUTTON_B) {
                    goto done;
                }
                break;
            case 1:
                if (MBPadBtnRep(0) & PAD_BUTTON_RIGHT) {
                    capSel++;
                }
                if (MBPadBtnRep(0) & PAD_BUTTON_LEFT) {
                    capSel--;
                }
                if (MBPadBtnRep(0) & PAD_BUTTON_UP) {
                    capSel += 10;
                }
                if (MBPadBtnRep(0) & PAD_BUTTON_DOWN) {
                    capSel -= 10;
                }
                if (capSel >= selNum) {
                    capSel = selNum - 1;
                } else if (capSel < -3) {
                    capSel = -3;
                }
                if (capSel >= 0) {
                    sprintf(capsuleDebugName, "%s", MBCapsuleNameGet(listSel[capSel].capsuleNo));
                } else if (capSel == -1) {
                    sprintf(capsuleDebugName, "RANDOM");
                } else if (capSel == -2) {
                    sprintf(capsuleDebugName, "STOP RANDOM");
                } else if (capSel == -3) {
                    sprintf(capsuleDebugName, "PASS RANDOM");
                }
                if (MBPadBtnDown(0) & PAD_BUTTON_A) {
                    step++;
                }
                if (MBPadBtnDown(0) & PAD_BUTTON_B) {
                    step--;
                }
                break;
            case 2:
                if (MBPadBtnDown(0) & PAD_BUTTON_A) {
                    step++;
                }
                if (MBPadBtnDown(0) & PAD_BUTTON_B) {
                    step--;
                }
                break;
        }
        if (step == 0) {
            fontcolor = FONT_COLOR_YELLOW;
        } else {
            fontcolor = FONT_COLOR_WHITE;
        }
        textX = 10;
        textY = 150;
        print8(textX, textY, 1.5f, "CAPSULE SET PLAYER > %d <%s>", playerSel, capsuleDebugPlayerName);
        if (step >= 1) {
            if (step == 1) {
                fontcolor = FONT_COLOR_YELLOW;
            } else {
                fontcolor = FONT_COLOR_WHITE;
            }
            textY += 16;
            print8(textX, textY, 1.5f, "CAPSULE SET > %d <%s>", capSel, capsuleDebugName);
            textY += 16;
            print8(textX, textY, 1.5f, "    (-1 = RANDOM : -2 = STOP RANDOM : -3 PASS RANDOM)");
        }
        if (step >= 2) {
            if (step == 2) {
                fontcolor = FONT_COLOR_YELLOW;
            } else {
                fontcolor = FONT_COLOR_WHITE;
            }
            textY += 16;
            print8(textX, textY, 1.5f, "SET STAT ALL OK ?");
        }
        HuPrcVSleep();
    } while (step < 3);
    if (playerSel >= 0) {
        playerList[0] = playerSel;
        playerNum = 1;
    } else if (playerSel == -1) {
        for (i = 0, playerNum = 0; i < MBPlayerNum; playerNum++, i++) {
            playerList[playerNum] = i;
        }
    } else {
        for (i = 0, playerNum = 0; i < MBPlayerNum; i++) {
            if (i != work->playerNo) {
                playerList[playerNum] = i;
                playerNum++;
            }
        }
    }
    if (capSel >= 0) {
        listSel[0] = listSel[capSel];
        selNum = 1;
    } else if (capSel == -2) {
        for (i = 0, selNum = 0; i < listNum; i++) {
            useMode = MBCapsuleUseModeGet(listAll[i].capsuleNo);
            if (useMode == 1) {
                listSel[selNum] = listAll[i];
                selNum++;
            }
        }
    } else if (capSel == -3) {
        for (i = 0, selNum = 0; i < listNum; i++) {
            useMode = MBCapsuleUseModeGet(listAll[i].capsuleNo);
            if (useMode == 2) {
                listSel[selNum] = listAll[i];
                selNum++;
            }
        }
    }
    for (i = 1; i < MBMasuNumGet(); i++) {
        if (MBMasuTypeGet(i) == 1 || MBMasuTypeGet(i) == 2) {
            capSel = listSel[MBRandMod(selNum)].capsuleNo;
            if (capSel != 0x28) {
                MBCapsuleMasuParamSet(i, capSel, playerList[MBRandMod(playerNum)]);
            } else {
                MBCapsuleMasuParamSet(i, capSel, 8);
            }
        }
    }
done:
    HuPrcEnd();
}

static GXColor capsuleRingHitColor = {255, 255, 127, 255};

void MBCapsuleDebugSetCapsuleDestroy(void)
{
}

/* Slides the two duel participants' status panels into their side positions; optionally waits for
 * both moves. */
void MBCapsuleStatusDispSet(int leftPlayer, int rightPlayer, BOOL waitF)
{
    HuVecF posBegin;
    HuVecF posEnd;

    leftPlayer = CapsuleGrpGet(leftPlayer);
    rightPlayer = CapsuleGrpGet(rightPlayer);
    if (MBStatusDispGet(leftPlayer) == FALSE) {
        posBegin.x = -130.0f;
        posBegin.y = 240.0f;
        posBegin.z = 0.0f;
    } else {
        MBStatusPosGet(leftPlayer, &posBegin);
    }
    posEnd.x = 130.0f;
    posEnd.y = 240.0f;
    posEnd.z = 0.0f;
    MBStatusMoveSet(leftPlayer, &posBegin, &posEnd, STATUS_MOVE_SIN, 30);

    if (MBStatusDispGet(rightPlayer) == FALSE) {
        posBegin.x = 706.0f;
        posBegin.y = 240.0f;
        posBegin.z = 0.0f;
    } else {
        MBStatusPosGet(rightPlayer, &posBegin);
    }
    posEnd.x = 446.0f;
    posEnd.y = 240.0f;
    posEnd.z = 0.0f;
    MBStatusMoveSet(rightPlayer, &posBegin, &posEnd, STATUS_MOVE_SIN, 30);

    if (waitF) {
        do {
            HuPrcVSleep();
        } while (!MBStatusMoveCheck(leftPlayer)
            || !MBStatusMoveCheck(rightPlayer));
    }
}

/* Slides duel status panels off the screen; optionally waits for both transitions to finish. */
void MBCapsuleDuelStatusOffSet(int leftPlayer, int rightPlayer, BOOL waitF)
{
    HuVecF posEnd;
    HuVecF posBegin;

    leftPlayer = CapsuleGrpGet(leftPlayer);
    rightPlayer = CapsuleGrpGet(rightPlayer);

    posEnd.x = -130.0f;
    posEnd.y = 240.0f;
    posEnd.z = 0.0f;
    posBegin.x = 130.0f;
    posBegin.y = 240.0f;
    posBegin.z = 0.0f;
    MBStatusMoveSet(
        leftPlayer, &posBegin, &posEnd, STATUS_MOVE_REVCOS, 30);

    posEnd.x = 706.0f;
    posEnd.y = 240.0f;
    posEnd.z = 0.0f;
    posBegin.x = 446.0f;
    posBegin.y = 240.0f;
    posBegin.z = 0.0f;
    MBStatusMoveSet(
        rightPlayer, &posBegin, &posEnd, STATUS_MOVE_REVCOS, 30);

    if (waitF) {
        do {
            HuPrcVSleep();
        } while (!MBStatusMoveCheck(leftPlayer)
            || !MBStatusMoveCheck(rightPlayer));
    }
}

/* Shows the two duel participants' top status panels; optionally waits for their entrance. */
void MBCapsuleDuelStatusOnSet(int leftPlayer, int rightPlayer, BOOL waitF)
{
    HuVecF posOff;
    HuVecF posOn;

    leftPlayer = CapsuleGrpGet(leftPlayer);
    rightPlayer = CapsuleGrpGet(rightPlayer);

    MBStatusPosOffGet(0, (HuVec2f *)&posOff);
    MBStatusPosOnGet(0, (HuVec2f *)&posOn);
    MBStatusLayoutSet(leftPlayer, STATUS_LAYOUT_TOP);
    MBStatusMoveSet(leftPlayer, &posOff, &posOn, STATUS_MOVE_SIN, 30);

    MBStatusPosOffGet(1, (HuVec2f *)&posOff);
    MBStatusPosOnGet(1, (HuVec2f *)&posOn);
    MBStatusLayoutSet(rightPlayer, STATUS_LAYOUT_TOP);
    MBStatusMoveSet(rightPlayer, &posOff, &posOn, STATUS_MOVE_SIN, 30);

    if (waitF) {
        do {
            HuPrcVSleep();
        } while (!MBStatusMoveCheck(leftPlayer) || !MBStatusMoveCheck(rightPlayer));
    }
}

/* Hides the two duel participants' status panels and, when requested, waits before forcing them
 * off. */
void MBCapsuleDuelStatusDispSet(int leftPlayer, int rightPlayer, BOOL waitF)
{
    HuVecF posOff;
    HuVecF posOn;

    leftPlayer = CapsuleGrpGet(leftPlayer);
    rightPlayer = CapsuleGrpGet(rightPlayer);

    MBStatusPosOffGet(0, (HuVec2f *)&posOff);
    MBStatusPosOnGet(0, (HuVec2f *)&posOn);
    MBStatusMoveSet(leftPlayer, &posOn, &posOff, STATUS_MOVE_REVCOS, 30);

    MBStatusPosOffGet(1, (HuVec2f *)&posOff);
    MBStatusPosOnGet(1, (HuVec2f *)&posOn);
    MBStatusMoveSet(rightPlayer, &posOn, &posOff, STATUS_MOVE_REVCOS, 30);

    if (waitF) {
        do {
            HuPrcVSleep();
        } while (!MBStatusMoveCheck(leftPlayer) || !MBStatusMoveCheck(rightPlayer));
        MBStatusDispForceSet(leftPlayer, FALSE);
        MBStatusDispForceSet(rightPlayer, FALSE);
    }
}

/* Changes visibility for every player's status panel, settling mixed visibility before showing
 * all. */
void MBCapsuleStatusDispSetAll(BOOL dispF, BOOL waitF)
{
    int i;
    int playerNum;
    int dispNum;
    BOOL allDispF;
    BOOL allNoDispF;

    for (i = 0, playerNum = 0; i < MBPlayerTurnNum; i++) {
        playerNum++;
    }

    for (i = 0, dispNum = 0; i < MBPlayerTurnNum; i++) {
        if (MBStatusDispGet(i) != FALSE) {
            dispNum++;
        }
    }
    if (dispNum == playerNum) {
        allDispF = TRUE;
    } else {
        allDispF = FALSE;
    }

    for (i = 0, dispNum = 0; i < MBPlayerTurnNum; i++) {
        if (MBStatusDispGet(i) == FALSE) {
            dispNum++;
        }
    }
    if (dispNum == playerNum) {
        allNoDispF = TRUE;
    } else {
        allNoDispF = FALSE;
    }

    if (dispF) {
        if (allDispF) {
            return;
        }
        if (allDispF == FALSE && allNoDispF == FALSE) {
            MBCapsuleStatusDispSetAll(FALSE, TRUE);
        }
    } else if (allNoDispF) {
        return;
    }
    MBStatusDispSetAll(dispF);

    if (waitF) {
        do {
            for (i = 0; i < MBPlayerTurnNum; i++) {
                if (MBStatusMoveCheck(i) == FALSE) {
                    break;
                }
            }
            HuPrcVSleep();
        } while (i < MBPlayerTurnNum);
    }
}

/* Returns whether only playerNo's status panel is visible among the four players. */
BOOL MBCapsuleStatusDispCheck(int playerNo)
{
    int i;

    playerNo = CapsuleGrpGet(playerNo);
    for (i = 0; i < MBPlayerTurnNum; i++) {
        if (i == playerNo) {
            if (MBStatusDispGet(i) == FALSE) {
                break;
            }
        } else if (MBStatusDispGet(i) != FALSE) {
            break;
        }
    }
    if (i >= MBPlayerTurnNum) {
        return TRUE;
    } else {
        return FALSE;
    }
}

/* Capsule event setup clears the per-player object-manager handles for movement effects. */
void MBPlayerMoveObjInit(void)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        capsulePlayerMoveObj[i] = NULL;
    }
}

/* Starts the capsule-hit movement with an upward velocity. With useMotF false, it enters the
 * lift phase instead, although that phase's path and duration are still zeroed. */
void MBPlayerMoveHitCreate(int playerNo, BOOL useMotF, BOOL useShiftF)
{
    OMOBJ *obj;
    CAPEFFMOVEWORK *workP;
    void *workData;

    obj = capsulePlayerMoveObj[playerNo] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBPlayerMoveObjExec);
    workData = HuMemDirectMallocNum(HEAP_HEAP, sizeof(CAPEFFMOVEWORK), 0x10000000);
    workP = obj->data = workData;
    memset(workP, 0, sizeof(CAPEFFMOVEWORK));
    if (useMotF) {
        workP->motNo = 4;
    } else {
        workP->motNo = -1;
    }
    if (useShiftF) {
        workP->nextMotNo = 11;
    } else {
        workP->nextMotNo = -1;
    }
    workP->playerNo = playerNo;
    workP->state = 0;
    workP->useMotF = useMotF;
    workP->useShiftF = useShiftF;
    workP->minYF = TRUE;
    MBPlayerPosGet(playerNo, &workP->pos);
    workP->minY = workP->pos.y;
    workP->gravityStep = CAPEVENT_GRAVITY / 1.5f;
    workP->velocity.x = workP->velocity.z = 0.0f;
    workP->velocity.y = 100.0f * 0.6f;
    if (workP->useMotF && workP->motNo != -1) {
        workP->state = 0;
        MBPlayerMotionSet(playerNo, workP->motNo, 0);
    } else {
        workP->state = 1;
        if (workP->useShiftF && workP->nextMotNo != -1) {
            MBPlayerMotionShiftSet(playerNo, workP->nextMotNo, 0.0f, 8.0f,
                ((1 << 30) | (1 << 0)));
        }
    }
    MBPlayerPosFixSnapSet(workP->playerNo, FALSE);
}

/* Starts the per-frame upward ejection used by capsule movement events. */
void MBPlayerMoveEjectCreate(int playerNo, BOOL useShiftF)
{
    OMOBJ *obj;
    CAPEFFMOVEWORK *workP;
    void *workData;

    obj = capsulePlayerMoveObj[playerNo] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBPlayerMoveObjExec);
    workData = HuMemDirectMallocNum(HEAP_HEAP, sizeof(CAPEFFMOVEWORK), 0x10000000);
    workP = obj->data = workData;
    memset(workP, 0, sizeof(CAPEFFMOVEWORK));
    workP->motNo = -1;
    if (useShiftF) {
        workP->nextMotNo = 11;
    } else {
        workP->nextMotNo = -1;
    }
    workP->playerNo = playerNo;
    workP->state = 0;
    workP->useMotF = TRUE;
    workP->useShiftF = useShiftF;
    workP->minYF = TRUE;
    MBPlayerPosGet(playerNo, &workP->pos);
    workP->minY = workP->pos.y;
    workP->gravityStep = CAPEVENT_GRAVITY / 1.5f;
    workP->velocity.x = workP->velocity.z = 0.0f;
    workP->velocity.y = 80.0f;
    workP->state = 0;
    MBPlayerPosFixSnapSet(workP->playerNo, FALSE);
}

/* Starts the capsule lift-and-return movement, using the masu position to set its travel
 * direction. */
void MBPlayerMoveIdleCreate(int playerNo, int moveTime)
{
    OMOBJ *obj;
    CAPEFFMOVEWORK *workP;
    int masuId;
    void *workData;
    HuVecF masuPos;
    HuVecF delta;

    obj = capsulePlayerMoveObj[playerNo] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBPlayerMoveObjExec);
    workData = HuMemDirectMallocNum(HEAP_HEAP, sizeof(CAPEFFMOVEWORK), 0x10000000);
    workP = obj->data = workData;
    memset(workP, 0, sizeof(CAPEFFMOVEWORK));
    workP->motNo = 4;
    workP->nextMotNo = 11;
    workP->playerNo = playerNo;
    workP->state = 1;
    workP->useMotF = TRUE;
    workP->useShiftF = TRUE;
    workP->minYF = TRUE;
    MBPlayerPosGet(playerNo, &workP->pos);
    workP->minY = workP->pos.y;
    workP->gravityStep = CAPEVENT_GRAVITY / 1.5f;
    workP->velocity.x = workP->velocity.z = 0.0f;
    workP->velocity.y = 80.0f;
    workP->state = 1;
    masuId = GwPlayer[playerNo].masuId;
    MBMasuPosGet(masuId, &masuPos);
    MBPlayerPosGet(playerNo, &workP->posStart);
    workP->posEnd = workP->posStart;
    workP->posEnd.y += 1000.0f;
    PSVECSubtract(&workP->posStart, &masuPos, &delta);
    PSVECScale(&delta, &delta, 4.0f);
    PSVECAdd(&workP->posEnd, &delta, &workP->outboundEndPos);
    workP->moveTime = moveTime;
    workP->time = 0;
    workP->rotSpeed = 2.0f * (-0.5f
        + MBCapsuleEffRandF());
    MBPlayerRotGet(playerNo, &workP->rot);
    MBPlayerMotionSet(playerNo, workP->motNo, 0);
    MBPlayerPosFixSnapSet(workP->playerNo, FALSE);
}

/* Sets the landing height for an active player movement effect instead of following the masu
 * height. */
void MBPlayerMoveMinYSet(int playerNo, float minY)
{
    CAPEFFMOVEWORK *workP;
    OMOBJ *obj = capsulePlayerMoveObj[playerNo];

    if (obj != NULL) {
        workP = obj->data;
        workP->minY = minY;
        workP->minYF = FALSE;
    }
}

/* Replaces the gravity step and velocity vector of an active player movement effect. */
void MBPlayerMoveVelSet(int playerNo, float gravityStep, HuVecF *moveDir)
{
    CAPEFFMOVEWORK *workP;
    OMOBJ *obj = capsulePlayerMoveObj[playerNo];

    if (obj != NULL) {
        workP = obj->data;
        workP->gravityStep = gravityStep;
        workP->velocity = *moveDir;
    }
}

/* Object-manager callback that advances a capsule movement effect and removes it when finished. */
void MBPlayerMoveObjExec(OMOBJ *obj)
{
    CAPEFFMOVEWORK *workP = obj->data;
    HuVecF pos;
    float weight;
    float minY;

    switch (workP->state) {
        case 0:
            PSVECAdd(&workP->pos, &workP->velocity, &workP->pos);
            workP->velocity.y -= workP->gravityStep;
            if (workP->minYF) {
                MBMasuPosGet(GwPlayer[workP->playerNo].masuId, &pos);
                minY = pos.y;
            } else {
                minY = workP->minY;
            }
            if (workP->pos.y <= minY) {
                workP->pos.y = minY;
                workP->state = 4;
                if (workP->useShiftF && workP->nextMotNo != -1) {
                    MBPlayerMotionShiftSet(workP->playerNo, workP->nextMotNo,
                        0.0f, 8.0f, ((1 << 30) | (1 << 0)));
                } else {
                    MBPlayerMotionShiftSet(workP->playerNo, 1, 0.0f, 8.0f,
                        ((1 << 30) | (1 << 0)));
                }
                MBPlayerPosFixSnapSet(workP->playerNo, TRUE);
            }
            MBPlayerPosSetV(workP->playerNo, &workP->pos);
            break;

        case 1:
            weight = (float)++workP->time / 60.0f;
            MBCapsuleBezierGetV(weight, &workP->posStart.x,
                &workP->posEnd.x, &workP->outboundEndPos.x, &pos.x);
            MBPlayerPosSetV(workP->playerNo, &pos);
            MBPlayerRotSet(workP->playerNo, workP->rot.x,
                workP->rot.y + ((720.0f * weight) * workP->rotSpeed),
                workP->rot.z);
            if (weight >= 1.0f) {
                MBPlayerDispSet(workP->playerNo, FALSE);
                workP->state = 2;
                workP->time = 0;
            }
            break;

        case 2:
            if (++workP->time >= workP->moveTime) {
                workP->pos = workP->posEnd;
                workP->pos.y = 1000.0f + workP->posStart.y;
                MBPlayerPosSetV(workP->playerNo, &workP->pos);
                MBPlayerRotSetV(workP->playerNo, &workP->rot);
                MBPlayerDispSet(workP->playerNo, TRUE);
                workP->minY = workP->posStart.y;
                workP->state = 0;
                workP->time = 0;
            }
            break;

        case 4:
            break;
    }

    if (MBKillCheck() || workP->state == 4
        || capsulePlayerMoveObj[workP->playerNo] == NULL) {
        HuMemDirectFree(workP);
        obj->data = NULL;
        omDelObjEx(MBObjMan, obj);
        capsulePlayerMoveObj[workP->playerNo] = NULL;
    }
}

/* Returns TRUE when the movement object is absent or its state is at least 1, including the
 * outward lift and hidden delay; the ballistic state 0 returns FALSE. */
BOOL MBPlayerMoveObjCheck(int playerNo)
{
    OMOBJ *obj = capsulePlayerMoveObj[playerNo];
    CAPEFFMOVEWORK *workP;

    if (obj == NULL) {
        return TRUE;
    }
    workP = obj->data;
    if (workP->state >= 1) {
        return TRUE;
    }
    return FALSE;
}

void MBPlayerMoveObjClose(int playerNo)
{
    capsulePlayerMoveObj[playerNo] = NULL;
}

/* Clears all per-player movement-effect handles during capsule event teardown. */
void MBPlayerMoveObjKill(void)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        capsulePlayerMoveObj[i] = NULL;
    }
}

/* Creates the capsule burst effect object before an event adds its particles. */
OMOBJ *MBCapsuleExplodeEffCreate(void)
{
    CAPEFFEXPLODEWORK *workP;
    OMOBJ *obj;
    HU3D_MODEL *modelP;
    ANIMDATA *animP;
    void *workData;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    int objIdx;
    int modelId;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleExplodeEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleExplodeEffObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleExplodeEffUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP,
        sizeof(CAPEFFEXPLODEWORK), 0x10000000);
    obj->data = workData;
    workP = workData;
    memset(workP, 0, sizeof(CAPEFFEXPLODEWORK));
    animP = HuSprAnimRead(HuDataReadNum(
        DATANUM(0xf0000, 51), 0x10000000));
    workP->animP = animP;
    workP->modelId = modelId = CapsuleEffCreate(animP, 256);
    Hu3DModelLayerSet(workP->modelId, 5);
    workP->num = 0;
    workP->objIdx = objIdx;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->renderBlendMode = 0;
    particleP->renderFlags = 2;
    return obj;
}

/* Creates the capsule exhaust effect object before an event adds its particles. */
OMOBJ *MBCapsuleExhaustEffCreate(void)
{
    CAPEFFEXPLODEWORK *workP;
    OMOBJ *obj;
    HU3D_MODEL *modelP;
    ANIMDATA *animP;
    void *workData;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    int objIdx;
    int modelId;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleExplodeEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleExplodeEffObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleExplodeEffUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP,
        sizeof(CAPEFFEXPLODEWORK), 0x10000000);
    obj->data = workData;
    workP = workData;
    memset(workP, 0, sizeof(CAPEFFEXPLODEWORK));
    animP = HuSprAnimRead(HuDataReadNum(
        DATANUM(0xf0000, 50), 0x10000000));
    workP->animP = animP;
    workP->modelId = modelId = CapsuleEffCreate(animP, 256);
    Hu3DModelLayerSet(workP->modelId, 5);
    workP->num = 0;
    workP->objIdx = objIdx;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->renderBlendMode = 0;
    particleP->renderFlags = 2;
    return obj;
}

/* Advances burst particles once per object-manager update and releases the effect on shutdown. */
void MBCapsuleExplodeEffUpdate(OMOBJ *obj)
{
    CAPEFFEXPLODEWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    CAPEFFEXPLODEPARTICLEWORK *particleWorkP;

    workP = obj->data;
    if (MBKillCheck() || capsuleExplodeEffObj[workP->objIdx] == (OMOBJ *)-1) {
        Hu3DModelKill(workP->modelId);
        workP->modelId = -1;
        HuSprAnimKill(workP->animP);
        workP->animP = NULL;
        capsuleExplodeEffObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (workP->num <= 0) {
        Hu3DModelAttrSet(workP->modelId, 1);
        return;
    }
    Hu3DModelAttrReset(workP->modelId, 1);
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    particleP->_unk21[3] = 0;
    for (i = 0; i < particleP->num; i++, particleWorkP++) {
        if (particleWorkP->mode == 0) {
            continue;
        }
        particleWorkP->pos.x += particleWorkP->vel.x;
        particleWorkP->pos.y += particleWorkP->vel.y;
        particleWorkP->pos.z += particleWorkP->vel.z;
        if (particleWorkP->_unk18 != 0.0f) {
            PSVECScale(&particleWorkP->vel, &particleWorkP->vel, particleWorkP->_unk18);
        }
        particleWorkP->angle += particleWorkP->angleStep;
        if (particleWorkP->angle >= 360.0f) {
            particleWorkP->angle -= 360.0f;
        }
        particleWorkP->fadeTime += particleWorkP->fadeStep;
        particleWorkP->color.a = (1.0f - particleWorkP->fadeTime / 16.0f)
            * particleWorkP->_unk14;
        if (particleWorkP->fadeTime >= 16.0f) {
            particleWorkP->mode = 0;
            particleWorkP->pat = 0;
            particleWorkP->_unk02 = 0;
            particleWorkP->active = 0.0f;
            workP->num--;
        }
    }
}

/* Marks a burst effect for release by its next object-manager update. */
void MBCapsuleExplodeEffKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleExplodeEffObj[i] == obj) {
            break;
        }
    }
    capsuleExplodeEffObj[i] = (OMOBJ *)-1;
}

/* Returns the number of active burst particles so capsule events can wait for the effect to
 * finish. */
int MBCapsuleExplodeEffAnimGet(OMOBJ *obj)
{
    int i;
    CAPEFFEXPLODEWORK *workP;

    for (i = 0; i < 8; i++) {
        if (capsuleExplodeEffObj[i] == obj) {
            break;
        }
    }
    if (capsuleExplodeEffObj[i] == NULL) {
        return 0;
    } else {
        workP = obj->data;
        return workP->num;
    }
}

/* Replaces the sprite animation used by a burst effect before its next particle batch. */
void MBCapsuleExplodeEffAnimSet(OMOBJ *obj, int dataNum)
{
    CAPEFFEXPLODEPARTWORK *particleP;
    CAPEFFEXPLODEWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    void *dataP;

    for (i = 0; i < 8; i++) {
        if (capsuleExplodeEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    dataP = particleP->data;
    if (workP->animP != NULL) {
        HuSprAnimKill(workP->animP);
    }
    workP->animP = particleP->animP =
        HuSprAnimRead(HuDataReadNum(dataNum, 0x10000000));
}

/* Adds one burst particle in the first inactive slot; it uses pos, vel, angleStep, active and
 * fadeStep, forces RGB to white, and keeps color alpha. */
int MBCapsuleExplodeEffAdd(OMOBJ *obj, HuVecF pos, HuVecF vel, float active,
    float angleStep, float fadeStep, GXColor color)
{
    CAPEFFEXPLODEWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    CAPEFFEXPLODEPARTICLEWORK *particleWorkP;

    for (i = 0; i < 8; i++) {
        if (capsuleExplodeEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    i = 0;
    while (i < particleP->num) {
        if (particleWorkP->mode == 0) {
            break;
        }
        i++;
        particleWorkP++;
    }
    if (i >= particleP->num) {
        return -1;
    }
    particleWorkP->mode = 1;
    particleWorkP->_unk02 = particleWorkP->_unk04 = 0;
    particleWorkP->pos.x = pos.x;
    particleWorkP->pos.y = pos.y;
    particleWorkP->pos.z = pos.z;
    particleWorkP->vel.x = vel.x;
    particleWorkP->vel.y = vel.y;
    particleWorkP->vel.z = vel.z;
    particleWorkP->angleStep = angleStep;
    particleWorkP->_unk14 = color.a;
    particleWorkP->_unk18 = 0.0f;
    particleWorkP->active = active;
    particleWorkP->color.r = color.r;
    particleWorkP->color.g = color.g;
    particleWorkP->color.b = color.b;
    particleWorkP->color.a = color.a;
    particleWorkP->color.r = particleWorkP->color.g =
        particleWorkP->color.b = 255;
    particleWorkP->angle = 0.0f;
    particleWorkP->pat = 0;
    particleWorkP->_unk02 = 0;
    particleWorkP->fadeTime = 0.0f;
    particleWorkP->fadeStep = fadeStep;
    workP->num++;
    return i;
}

/* Adds one randomly scattered burst particle around pos; time sets the fade speed. */
int MBCapsuleExplodeEffAdd2(OMOBJ *obj, HuVecF *pos, int time, float active,
    float scale)
{
    HuVecF posTemp;
    HuVecF velTemp;
    GXColor colorTemp;

    posTemp.x = pos->x + (scale * (-0.5f + MBCapsuleEffRandF()));
    posTemp.y = pos->y + (scale * (-0.5f + MBCapsuleEffRandF()));
    posTemp.z = pos->z + (scale * (-0.5f + MBCapsuleEffRandF()));
    velTemp.x = 0.1f * (100.0f * (-0.5f + MBCapsuleEffRandF()));
    velTemp.z = 0.1f * (100.0f * (-0.5f + MBCapsuleEffRandF()));
    velTemp.y = 0.1f * (100.0f * (1.0f + (0.5f * MBCapsuleEffRandF())));
    colorTemp.r = colorTemp.g = colorTemp.b = 255;
    colorTemp.a = 64;
    return MBCapsuleExplodeEffAdd(obj, posTemp, velTemp, active,
        5.0f * (-0.5f + MBCapsuleEffRandF()), 16.0f / time, colorTemp);
}

/* Sets the velocity decay factor of one burst particle. */
void MBCapsuleExplodeEffScaleSet(OMOBJ *obj, int index, float scale)
{
    CAPEFFEXPLODEWORK *workP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    int i;
    CAPEFFEXPLODEPARTICLEWORK *particleWorkP;
    HU3D_MODEL *modelP;

    for (i = 0; i < 8; i++) {
        if (capsuleExplodeEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    if (index < 0 || index >= particleP->num) {
        return;
    }
    particleWorkP = &((CAPEFFEXPLODEPARTICLEWORK *)particleP->data)[index];
    particleWorkP->_unk18 = scale;
}

/* Offsets a burst-particle pair along the normalized horizontal vector formed from vel.z and
 * vel.x (both stay at pos if that vector is zero), gives opposite spin, and packs their slot IDs
 * into the return value. */
int MBCapsuleKillerDustEffAdd(OMOBJ *obj, HuVecF pos, HuVecF vel,
    float active, float angleStep, float distance, float fadeStep,
    GXColor color)
{
    HuVecF posTemp;
    HuVecF dir;
    int result;
    int secondParticleId;
    float halfDistance;

    dir.x = vel.z;
    dir.z = vel.x;
    dir.y = 0.0f;
    if (PSVECMag(&dir) > 0.0f) {
        PSVECNormalize(&dir, &dir);
    }
    halfDistance = 0.5f * distance;
    posTemp.x = pos.x + (dir.x * halfDistance);
    posTemp.y = pos.y + (dir.y * halfDistance);
    posTemp.z = pos.z + (dir.z * halfDistance);
    result = MBCapsuleExplodeEffAdd(obj, posTemp, vel, active, angleStep,
        fadeStep, color);
    posTemp.x = pos.x - (dir.x * halfDistance);
    posTemp.y = pos.y - (dir.y * halfDistance);
    posTemp.z = pos.z - (dir.z * halfDistance);
    secondParticleId = MBCapsuleExplodeEffAdd(obj, posTemp, vel, active, -angleStep,
        fadeStep, color);
    return (result << 16) | secondParticleId;
}

/* Adds a burst-particle pair around an angle-selected point with opposite spin and randomized
 * velocity, alpha and fade. The paired offsets coincide if horizontal velocity is zero, and the
 * add routine forces RGB to white. */
void MBCapsuleExplodeEffCircleAdd(OMOBJ *obj, HuVecF *posP, float radius,
    float scale, float angle)
{
    HuVecF posBase;
    HuVecF velBase;
    GXColor colorTemp;
    float value;
    float randF;
    posBase.x = posP->x + (radius * (scale * CapsuleCosDeg(angle)));
    posBase.y = posP->y + 50.0f;
    posBase.z = posP->z + (radius * (scale * CapsuleSinDeg(angle)));
    value = 100.0f * (0.005f + (0.04f *
        MBCapsuleEffRandF()));
    velBase.x = value * CapsuleCosDeg(angle);
    velBase.y = value * CapsuleSinDeg(angle);
    velBase.z = 0.0f;
    randF = MBCapsuleEffRandF();
    colorTemp.r = 64.0f + (32.0f * randF);
    colorTemp.g = 64.0f + (32.0f * randF);
    colorTemp.b = 64.0f + (32.0f * randF);
    colorTemp.a = 64.0f + (63.0f *
        MBCapsuleEffRandF());
    MBCapsuleKillerDustEffAdd(obj, posBase, velBase,
        100.0f * (1.0f + (0.5f * MBCapsuleEffRandF())), 2.5f,
        100.0f * (0.5f + (0.5f * MBCapsuleEffRandF())),
        0.33f + (0.2f * MBCapsuleEffRandF()), colorTemp);
}

/* Adds two randomized layers of drifting dust around the capsule position supplied by its event. */
void MBCapsuleDustCloudAdd(OMOBJ *obj, HuVecF *posP)
{
    HuVecF posBase;
    HuVecF velBase;
    GXColor colorTemp;
    int i;
    float angle;
    float value;

    for (i = 0; i < 32; i++) {
        angle = 11.25f * (float)i;
        value = 0.75f * (100.0f * (0.5f *
            MBCapsuleEffRandF()));
        posBase.x = posP->x + (value * CapsuleCosDeg(angle));
        posBase.y = 100.0f + (posP->y + (value * CapsuleSinDeg(angle)));
        posBase.z = 50.0f + posP->z;
        value = 100.0f * (0.005f + (0.04f *
            MBCapsuleEffRandF()));
        velBase.x = value * CapsuleCosDeg(angle);
        velBase.y = value * CapsuleSinDeg(angle);
        velBase.z = 0.0f;
        value = MBCapsuleEffRandF();
        colorTemp.r = 32.0f + (32.0f * value);
        colorTemp.g = 32.0f + (32.0f * value);
        colorTemp.b = 32.0f + (32.0f * value);
        colorTemp.a = 128.0f + (63.0f *
            MBCapsuleEffRandF());
        MBCapsuleKillerDustEffAdd(obj, posBase, velBase,
            100.0f * (1.5f + (0.5f * MBCapsuleEffRandF())),
            -0.5f + MBCapsuleEffRandF(),
            100.0f * (0.5f + (0.5f * MBCapsuleEffRandF())),
            0.33f + (0.66f * MBCapsuleEffRandF()), colorTemp);
    }

    for (i = 0; i < 32; i++) {
        angle = 360.0f
            * MBCapsuleEffRandF();
        value = 0.33f * (100.0f * (0.5f *
            MBCapsuleEffRandF()));
        posBase.x = posP->x + (1.25f * (100.0f * (-0.5f
            + MBCapsuleEffRandF())));
        posBase.y = posP->y + (1.25f * (100.0f * (-0.5f
            + MBCapsuleEffRandF())));
        posBase.z = posP->z + (50.0f
            * MBCapsuleEffRandF());
        value = 100.0f * (0.005f + (0.04f *
            MBCapsuleEffRandF()));
        velBase.x = value * CapsuleCosDeg(angle);
        velBase.y = value * CapsuleSinDeg(angle);
        velBase.z = 0.0f;
        value = MBCapsuleEffRandF();
        colorTemp.r = 32.0f + (32.0f * value);
        colorTemp.g = 32.0f + (32.0f * value);
        colorTemp.b = 32.0f + (32.0f * value);
        colorTemp.a = 128.0f + (63.0f *
            MBCapsuleEffRandF());
        MBCapsuleKillerDustEffAdd(obj, posBase, velBase,
            100.0f * (1.5f + (0.5f * MBCapsuleEffRandF())),
            -0.5f + MBCapsuleEffRandF(),
            100.0f * (0.5f + (0.5f * MBCapsuleEffRandF())),
            0.33f + (0.66f * MBCapsuleEffRandF()), colorTemp);
    }
}

/* Adds a radial dust burst at the position passed by capsule selection and movement events. */
void MBCapsuleDustExplodeAdd(OMOBJ *obj, HuVecF *posP)
{
    HuVecF posBase;
    HuVecF velBase;
    GXColor colorTemp;
    int i;
    float angle;
    float value;

    for (i = 0; i < 32; i++) {
        angle = 11.25f * (float)i;
        value = 0.33f * (100.0f *
            MBCapsuleEffRandF());
        posBase.x = posP->x + (value * CapsuleCosDeg(angle));
        posBase.y = 100.0f + (posP->y + (value * CapsuleSinDeg(angle)));
        posBase.z = 50.0f + posP->z;
        value = 100.0f * (0.005f + (0.04f *
            MBCapsuleEffRandF()));
        velBase.x = value * CapsuleCosDeg(angle);
        velBase.y = value * CapsuleSinDeg(angle);
        velBase.z = 0.0f;
        value = MBCapsuleEffRandF();
        colorTemp.r = 192.0f + (32.0f * value);
        colorTemp.g = 192.0f + (32.0f * value);
        colorTemp.b = 192.0f + (32.0f * value);
        colorTemp.a = 192.0f + (63.0f *
            MBCapsuleEffRandF());
        MBCapsuleKillerDustEffAdd(obj, posBase, velBase,
            100.0f * (1.0f + (0.5f * MBCapsuleEffRandF())),
            -0.5f + MBCapsuleEffRandF(),
            100.0f * (0.5f + (0.5f * MBCapsuleEffRandF())),
            0.33f + (0.66f * MBCapsuleEffRandF()), colorTemp);
    }
}

void MBCapsuleDustHeavyAdd(OMOBJ *obj, HuVecF *posP)
{
    HuVecF posBase;
    HuVecF velBase;
    GXColor colorTemp;
    int i;
    u32 id;
    float angle;
    float value;

    for (i = 0; i < 32; i++) {
        angle = 22.5f * (float)i;
        angle += 20.0f * (-0.5f +
            MBCapsuleEffRandF());
        value = 0.33f * (100.0f *
            MBCapsuleEffRandF());
        posBase.x = posP->x + (value * CapsuleCosDeg(angle));
        posBase.y = 50.0f + posP->y;
        posBase.z = posP->z + (value * CapsuleSinDeg(angle));
        value = 100.0f * (0.03f + (0.06f *
            MBCapsuleEffRandF()));
        velBase.x = value * CapsuleCosDeg(angle);
        velBase.y = 0.01f * (100.0f *
            MBCapsuleEffRandF());
        velBase.z = value * CapsuleSinDeg(angle);
        value = MBCapsuleEffRandF();
        colorTemp.r = 192.0f + (63.0f * value);
        colorTemp.g = 192.0f + (63.0f * value);
        colorTemp.b = 192.0f + (63.0f * value);
        colorTemp.a = 64.0f + (63.0f *
            MBCapsuleEffRandF());
        id = MBCapsuleKillerDustEffAdd(obj, posBase, velBase,
            100.0f * (1.0f + (0.5f * MBCapsuleEffRandF())),
            -0.5f + MBCapsuleEffRandF(),
            100.0f * (0.5f + (0.5f * MBCapsuleEffRandF())),
            0.33f + (0.66f * MBCapsuleEffRandF()), colorTemp);
        MBCapsuleExplodeEffScaleSet(obj, id & 0xFFFF, 0.95f);
        MBCapsuleExplodeEffScaleSet(obj, id >> 16, 0.95f);
    }
    MBCameraQuakeSet(30, 50.0f);
}

/* Adds a rotation-aligned ring of dust particles for the requested capsule effect. */
void MBCapsuleDustMultiAdd(OMOBJ *obj, HuVecF *posP, HuVecF *rotP, int num)
{
    Mtx mtx;
    HuVecF posTemp;
    HuVecF velTemp;
    GXColor colorTemp;
    int i;
    int angle;
    int colorBase;
    float sinAngle;
    float cosAngle;

    mtxRot(mtx, rotP->x, rotP->y, rotP->z);
    for (i = 0; i < num; i++) {
        posTemp.x = posP->x;
        posTemp.y = posP->y;
        posTemp.z = posP->z;
        angle = (int)((360.0f / (float)num) * (float)i);
        sinAngle = MBSinDeg((float)angle);
        velTemp.x = 0.075f * (100.0f * sinAngle)
            * (0.9f + (0.1f *
                MBCapsuleEffRandF()));
        velTemp.y = 0.0f;
        cosAngle = MBCosDeg((float)angle);
        velTemp.z = 0.075f * (100.0f * cosAngle)
            * (0.9f + (0.1f *
                MBCapsuleEffRandF()));
        PSMTXMultVec(mtx, &velTemp, &velTemp);
        colorBase = 63.0f
            * MBCapsuleEffRandF();
        colorTemp.r = colorBase + 192;
        colorTemp.g = colorBase + 192;
        colorTemp.b = colorBase + 192;
        colorTemp.a = 192.0f + (63.0f *
            MBCapsuleEffRandF());
        MBCapsuleExplodeEffAdd(obj, posTemp, velTemp, 200.0f,
            0.5f * (-0.5f +
                MBCapsuleEffRandF()),
            0.33f, colorTemp);
    }
}

/* Adds a ring of heavy dust puffs around posP, rotated by rotP; num sets the puff count. */
void MBCapsuleDustHeavyAdd2(OMOBJ *obj, HuVecF *posP, HuVecF *rotP, int num)
{
    Mtx mtx;
    HuVecF posTemp;
    HuVecF velTemp;
    GXColor colorTemp;
    int i;
    int angle;
    int colorBase;
    float sinAngle;
    float cosAngle;

    mtxRot(mtx, rotP->x, rotP->y, rotP->z);
    for (i = 0; i < num; i++) {
        posTemp.x = posP->x;
        posTemp.y = posP->y;
        posTemp.z = posP->z;
        angle = (int)((360.0f / (float)num) * (float)i);
        sinAngle = MBSinDeg((float)angle);
        velTemp.x = 0.032f * (100.0f * sinAngle)
            * (0.9f + (0.1f * MBCapsuleEffRandF()));
        velTemp.y = 0.0f;
        cosAngle = MBCosDeg((float)angle);
        velTemp.z = 0.032f * (100.0f * cosAngle)
            * (0.9f + (0.1f * MBCapsuleEffRandF()));
        PSMTXMultVec(mtx, &velTemp, &velTemp);
        colorBase = 63.0f * MBCapsuleEffRandF();
        colorTemp.r = colorBase + 192;
        colorTemp.g = colorBase + 192;
        colorTemp.b = colorBase + 192;
        colorTemp.a = 127.0f + (63.0f * MBCapsuleEffRandF());
        MBCapsuleExplodeEffAdd(obj, posTemp, velTemp,
            100.0 * (0.9f + 0.2 * MBCapsuleEffRandF()),
            0.5f * (-0.5f + MBCapsuleEffRandF()), 0.33f, colorTemp);
    }
}

/* Capsule movement creates this object before the player starts moving. */
OMOBJ *MBCapsuleBoostEffCreate(void)
{
    CAPEFFBOOSTWORK *workP;
    OMOBJ *obj;
    HU3D_MODEL *modelP;
    ANIMDATA *animP;
    void *workData;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    int objIdx;
    int modelId;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleBoostEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleBoostEffObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleBoostEffUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP,
        sizeof(CAPEFFBOOSTWORK), 0x10000000);
    obj->data = workData;
    workP = workData;
    memset(workP, 0, sizeof(CAPEFFBOOSTWORK));
    animP = CapsuleBoostEffAnim;
    workP->animP = animP;
    workP->modelId = modelId = CapsuleEffCreate(animP, 256);
    Hu3DModelLayerSet(workP->modelId, 5);
    workP->particleCount = 0;
    workP->objIdx = objIdx;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->renderBlendMode = 0;
    particleP->renderFlags = 2;
    return obj;
}

/* The object manager advances the boost trail and fades particles each frame. */
void MBCapsuleBoostEffUpdate(OMOBJ *obj)
{
    CAPEFFBOOSTWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    CAPEFFBOOSTPARTICLEWORK *particleWorkP;
    float timeRatio;
    float alpha;

    workP = obj->data;
    if (MBKillCheck() || capsuleBoostEffObj[workP->objIdx] == (OMOBJ *)-1) {
        Hu3DModelKill(workP->modelId);
        workP->modelId = -1;
        HuSprAnimKill(workP->animP);
        workP->animP = NULL;
        capsuleBoostEffObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (workP->particleCount <= 0) {
        Hu3DModelAttrSet(workP->modelId, 1);
        return;
    }
    Hu3DModelAttrReset(workP->modelId, 1);
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    for (i = 0; i < particleP->num; i++, particleWorkP++) {
        if (particleWorkP->mode == 0) {
            continue;
        }
        PSVECAdd(&particleWorkP->pos, &particleWorkP->vel,
            &particleWorkP->pos);
        particleWorkP->angle += particleWorkP->angleStep;
        if (particleWorkP->angle >= 360.0f) {
            particleWorkP->angle -= 360.0f;
        }
        timeRatio = (float)particleWorkP->time / (float)particleWorkP->timeTotal;
        particleWorkP->time--;
        alpha = MBSinDeg(90.0f * timeRatio);
        particleWorkP->color.a = particleWorkP->alpha * alpha;
        if (particleWorkP->time < 0) {
            particleWorkP->mode = 0;
            particleWorkP->active = 0.0f;
            workP->particleCount--;
        }
    }
}

/* Capsule movement cleanup marks its boost trail for removal on the next update. */
void MBCapsuleBoostEffKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleBoostEffObj[i] == obj) {
            break;
        }
    }
    capsuleBoostEffObj[i] = (OMOBJ *)-1;
}

/* Capsule event scripts use this count to check whether boost particles remain. */
int MBCapsuleBoostEffTimeGet(OMOBJ *obj)
{
    int i;
    CAPEFFBOOSTWORK *workP;

    for (i = 0; i < 8; i++) {
        if (capsuleBoostEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    return workP->particleCount;
}

/* Capsule movement selects the blend mode before adding boost trail particles. */
void MBCapsuleBoostEffBlendModeSet(OMOBJ *obj, int blendMode)
{
    int i;
    CAPEFFBOOSTWORK *workP;
    CAPEFFBOOSTPARTWORK *particleP;
    HU3D_MODEL *modelP;

    for (i = 0; i < 8; i++) {
        if (capsuleBoostEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->blendMode = blendMode;
}

/* Capsule movement adds a trail particle at pos with its velocity and lifetime. */
int MBCapsuleBoostEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel, float active,
    float angleStep, int time, GXColor *color)
{
    CAPEFFBOOSTWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    CAPEFFBOOSTPARTICLEWORK *particleWorkP;

    for (i = 0; i < 8; i++) {
        if (capsuleBoostEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    i = 0;
    while (i < particleP->num) {
        if (particleWorkP->mode == 0) {
            break;
        }
        i++;
        particleWorkP++;
    }
    if (i >= particleP->num) {
        return -1;
    }
    particleWorkP->mode = 1;
    particleWorkP->time = particleWorkP->timeTotal = time;
    particleWorkP->vel.x = vel->x;
    particleWorkP->vel.y = vel->y;
    particleWorkP->vel.z = vel->z;
    particleWorkP->alpha = color->a;
    particleWorkP->angleStep = angleStep;
    particleWorkP->active = active;
    particleWorkP->angle = 360.0f *
        MBCapsuleEffRandF();
    particleWorkP->pos.x = pos->x;
    particleWorkP->pos.y = pos->y;
    particleWorkP->pos.z = pos->z;
    particleWorkP->color = *color;
    particleWorkP->pat = 0;
    workP->particleCount++;
    return i;
}

/* Throwman creates this effect before dropping onto the activating player. */
OMOBJ *MBCapsuleSnowEffCreate(void)
{
    CAPEFFSNOWWORK *workP;
    OMOBJ *obj;
    HU3D_MODEL *modelP;
    ANIMDATA *animP;
    void *workData;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    int objIdx;
    int modelId;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleSnowEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleSnowEffObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleSnowEffUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP,
        sizeof(CAPEFFSNOWWORK), 0x10000000);
    obj->data = workData;
    workP = workData;
    memset(workP, 0, sizeof(CAPEFFSNOWWORK));
    animP = HuSprAnimRead(HuDataReadNum(
        CAPEVENT_DATA_BOOST_EFFECT, 0x10000000));
    workP->animP = animP;
    workP->modelId = modelId = CapsuleEffCreate(animP, 128);
    Hu3DModelLayerSet(workP->modelId, 5);
    workP->num = 0;
    workP->objIdx = objIdx;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->renderBlendMode = 0;
    particleP->renderFlags = 2;
    return obj;
}

/* The object manager moves active snow particles and fades them each frame. */
void MBCapsuleSnowEffUpdate(OMOBJ *obj)
{
    CAPEFFSNOWWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    CAPEFFSNOWPARTWORK *particleWorkP;
    float angle;
    float sinAngle;
    float sinValue;

    workP = obj->data;
    if (MBKillCheck() || capsuleSnowEffObj[workP->objIdx] == (OMOBJ *)-1) {
        Hu3DModelKill(workP->modelId);
        workP->modelId = -1;
        HuSprAnimKill(workP->animP);
        workP->animP = NULL;
        capsuleSnowEffObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (workP->num <= 0) {
        Hu3DModelAttrSet(workP->modelId, 1);
        return;
    }
    Hu3DModelAttrReset(workP->modelId, 1);
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    for (i = 0; i < particleP->num; i++, particleWorkP++) {
        if (particleWorkP->mode == 0) {
            continue;
        }
        if (++particleWorkP->angle > 360) {
            particleWorkP->angle -= 360;
        }
        angle = 2.0f * (float)particleWorkP->angle;
        sinAngle = MBSinDeg(angle);
        sinValue = sinAngle;
        particleWorkP->pos.x += particleWorkP->xAmplitude * sinValue;
        particleWorkP->pos.y += particleWorkP->yVelocity;
        particleWorkP->time -= particleWorkP->timeStep;
        particleWorkP->color.a = 255.0f * particleWorkP->time;
        if (particleWorkP->time < 0.0f) {
            particleWorkP->mode = 0;
            particleWorkP->active = 0.0f;
        }
    }
}

/* Throwman cleanup marks its snow effect for removal on the next update. */
void MBCapsuleSnowEffKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleSnowEffObj[i] == obj) {
            break;
        }
    }
    capsuleSnowEffObj[i] = (OMOBJ *)-1;
}

/* Returns the snow effect's accumulated successful particle additions; expired particles do
 * not reduce this counter. */
int MBCapsuleSnowEffDispGet(OMOBJ *obj)
{
    int i;
    CAPEFFDISPWORK *workP;

    for (i = 0; i < 8; i++) {
        if (capsuleSnowEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    return workP->particleCount;
}

/* Throwman adds a snow particle at pos with the requested lifetime in frames. */
int MBCapsuleSnowEffAdd(OMOBJ *obj, HuVecF *pos, int time)
{
    CAPEFFSNOWWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    CAPEFFSNOWPARTWORK *particleWorkP;

    for (i = 0; i < 8; i++) {
        if (capsuleSnowEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    i = 0;
    while (i < particleP->num) {
        if (particleWorkP->mode == 0) {
            break;
        }
        i++;
        particleWorkP++;
    }
    if (i >= particleP->num) {
        return -1;
    }
    particleWorkP->mode = 1;
    particleWorkP->pos = *pos;
    particleWorkP->xAmplitude = 0.5f * (1.5f + (0.2f *
        MBCapsuleEffRandF()));
    particleWorkP->_unk10 = 1.5f + (0.2f *
        MBCapsuleEffRandF());
    particleWorkP->yVelocity = 2.0f * -(1.5f + (0.2f *
        MBCapsuleEffRandF()));
    particleWorkP->time = 1.0f;
    particleWorkP->timeStep = 1.0f / (float)time;
    particleWorkP->angle = MBRandMod(360);
    particleWorkP->active = (50.0f * 0.3f) * (1.0f + (0.25f *
        MBCapsuleEffRandF()));
    particleWorkP->color.r = particleWorkP->color.g = particleWorkP->color.b =
        particleWorkP->color.a = 255;
    workP->num++;
    return i;
}

/* Capsule events create this glow-particle object before adding its effects. */
OMOBJ *MBCapsuleGlowEffCreate(void)
{
    CAPEFFGLOWWORK *workP;
    OMOBJ *obj;
    HU3D_MODEL *modelP;
    ANIMDATA *animP;
    void *workData;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    int objIdx;
    int modelId;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleGlowEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleGlowEffObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleGlowEffUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP,
        sizeof(CAPEFFGLOWWORK), 0x10000000);
    obj->data = workData;
    workP = workData;
    memset(workP, 0, sizeof(CAPEFFGLOWWORK));
    animP = HuSprAnimRead(HuDataReadNum(
        DATANUM(0xf0000, 45), 0x10000000));
    workP->animP = animP;
    workP->modelId = modelId = CapsuleEffCreate(animP, 512);
    Hu3DModelLayerSet(workP->modelId, 5);
    workP->num = 0;
    workP->objIdx = objIdx;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->renderBlendMode = 1;
    particleP->renderFlags = 2;
    return obj;
}

/* Fire-themed capsule effects create this variant with the fire animation. */
OMOBJ *MBCapsuleGlowFireEffCreate(void)
{
    CAPEFFGLOWWORK *workP;
    OMOBJ *obj;
    HU3D_MODEL *modelP;
    ANIMDATA *animP;
    void *workData;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    int objIdx;
    int modelId;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleGlowEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleGlowEffObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleGlowEffUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP,
        sizeof(CAPEFFGLOWWORK), 0x10000000);
    obj->data = workData;
    workP = workData;
    memset(workP, 0, sizeof(CAPEFFGLOWWORK));
    animP = HuSprAnimRead(HuDataReadNum(
        CAPEVENT_DATA_BOOST_EFFECT, 0x10000000));
    workP->animP = animP;
    workP->modelId = modelId = CapsuleEffCreate(animP, 512);
    Hu3DModelLayerSet(workP->modelId, 5);
    workP->num = 0;
    workP->objIdx = objIdx;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->renderBlendMode = 1;
    particleP->renderFlags = 2;
    return obj;
}

/* Creates the second glow effect object, which also builds its vertex buffers up front. */
OMOBJ *MBCapsuleGlowEffCreate2(void)
{
    CAPEFFGLOWWORK *workP;
    OMOBJ *obj;
    HU3D_MODEL *modelP;
    ANIMDATA *animP;
    void *workData;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    int objIdx;
    int modelId;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleGlowEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleGlowEffObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleGlowEffUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP,
        sizeof(CAPEFFGLOWWORK), 0x10000000);
    obj->data = workData;
    workP = workData;
    memset(workP, 0, sizeof(CAPEFFGLOWWORK));
    animP = HuSprAnimRead(HuDataReadNum(
        DATANUM(0xf0000, 45), 0x10000000));
    workP->animP = animP;
    workP->modelId = modelId = CapsuleEffCreate(animP, 512);
    Hu3DModelLayerSet(workP->modelId, 5);
    workP->num = 0;
    workP->objIdx = objIdx;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->renderBlendMode = 1;
    particleP->renderFlags = 2;
    CapsuleEffVertexCreate(workP->modelId);
    return obj;
}

/* The object manager advances glow particles, applies their motion modes, and retires expired
 * ones. */
void MBCapsuleGlowEffUpdate(OMOBJ *obj)
{
    CAPEFFGLOWWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    CAPEFFGLOWPARTICLEWORK *particleWorkP;
    float phaseRatio;
    float fadeFactor;
    float oneMinus;
    float fadeCos;
    float fadeSin;
    float waveSin;
    float altWaveSin;

    workP = obj->data;
    if (MBKillCheck() || capsuleGlowEffObj[workP->objIdx] == (OMOBJ *)-1) {
        Hu3DModelKill(workP->modelId);
        workP->modelId = -1;
        HuSprAnimKill(workP->animP);
        workP->animP = NULL;
        capsuleGlowEffObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (workP->num <= 0) {
        Hu3DModelAttrSet(workP->modelId, (1 << 0));
        return;
    }
    Hu3DModelAttrReset(workP->modelId, (1 << 0));
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    particleP->_unk21[3] = 0;
    for (i = 0; i < particleP->num; i++, particleWorkP++) {
        if (particleWorkP->mode == 0) {
            continue;
        }
        particleWorkP->pos.x += particleWorkP->vel.x;
        particleWorkP->pos.y += particleWorkP->vel.y;
        particleWorkP->pos.z += particleWorkP->vel.z;
        if (particleWorkP->gravity) {
            particleWorkP->vel.y -= particleWorkP->gravity;
        }
        switch (particleWorkP->glowMode) {
            case 0:
                particleWorkP->active = particleWorkP->scale * particleWorkP->time;
                break;

            case 1:
                phaseRatio = (float)particleWorkP->phase / 100.0f;
                oneMinus = 1.0f - phaseRatio;
                if (particleWorkP->time > phaseRatio) {
                    fadeFactor = (1.0f / oneMinus) *
                        (particleWorkP->time - phaseRatio);
                    fadeCos = MBCosDeg(90.0f * fadeFactor);
                    particleWorkP->active = particleWorkP->scale * fadeCos;
                } else {
                    fadeFactor = particleWorkP->time * (1.0f / phaseRatio);
                    fadeSin = MBSinDeg(90.0f * fadeFactor);
                    particleWorkP->active = particleWorkP->scale * fadeSin;
                }
                break;

            case 2:
                phaseRatio = (float)++particleWorkP->cycle
                    / (float)particleWorkP->phase;
                oneMinus = 360.0f * phaseRatio;
                waveSin = MBSinDeg(oneMinus);
                particleWorkP->pos.x += 10.0f *
                    (particleWorkP->time * waveSin);
                break;

            case 3:
                phaseRatio = (float)++particleWorkP->cycle
                    / (float)particleWorkP->phase;
                oneMinus = 180.0f + (360.0f * phaseRatio);
                altWaveSin = MBSinDeg(oneMinus);
                particleWorkP->pos.x += 10.0f *
                    (particleWorkP->time * altWaveSin);
                break;
        }
        particleWorkP->time -= particleWorkP->timeStep;
        particleWorkP->angle += particleWorkP->rotStep;
        if (particleWorkP->time <= 0.0f) {
            particleWorkP->mode = 0;
            particleWorkP->pat = 0;
            particleWorkP->glowMode = 0;
            particleWorkP->active = 0.0f;
            workP->num--;
        }
    }
}

/* Capsule event cleanup marks this glow-particle object for removal next update. */
void MBCapsuleGlowEffKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleGlowEffObj[i] == obj) {
            break;
        }
    }
    capsuleGlowEffObj[i] = (OMOBJ *)-1;
}

/* Returns the number of active glow particles so capsule events can wait for them to finish. */
int MBCapsuleGlowEffDispGet(OMOBJ *obj)
{
    int i;
    CAPEFFDISPWORK *workP;

    for (i = 0; i < 8; i++) {
        if (capsuleGlowEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    return workP->particleCount;
}

/* Capsule event code selects the glow model's render blend mode. */
void MBCapsuleGlowEffPatSet(OMOBJ *obj, int renderBlendMode)
{
    int i;
    CAPEFFBOOSTWORK *workP;
    CAPEFFGLOWPARTWORK *particleP;
    HU3D_MODEL *modelP;

    for (i = 0; i < 8; i++) {
        if (capsuleGlowEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->renderBlendMode = renderBlendMode;
}

/* Capsule event code sets the glow render hook's display-counter control bits. */
void MBCapsuleGlowEffBlendModeSet(OMOBJ *obj, int counterFlags)
{
    int i;
    CAPEFFBOOSTWORK *workP;
    CAPEFFGLOWPARTWORK *particleP;
    HU3D_MODEL *modelP;

    for (i = 0; i < 8; i++) {
        if (capsuleGlowEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->counterFlags = counterFlags;
}


/* Replaces the glow sprite animation, keeping a single-cell grid. */
void MBCapsuleGlowEffAnimSet(OMOBJ *obj, int dataNum)
{
    MBCapsuleGlowEffAnimSet2(obj, dataNum, 1, 1);
}

/* Replaces the glow sprite animation and splits it into an xNum by yNum cell grid. */
void MBCapsuleGlowEffAnimSet2(OMOBJ *obj, int dataNum, int xNum, int yNum)
{
    int i;
    CAPEFFBOOSTWORK *workP;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    HU3D_MODEL *modelP;

    for (i = 0; i < 8; i++) {
        if (capsuleGlowEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    HuSprAnimKill(workP->animP);
    workP->animP = particleP->animP = HuSprAnimRead(HuDataReadNum(dataNum, 0x10000000));
    if (xNum > 1 || yNum > 1) {
        CapsuleEffGridSet(workP->modelId, xNum, yNum, 0);
        if (particleP->renderFlags & 2) {
            particleP->renderFlags &= ~0x22;
        }
    }
}

/* Adds a glow particle to the first inactive slot, using rotation-step followed by gravity
 * inputs. */
int MBCapsuleGlowEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel, int time, float scale,
    float angleStep, float gravityStep, GXColor *color)
{
    CAPEFFGLOWWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    CAPEFFGLOWPARTICLEWORK *particleWorkP;

    for (i = 0; i < 8; i++) {
        if (capsuleGlowEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    i = 0;
    while (i < particleP->num) {
        if (particleWorkP->mode == 0) {
            break;
        }
        i++;
        particleWorkP++;
    }
    if (i >= particleP->num) {
        return -1;
    }
    particleWorkP->mode = 1;
    particleWorkP->glowMode = particleWorkP->phase = 0;
    particleWorkP->pos.x = pos->x;
    particleWorkP->pos.y = pos->y;
    particleWorkP->pos.z = pos->z;
    particleWorkP->vel.x = vel->x;
    particleWorkP->vel.y = vel->y;
    particleWorkP->vel.z = vel->z;
    particleWorkP->scale = scale;
    particleWorkP->time = 1.0f;
    if (time > 1) {
        particleWorkP->timeStep = 1.0f / (float)time;
    } else {
        particleWorkP->timeStep = 1.0f;
    }
    particleWorkP->gravity = gravityStep;
    particleWorkP->rotStep = angleStep;
    particleWorkP->active = scale;
    particleWorkP->color = *color;
    particleWorkP->angle = 360.0f *
        MBCapsuleEffRandF();
    particleWorkP->pat = 0;
    particleWorkP->glowMode = 0;
    particleWorkP->color2 = particleWorkP->color;
    workP->num++;
    return i;
}

/* Sets the secondary color of one glow particle. */
void MBCapsuleGlowEffColorSet(OMOBJ *obj, int index, GXColor *color)
{
    int i;
    CAPEFFGLOWWORK *workP;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    CAPEFFGLOWPARTICLEWORK *particleWorkP;
    HU3D_MODEL *modelP;

    for (i = 0; i < 8; i++) {
        if (capsuleGlowEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = &particleP->data[index];
    particleWorkP->color2 = *color;
}

/* Sets the sprite cell of one glow particle; a negative cell picks a random one. */
void MBCapsuleGlowEffSzeSet(OMOBJ *obj, int index, int pat)
{
    CAPEFFPARTICLESYSTEMWORK *particleP;
    CAPEFFGLOWPARTICLEWORK *particleWorkP;
    int i;
    CAPEFFGLOWWORK *workP;
    HU3D_MODEL *modelP;

    for (i = 0; i < 8; i++) {
        if (capsuleGlowEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = &particleP->data[index];
    if (pat >= 0) {
        particleWorkP->pat = pat;
    } else {
        particleWorkP->pat = MBRandMod(particleP->gridNum);
    }
}
int MBCapsuleKinokoGlowEffAdd(OMOBJ *obj, HuVecF *posP, int time, float scale,
    float xRange, float yRange, float zRange, int type, GXColor *colorP)
{
    HuVecF posTemp;
    HuVecF velTemp;
    HuVecF pos;
    HuVecF vel;
    GXColor colorTemp;
    GXColor color;
    GXColor *colorLocalP;
    HuVecF *velLocalP;
    HuVecF *posLocalP;
    float angleStep;
    float gravityStep;
    float randF;
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleGlowEffObj[i] == NULL) {
            break;
        }
    }
    posTemp.x = posP->x + (xRange * (-0.5f
        + MBCapsuleEffRandF()));
    posTemp.y = posP->y + (yRange * (-0.5f
        + MBCapsuleEffRandF()));
    posTemp.z = posP->z + (zRange
        * MBCapsuleEffRandF());
    velTemp.x = 0.0f;
    velTemp.z = 0.0f;
    switch (type) {
        case 1:
            velTemp.y = -1.0f * (1.0f + (0.2f
                * MBCapsuleEffRandF()));
            angleStep = 0.0f;
            gravityStep = 0.0f;
            if (MBRandMod(CAPEVENT_EFFECT_RANDOM_RANGE) & 1) {
                angleStep *= -1.0f;
            }
            break;

        case 2:
            velTemp.y = 1.0f + (0.2f
                * MBCapsuleEffRandF());
            angleStep = 0.05f + (0.02f
                * MBCapsuleEffRandF());
            gravityStep = 0.0f;
            if (MBRandMod(CAPEVENT_EFFECT_RANDOM_RANGE) & 1) {
                angleStep *= -1.0f;
            }
            break;

        case 3:
            velTemp.y = 0.0f;
            angleStep = 0.05f + (0.02f
                * MBCapsuleEffRandF());
            gravityStep = 9.8 / 120.0;
            if (MBRandMod(CAPEVENT_EFFECT_RANDOM_RANGE) & 1) {
                angleStep *= -1.0f;
            }
            break;

        default:
            velTemp.y = 0.0f;
            angleStep = 0.0f;
            gravityStep = 0.0f;
            break;
    }
    if (colorP != NULL) {
        colorTemp = *colorP;
    } else {
        randF = MBCapsuleEffRandF();
        colorTemp.r = 192.0f + (63.0f * randF);
        colorTemp.g = 192.0f + (63.0f * randF);
        colorTemp.b = 192.0f + (63.0f * randF);
        colorTemp.a = 192.0f + (63.0f *
            MBCapsuleEffRandF());
    }
    color = colorTemp;
    colorLocalP = &color;
    vel = velTemp;
    velLocalP = &vel;
    pos = posTemp;
    posLocalP = &pos;
    return MBCapsuleGlowEffAdd(obj, posLocalP, velLocalP, time, scale, angleStep,
        gravityStep, colorLocalP);
}

/* Capsule glow bursts add a particle using a random palette color and randomized alpha,
 * with position offsets and vertical motion selected by the supplied ranges and type. */
void MBCapsuleKinokoGlowEffAdd2(OMOBJ *obj, HuVecF *posP, int time,
    float scale, float xRange, float yRange, float zRange, int type)
{
    GXColor color;
    HuVecF pos;
    HuVecF *posLocalP;

    color = ev_CapsuleRandomColorTbl[MBRandMod(7)];
    color.a = 192.0f + (63.0f * MBCapsuleEffRandF());
    pos = *posP;
    posLocalP = &pos;
    MBCapsuleKinokoGlowEffAdd(obj, posLocalP, time, scale, xRange, yRange,
        zRange, type, &color);
}

/* Capsule event code stores per-particle setup values and clears the third extra field. */
int MBCapsuleKinokoGlowEffTimeSet(OMOBJ *obj, int index, int motionMode, int phase)
{
    int i;
    CAPEFFBOOSTWORK *workP;
    HU3D_MODEL *modelP;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    CAPEFFGLOWPARTICLEWORK *particleWorkP;

    for (i = 0; i < 8; i++) {
        if (capsuleGlowEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    if (index < 0 || index >= particleP->num) {
        return FALSE;
    }
    particleWorkP = &particleP->data[index];
    particleWorkP->glowMode = motionMode;
    particleWorkP->phase = phase;
    particleWorkP->cycle = 0;
    particleWorkP->active = 0.0001f;
    return TRUE;
}

/* Capsule event code emits a ring of yellow particles from the supplied position and
 * orientation. */
void MBCapsuleCoinGlowEffAdd(OMOBJ *obj, HuVecF *posP, HuVecF *rotP)
{
    Mtx mtx;
    HuVecF velTemp;
    HuVecF pos;
    HuVecF vel;
    GXColor colorTemp;
    GXColor color;
    int i;
    GXColor *colorP;
    HuVecF *velP;
    HuVecF *posLocalP;
    float angle;
    float direction;
    float scale;
    float sinAngle;
    float cosDirection;
    float sinDirection;
    float cosAngle;
    float cosDirection2;
    float particleScale;

    if (rotP != NULL) {
        mtxRot(mtx, rotP->x, rotP->y, rotP->z);
    } else {
        PSMTXIdentity(mtx);
    }
    for (i = 0; i < 16; i++) {
        angle = (45.0f * (float)i) + (10.0f * (-0.5f +
            MBCapsuleEffRandF()));
        if (i & 1) {
            direction = 10.0f *
                MBCapsuleEffRandF();
        } else {
            direction = -10.0f *
                MBCapsuleEffRandF();
        }
        scale = 5.0f * (0.5f +
            MBCapsuleEffRandF());
        sinAngle = MBSinDeg(angle);
        cosDirection = MBCosDeg(direction);
        velTemp.x = scale * (cosDirection * sinAngle);
        sinDirection = MBSinDeg(direction);
        velTemp.y = scale * sinDirection;
        cosAngle = MBCosDeg(angle);
        cosDirection2 = MBCosDeg(direction);
        velTemp.z = scale * (cosDirection2 * cosAngle);
        PSMTXMultVec(mtx, &velTemp, &velTemp);
        colorTemp.r = 192.0f + 64.0f * MBCapsuleEffRandF();
        colorTemp.g = 192.0f + 64.0f * MBCapsuleEffRandF();
        colorTemp.b = 96.0f * MBCapsuleEffRandF();
        colorTemp.a = 64.0f + 64.0f * MBCapsuleEffRandF();
        color.r = colorTemp.r;
        color.g = colorTemp.g;
        color.b = colorTemp.b;
        color.a = colorTemp.a;
        colorP = &color;
        vel = velTemp;
        velP = &vel;
        pos = *posP;
        posLocalP = &pos;
        particleScale = 60.0f * (0.5f + (0.25f *
            MBCapsuleEffRandF()));
        MBCapsuleGlowEffAdd(obj, posLocalP, velP,
            (int)(100.0f * (0.5f + (0.3f *
                MBCapsuleEffRandF()))),
                particleScale, 0.0f, CAPEVENT_GRAVITY / 120.0f, colorP);
    }
}

/* Adds a burst of random-colored glow particles for the Bomhei capsule. */
void MBCapsuleBomheiGlowEffAdd(OMOBJ *obj, HuVecF *posP, HuVecF *rotP)
{
    Mtx mtx;
    HuVecF velTemp;
    HuVecF pos;
    HuVecF vel;
    GXColor colorTemp;
    GXColor color;
    int i;
    GXColor *colorP;
    HuVecF *velP;
    HuVecF *posLocalP;
    float angle;
    float direction;
    float scale;
    float sinAngle;
    float cosDirection;
    float sinDirection;
    float cosAngle;
    float cosDirection2;
    float particleScale;

    if (rotP != NULL) {
        mtxRot(mtx, rotP->x, rotP->y, rotP->z);
    } else {
        PSMTXIdentity(mtx);
    }
    for (i = 0; i < 32; i++) {
        angle = (45.0f * (float)i) + (10.0f * (-0.5f +
            MBCapsuleEffRandF()));
        if (i & 1) {
            direction = 10.0f *
                MBCapsuleEffRandF();
        } else {
            direction = -10.0f *
                MBCapsuleEffRandF();
        }
        scale = 5.0f * (0.5f +
            MBCapsuleEffRandF());
        sinAngle = MBSinDeg(angle);
        cosDirection = MBCosDeg(direction);
        velTemp.x = scale * (cosDirection * sinAngle);
        sinDirection = MBSinDeg(direction);
        velTemp.y = scale * sinDirection;
        cosAngle = MBCosDeg(angle);
        cosDirection2 = MBCosDeg(direction);
        velTemp.z = scale * (cosDirection2 * cosAngle);
        PSMTXMultVec(mtx, &velTemp, &velTemp);
        MBCapsuleEffColorSet(&colorTemp, MBRandMod(0x8000));
        colorTemp.a = 64.0f * MBCapsuleEffRandF() + 64.0f;
        color.r = colorTemp.r;
        color.g = colorTemp.g;
        color.b = colorTemp.b;
        color.a = colorTemp.a;
        colorP = &color;
        vel = velTemp;
        velP = &vel;
        pos = *posP;
        posLocalP = &pos;
        particleScale = 60.0f * (0.5f + (0.25f *
            MBCapsuleEffRandF()));
        MBCapsuleGlowEffAdd(obj, posLocalP, velP,
            (int)(100.0f * (0.5f + (0.3f *
                MBCapsuleEffRandF()))),
                particleScale, 0.0f, CAPEVENT_GRAVITY / 120.0f, colorP);
    }
}

/* Creates the fire effect object; it starts hidden until particles are added. */
OMOBJ *MBCapsuleFireEffCreate(void)
{
    CAPEFFFIREWORK *workP;
    OMOBJ *obj;
    HU3D_MODEL *modelP;
    ANIMDATA *animP;
    void *workData;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    int objIdx;
    int modelId;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleFireEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleFireEffObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleFireEffUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP,
        sizeof(CAPEFFFIREWORK), 0x10000000);
    obj->data = workData;
    workP = workData;
    memset(workP, 0, sizeof(CAPEFFFIREWORK));
    animP = HuSprAnimRead(HuDataReadNum(
        DATANUM(0xf0000, 57), 0x10000000));
    workP->animP = animP;
    workP->modelId = modelId = CapsuleEffCreate(animP, 256);
    Hu3DModelLayerSet(workP->modelId, 5);
    Hu3DModelAttrSet(workP->modelId, 1);
    workP->num = 0;
    workP->objIdx = objIdx;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->renderBlendMode = 0;
    particleP->renderFlags = 2;
    CapsuleEffVertexCreate(workP->modelId);
    return obj;
}

/* Advances fire particles once per object-manager update and releases the effect on shutdown. */
void MBCapsuleFireEffUpdate(OMOBJ *obj)
{
    CAPEFFFIREWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    CAPEFFFIREPARTICLEWORK *particleWorkP;

    workP = obj->data;
    if (MBKillCheck() || capsuleFireEffObj[workP->objIdx] == (OMOBJ *)-1) {
        Hu3DModelKill(workP->modelId);
        workP->modelId = -1;
        HuSprAnimKill(workP->animP);
        workP->animP = NULL;
        capsuleFireEffObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (workP->num <= 0) {
        Hu3DModelAttrSet(workP->modelId, 1);
        return;
    }
    Hu3DModelAttrReset(workP->modelId, 1);
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    for (i = 0; i < particleP->num; i++, particleWorkP++) {
        if (particleWorkP->mode == 0) {
            continue;
        }
        PSVECAdd(&particleWorkP->pos, &particleWorkP->vel,
            &particleWorkP->pos);
        if (particleWorkP->gravity) {
            particleWorkP->vel.y -= particleWorkP->gravity;
        }
        particleWorkP->time -= particleWorkP->timeStep;
        particleWorkP->color.a = particleWorkP->alpha * particleWorkP->time;
        particleWorkP->angle += particleWorkP->angleStep;
        if (particleWorkP->type == 0) {
            particleWorkP->color2.a = 127.0f * particleWorkP->time
                * particleWorkP->time;
        } else {
            particleWorkP->color2.a = 127.0f * particleWorkP->time;
        }
        if (particleWorkP->time <= 0.0f) {
            particleWorkP->mode = 0;
            particleWorkP->pat = 0;
            particleWorkP->type = 0;
            particleWorkP->active = 0.0f;
            workP->num--;
        }
    }
}

/* Marks a fire effect for release by its next object-manager update. */
void MBCapsuleFireEffKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleFireEffObj[i] == obj) {
            break;
        }
    }
    capsuleFireEffObj[i] = (OMOBJ *)-1;
}

/* Returns the number of active fire particles so capsule events can wait for the effect to
 * finish. */
int MBCapsuleFireEffDispGet(OMOBJ *obj)
{
    int i;
    CAPEFFDISPWORK *workP;

    for (i = 0; i < 8; i++) {
        if (capsuleFireEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    return workP->particleCount;
}

/* Adds one fire particle in the first inactive slot; type 0 is orange-red, type 1 is yellow. */
int MBCapsuleFireEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel, int time,
    float active, float angleStep, float gravity, int type)
{
    CAPEFFFIREWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    CAPEFFFIREPARTICLEWORK *particleWorkP;
    s16 rand0;
    s16 rand1;
    s16 rand2;
    s16 rand3;
    s16 rand4;
    s16 rand5;
    s16 rand6;
    s16 rand7;
    s16 rand8;
    s16 rand9;
    s16 rand10;
    float randF0;
    float randF1;
    float randF2;
    float randF3;
    float randF4;
    float randF5;
    float randF6;
    float randF7;
    float randF8;
    float randF9;
    float randF10;

    for (i = 0; i < 8; i++) {
        if (capsuleFireEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    i = 0;
    while (i < particleP->num) {
        if (particleWorkP->mode == 0) {
            break;
        }
        i++;
        particleWorkP++;
    }
    if (i >= particleP->num) {
        return -1;
    }
    particleWorkP->mode = 1;
    particleWorkP->type = type;
    particleWorkP->_unk04 = 0;
    particleWorkP->pos.x = pos->x;
    particleWorkP->pos.y = pos->y;
    particleWorkP->pos.z = pos->z;
    particleWorkP->vel.x = vel->x;
    particleWorkP->vel.y = vel->y;
    particleWorkP->vel.z = vel->z;
    particleWorkP->alpha = 255.0f;
    particleWorkP->time = 1.0f;
    if (time > 1) {
        particleWorkP->timeStep = 1.0f / (float)time;
    } else {
        particleWorkP->timeStep = 1.0f;
    }
    particleWorkP->gravity = gravity;
    particleWorkP->angleStep = angleStep;
    switch (type) {
        case 0:
            FIRE_RAND_S16(rand0);
            randF0 = (1.0f / 32767.0f) * rand0;
            particleWorkP->color.r = 130.0f + (64.0f * randF0);
            FIRE_RAND_S16(rand1);
            randF1 = (1.0f / 32767.0f) * rand1;
            particleWorkP->color.g = 90.0f + (64.0f * randF1);
            FIRE_RAND_S16(rand2);
            randF2 = (1.0f / 32767.0f) * rand2;
            particleWorkP->color.b = 64.0f + (64.0f * randF2);
            FIRE_RAND_S16(rand3);
            randF3 = (1.0f / 32767.0f) * rand3;
            particleWorkP->color.a = particleWorkP->alpha = 128.0f + (64.0f * randF3);
            break;
        case 1:
            FIRE_RAND_S16(rand4);
            randF4 = (1.0f / 32767.0f) * rand4;
            particleWorkP->color.r = 192.0f + (64.0f * randF4);
            FIRE_RAND_S16(rand5);
            randF5 = (1.0f / 32767.0f) * rand5;
            particleWorkP->color.g = 127.0f + (64.0f * randF5);
            FIRE_RAND_S16(rand6);
            randF6 = (1.0f / 32767.0f) * rand6;
            particleWorkP->color.b = 64.0f + (64.0f * randF6);
            FIRE_RAND_S16(rand7);
            randF7 = (1.0f / 32767.0f) * rand7;
            particleWorkP->color.a = particleWorkP->alpha = 192.0f + (64.0f * randF7);
            break;
    }
    particleWorkP->color2.r = 255;
    FIRE_RAND_S16(rand8);
    randF8 = (1.0f / 32767.0f) * rand8;
    particleWorkP->color2.g = 192.0f + (32.0f * randF8);
    FIRE_RAND_S16(rand9);
    randF9 = (1.0f / 32767.0f) * rand9;
    particleWorkP->color2.b = 128.0f + (32.0f * randF9);
    particleWorkP->color2.a = 128;
    particleWorkP->active = active;
    FIRE_RAND_S16(rand10);
    randF10 = (1.0f / 32767.0f) * rand10;
    particleWorkP->angle = 360.0f * randF10;
    particleWorkP->pat = 0;
    particleWorkP->type = 0;
    workP->num++;
    return i;
}

/* Adds one fire particle scattered randomly around pos. */
void MBCapsuleFireEffAddMulti(OMOBJ *obj, HuVecF *pos, int time, float active,
    float scale, int type)
{
    HuVecF posTemp;
    HuVecF velTemp;
    HuVecF posNew;
    HuVecF vel;
    s16 rand5;
    s16 rand0;
    s16 rand1;
    s16 rand2;
    s16 rand3;
    s16 rand4;
    s16 rand6;
    float randF5;
    float randF0;
    float centered0;
    float randF1;
    float centered1;
    float randF2;
    float centered2;
    float randF3;
    float centered3;
    float randF4;
    float centered4;
    float randF6;
    float centered6;

    FIRE_RAND_S16(rand0);
    randF0 = (1.0f / 32767.0f) * rand0;
    centered0 = randF0 - 0.5f;
    posTemp.x = pos->x + (scale * centered0);
    FIRE_RAND_S16(rand1);
    randF1 = (1.0f / 32767.0f) * rand1;
    centered1 = randF1 - 0.5f;
    posTemp.y = pos->y + (scale * centered1);
    FIRE_RAND_S16(rand2);
    randF2 = (1.0f / 32767.0f) * rand2;
    centered2 = randF2 - 0.5f;
    posTemp.z = pos->z + (scale * centered2);
    FIRE_RAND_S16(rand3);
    randF3 = (1.0f / 32767.0f) * rand3;
    centered3 = randF3 - 0.5f;
    velTemp.x = 0.1f * (100.0f * centered3);
    FIRE_RAND_S16(rand4);
    randF4 = (1.0f / 32767.0f) * rand4;
    centered4 = randF4 - 0.5f;
    velTemp.z = 0.1f * (100.0f * centered4);
    FIRE_RAND_S16(rand5);
    randF5 = (1.0f / 32767.0f) * rand5;
    velTemp.y = 0.1f * (100.0f * (1.0f + (0.5f * randF5)));
    posNew = posTemp;
    vel = velTemp;
    FIRE_RAND_S16(rand6);
    randF6 = (1.0f / 32767.0f) * rand6;
    centered6 = randF6 - 0.5f;
    MBCapsuleFireEffAdd(obj, &posNew, &vel, time, active,
        5.0f * centered6, 0.0f, type);
}

/* CapsuleLandMain creates this ring while the capsule opening effect runs. */
OMOBJ *MBCapsuleRingEffCreate(void)
{
    static int ringFile[] = {CAPEVENT_DATA_RING_PRIMARY, CAPEVENT_DATA_RING_SECONDARY, CAPEVENT_DATA_RING_TERTIARY, CAPEVENT_DATA_RING_PRIMARY, CAPEVENT_DATA_RING_HIT_EFFECT, CAPEVENT_DATA_RING_HIT_EFFECT};
    CAPEFFRINGWORK *workP;
    OMOBJ *obj;
    CAPEFFRINGHITPARTWORK *particleP;
    HU3D_MODEL *modelP;
    int modelId;
    ANIMDATA *animP;
    void *workData;
    int j;
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleRingEffObj[i] == NULL) {
            break;
        }
    }
    obj = capsuleRingEffObj[i] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleRingEffUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP, sizeof(CAPEFFRINGWORK), 0x10000000);
    obj->data = workData;
    workP = workData;
    memset(workP, 0, sizeof(CAPEFFRINGWORK));
    workP->particleCount = 0;
    workP->objIdx = i;
    for (j = 0; j < 3; j++) {
        animP = HuSprAnimRead(
            HuDataReadNum(ringFile[j], 0x10000000));
        workP->animP[j] = animP;
        workP->modelId[j] = modelId = CapsuleEffCreate(animP, 32);
        Hu3DModelLayerSet(modelId, 5);
        workP->particleCount = 0;
        modelP = &Hu3DData[modelId];
        particleP = modelP->hookData;
        particleP->blendMode = 1;
        particleP->dispAttr = CAPEVENT_RING_PARTICLE_DISP_ATTR;
    }
    return obj;
}

/* Trap and throw events create this colored ring for impacts around a player. */
OMOBJ *MBCapsuleRingHitEffCreate(void)
{
    CAPEFFRINGWORK *workP;
    OMOBJ *obj;
    CAPEFFRINGHITPARTWORK *particleP;
    HU3D_MODEL *modelP;
    ANIMDATA *animP;
    int modelId;
    void *workData;
    int i;
    int j;

    for (i = 0; i < 8; i++) {
        if (capsuleRingEffObj[i] == NULL) {
            break;
        }
    }
    obj = capsuleRingEffObj[i] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleRingEffUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP, sizeof(CAPEFFRINGWORK), 0x10000000);
    obj->data = workData;
    workP = workData;
    memset(workP, 0, sizeof(CAPEFFRINGWORK));
    workP->particleCount = 0;
    workP->objIdx = i;
    for (j = 0; j < 3; j++) {
        if (j == 0) {
            workP->animP[j] = animP = CapsuleRingHitEff2Anim;
        } else {
            workP->animP[j] = animP = CapsuleRingHitEff1Anim;
        }
        workP->modelId[j] = modelId = CapsuleEffCreate(animP, 32);
        Hu3DModelLayerSet(modelId, 5);
        workP->particleCount = 0;
        modelP = &Hu3DData[modelId];
        particleP = modelP->hookData;
        particleP->blendMode = 1;
        particleP->dispAttr = CAPEVENT_RING_PARTICLE_DISP_ATTR;
    }
    return obj;
}

/* The object manager advances ring particle fades and frees the effect after kill or exit. */
void MBCapsuleRingEffUpdate(OMOBJ *obj)
{
    CAPEFFRINGWORK *workP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleSystemP;
    CAPEFFRINGPARTICLEWORK *particleP;
    HU3D_MODEL *modelP;
    float weight;
    float easedIn;
    float easedOut;
    int i;
    int j;

    workP = obj->data;
    if (MBKillCheck()
        || capsuleRingEffObj[workP->objIdx] == (OMOBJ *)-1) {
        for (i = 0; i < 3; i++) {
            Hu3DModelKill(workP->modelId[i]);
            workP->modelId[i] = -1;
        }
        for (i = 0; i < 3; i++) {
            HuSprAnimKill(workP->animP[i]);
            workP->animP[i] = NULL;
        }
        capsuleRingEffObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    for (i = 0; i < 3; i++) {
        if (workP->particleCount <= 0) {
            Hu3DModelAttrSet(workP->modelId[i], 1);
        } else {
            Hu3DModelAttrReset(workP->modelId[i], 1);
            modelP = &Hu3DData[workP->modelId[i]];
            particleSystemP = modelP->hookData;
            particleP = particleSystemP->data;
            particleSystemP->_unk21[3] = 0;
            for (j = 0; j < particleSystemP->num; j++, particleP++) {
                if (particleP->mode == 0) {
                    continue;
                }
                switch (particleP->_unk00) {
                case 0:
                    weight = (float)++particleP->_unk02 / particleP->_unk14;
                    easedIn = MBSinDeg(90.0f * weight);
                    weight = easedIn;
                    particleP->_unk40 = particleP->_unk08.z
                        * (particleP->_unk08.x
                            + weight * (1.0f - particleP->_unk08.x));
                    particleP->color.a = particleP->_unk1C * weight;
                    if (weight >= 1.0f) {
                        particleP->_unk40 = particleP->_unk08.z;
                        particleP->color.a = particleP->_unk1C;
                        particleP->_unk00++;
                        particleP->_unk02 = 0;
                    }
                    break;
                case 1:
                    weight = (float)++particleP->_unk02 / particleP->_unk18;
                    easedOut = MBSinDeg(90.0f * weight);
                    weight = easedOut;
                    particleP->_unk40 = particleP->_unk08.z
                        * (1.0f + weight * (particleP->_unk08.y - 1.0f));
                    particleP->color.a = particleP->_unk1C * (1.0f - weight);
                    if (weight >= 1.0f) {
                        particleP->mode = 0;
                        particleP->_unk40 = 0.0f;
                        workP->particleCount--;
                    }
                    break;
                }
            }
        }
    }
}

/* Event cleanup marks this ring for release by its next object-manager update. */
void MBCapsuleRingEffKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleRingEffObj[i] == obj) {
            break;
        }
    }
    capsuleRingEffObj[i] = (OMOBJ *)-1;
}

/* Ring callers use this count to wait until all ring particles have faded. */
int MBCapsuleRingEffDispGet(OMOBJ *obj)
{
    int i;
    CAPEFFRINGWORK *workP;

    for (i = 0; i < 8; i++) {
        if (capsuleRingEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    return workP->particleCount;
}

/* Capsule effects add a ring particle with its position, orientation, scale and fade times. */
int MBCapsuleRingEffAdd(OMOBJ *obj, HuVecF pos, HuVecF rot, HuVecF scale,
    int unk10, int unk14, int index, GXColor color)
{
    CAPEFFRINGWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    CAPEFFRINGPARTICLEWORK *particleWorkP;
    int particleNo;

    for (i = 0; i < 8; i++) {
        if (capsuleRingEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId[index % 3]];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    particleNo = 0;
    while (particleNo < particleP->num) {
        if (particleWorkP->mode == 0) {
            break;
        }
        particleNo++;
        particleWorkP++;
    }
    if (particleNo >= particleP->num) {
        return -1;
    }
    particleWorkP->mode = 1;
    particleWorkP->_unk00 = particleWorkP->_unk02 = 0;
    particleWorkP->_unk58.x = pos.x;
    particleWorkP->_unk58.y = pos.y;
    particleWorkP->_unk58.z = pos.z;
    particleWorkP->_unk08.x = scale.x;
    particleWorkP->_unk08.y = scale.y;
    particleWorkP->_unk08.z = scale.z;
    particleWorkP->_unk14 = unk10;
    particleWorkP->_unk18 = unk14;
    particleWorkP->_unk1C = color.a;
    particleWorkP->_unk40 = scale.z;
    particleWorkP->color = color;
    particleWorkP->_unk4C.x = rot.x;
    particleWorkP->_unk4C.y = rot.y;
    particleWorkP->_unk4C.z = rot.z;
    particleWorkP->_unk68 = 0;
    particleWorkP->_unk00 = 0;
    workP->particleCount++;
    return particleNo;
}

/* Impact events add a gold ring with the fixed hit fade used by the trap effect. */
void MBCapsuleRingHitEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *rot,
    HuVecF *scale)
{
    MBCapsuleRingEffAdd(obj, *pos, *rot, *scale, 1, 30, 2,
        capsuleRingHitColor);
}

/* Capsule effects replace the sprite animation for one of the ring's three particle models. */
void MBCapsuleRingEffAnimSet(OMOBJ *obj, int index, int dataNum)
{
    int i;
    CAPEFFRINGWORK *workP;
    CAPEFFGLOWPARTWORK *particleP;
    HU3D_MODEL *modelP;

    for (i = 0; i < 8; i++) {
        if (capsuleRingEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId[index % 3]];
    particleP = modelP->hookData;
    HuSprAnimKill(workP->animP[index % 3]);
    workP->animP[index % 3] = particleP->animP =
        HuSprAnimRead(HuDataReadNum(dataNum, 0x10000000));
}

/* BiriQ creates this object to draw the electric arcs around the shocked player. */
OMOBJ *MBCapsuleElectricEffCreate(void)
{
    CAPEFFELECTRICPARTWORK *partP;
    CAPEFFPARTICLESYSTEMWORK *particleSystemP;
    HU3D_MODEL *linkModelP;
    CAPEFFELECTRICWORK *workP;
    OMOBJ *obj;
    HU3D_MODEL *modelP;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    void *workData;
    int i = 0;
    int objIdx;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleElectricEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleElectricEffObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleElectricEffUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP, sizeof(CAPEFFELECTRICWORK), 0x10000000);
    obj->data = workData;
    workP = workData;
    memset(workP, 0, sizeof(CAPEFFELECTRICWORK));
    workP->animP = CapsuleElectricEffAnim;
    workP->modelId = CapsuleEffCreate(workP->animP, 192);
    CapsuleEffGridSet(workP->modelId, 4, 1, 0);
    Hu3DModelLayerSet(workP->modelId, 5);
    modelP = &Hu3DData[workP->modelId];
    particleSystemP = modelP->hookData;
    particleSystemP->renderFlags = CAPEVENT_ELECTRIC_PARTICLE_DISP_ATTR;
    particleSystemP->renderBlendMode = 1;
    workP->linkModelId = CapsuleEffLink(workP->modelId);
    Hu3DModelAttrSet(workP->linkModelId, 1);
    linkModelP = &Hu3DData[workP->linkModelId];
    particleP = linkModelP->hookData;
    particleP->renderFlags = CAPEVENT_ELECTRIC_PARTICLE_DISP_ATTR;
    particleP->renderBlendMode = 0;
    particleSystemP->_unk5C = linkModelP;
    workP->num = 0;
    workP->objIdx = objIdx;
    partP = workP->part;
    for (i = 0; i < 32; i++, partP++) {
        partP->activeNo = -1;
    }
    return obj;
}

/* Updates electric arcs when their step timers expire, following their model or world position.
 * The segment and history loops reuse the outer arc index, changing how that scan advances.
 * Their forward copies also propagate entry 0 through the remaining five entries. */
void MBCapsuleElectricEffUpdate(OMOBJ *obj)
{
    CAPEFFELECTRICWORK *work = obj->data;
    CAPEFFPARTICLESYSTEMWORK *particleSystem;
    CAPEFFGLOWPARTICLEWORK *particle;
    CAPEFFELECTRICPARTWORK *part;
    HU3D_MODEL *model;
    HU3D_MODEL *linkModel;
    CAPEFFPARTICLESYSTEMWORK *linkSystem;
    CAPEFFGLOWPARTICLEWORK *linkParticle;
    HuVecF end;
    HuVecF delta;
    HuVecF moveDelta;
    float horizontal;
    int i;

    part = work->part;
    if (MBKillCheck()
        || capsuleElectricEffObj[work->objIdx] == (OMOBJ *)-1) {
        Hu3DModelKill(work->modelId);
        Hu3DModelKill(work->linkModelId);
        work->modelId = -1;
        HuSprAnimKill(work->animP);
        work->animP = NULL;
        capsuleElectricEffObj[work->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    model = &Hu3DData[work->modelId];
    particleSystem = model->hookData;
    particle = particleSystem->data;
    for (i = 0; i < 32; i++, part++, particle += 6) {
        if (part->activeNo < 0 || ++part->time < part->timeMax) {
            continue;
        }
        part->time = 0;
        if (part->modelId < 0) {
            end = part->pos0;
        } else {
            MBModelPosGet(part->modelId, &end);
            PSVECAdd(&end, &part->modelPos, &end);
            PSVECSubtract(&end, &part->pos2, &moveDelta);
            for (i = 0; i < 6; i++) {
                PSVECAdd(&particle[i].pos, &moveDelta, &particle[i].pos);
            }
        }
        end.x += 2.5f * (100.0f * (-0.5f
            + MBCapsuleEffRandF()));
        end.y += 2.5f * (100.0f * (-0.5f
            + MBCapsuleEffRandF()));
        end.z += 2.5f * (100.0f * (-0.5f
            + MBCapsuleEffRandF()));
        part->pos2 = part->pos1;
        part->pos1 = end;
        for (i = 0; i < 5; i++) {
            part->posHist[i + 1] = part->posHist[i];
        }
        for (i = 0; i < 5; i++) {
            particle[i + 1] = particle[i];
        }
        PSVECSubtract(&part->pos1, &part->pos2, &delta);
        PSVECScale(&delta, &delta, 0.5f);
        PSVECAdd(&part->pos2, &delta, &particle[0].pos);
        PSVECSubtract(&part->pos1, &part->pos2, &delta);
        horizontal = sqrtf(delta.x * delta.x + delta.z * delta.z);
        particle[0].rotX = 180.0 * (atan2(-delta.y, horizontal) / M_PI);
        particle[0].rotY = 90.0
            + (180.0 * (atan2(delta.x, delta.z) / M_PI));
        particle[0].angle = 0.0f;
        particle[0].pat = MBRandMod(4);
        horizontal = PSVECMag(&delta);
        if (horizontal <= 0.0f) {
            horizontal = 0.01f;
        }
        particle[0].active = horizontal;
        if (++part->phase >= part->phaseMax) {
            part->activeNo = -1;
            for (i = 0; i < 6; i++) {
                particle[i].mode = 0;
            }
            work->num--;
        }
    }
    model = &Hu3DData[work->modelId];
    particleSystem = model->hookData;
    particle = particleSystem->data;
    linkModel = &Hu3DData[work->linkModelId];
    linkSystem = linkModel->hookData;
    linkParticle = linkSystem->data;
    memcpy(linkSystem->data, particleSystem->data, linkSystem->num * sizeof(CAPEFFGLOWPARTICLEWORK));
    for (i = 0; i < linkSystem->num; i++, linkParticle++) {
        linkParticle->sizeX *= 1.5f;
        linkParticle->color.r = (u8)(linkParticle->color.r / 2.0f);
        linkParticle->color.g = (u8)(linkParticle->color.g / 2.0f);
        linkParticle->color.b = (u8)(linkParticle->color.b / 2.0f);
        linkParticle->color.a = (u8)(linkParticle->color.a / 2.0f);
    }
}

/* BiriQ cleanup marks the electric arcs for release by their next object-manager update. */
void MBCapsuleElectricEffKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleElectricEffObj[i] == obj) {
            break;
        }
    }
    i >= 8;
    capsuleElectricEffObj[i] = (OMOBJ *)-1;
}

/* Electric effect callers use this count to wait for all arcs to finish. */
int MBCapsuleElectricEffDispGet(OMOBJ *obj)
{
    int i;
    CAPEFFELECTRICWORK *workP;

    for (i = 0; i < 8; i++) {
        if (capsuleElectricEffObj[i] == obj) {
            break;
        }
    }
    i >= 8;
    workP = obj->data;
    return workP->num;
}

/* BiriQ adds an arc at pos; time sets its phases and bank sets the frame interval between steps. */
int MBCapsuleElectricEffAdd(OMOBJ *obj, HuVecF *pos, int time, int bank)
{
    CAPEFFELECTRICWORK *workP;
    CAPEFFELECTRICPARTWORK *partP;
    int objIdx;
    int particleNo;
    int i;
    CAPEFFPARTICLESYSTEMWORK *particleSystemP;
    HU3D_MODEL *modelP;
    CAPEFFGLOWPARTICLEWORK *particleWorkP;
    static GXColor colorTbl[] = {{192, 192, 255, 255}, {164, 192, 255, 255}, {192, 255, 255, 255}, {192, 164, 255, 255}};

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleElectricEffObj[objIdx] == obj) {
            break;
        }
    }
    objIdx >= 8;
    workP = obj->data;
    partP = workP->part;
    modelP = &Hu3DData[workP->modelId];
    particleSystemP = modelP->hookData;
    particleWorkP = particleSystemP->data;
    for (particleNo = 0; particleNo < 32;
        particleNo++, partP++, particleWorkP += 6) {
        if (partP->activeNo < 0) {
            break;
        }
    }
    if (particleNo >= 32) {
        return -1;
    }
    particleWorkP->pos = *pos;
    particleWorkP->rotX = particleWorkP->rotY = particleWorkP->angle = 0.0f;
    particleWorkP->pat = MBRandMod(4);
    particleWorkP->mode = 0;
    particleWorkP->color = colorTbl[MBRandMod(4)];
    for (i = 0; i < 6; i++, particleWorkP++) {
        particleWorkP->mode = 0;
    }
    partP->activeNo = particleNo;
    partP->pos2 = *pos;
    partP->pos1 = partP->pos2;
    partP->pos0 = partP->pos1;
    partP->phase = 0;
    partP->phaseMax = time;
    partP->time = 0;
    partP->timeMax = bank;
    partP->modelId = -1;
    workP->num++;
    return particleNo;
}

/* BiriQ binds an arc to the player model so the trail follows its offset position. */
void MBCapsuleElectricEffModelSet(OMOBJ *obj, int modelId,
    int effectId, HuVecF *offset)
{
    CAPEFFELECTRICWORK *workP;
    CAPEFFELECTRICPARTWORK *partP;
    CAPEFFPARTICLESYSTEMWORK *particleSystemP;
    CAPEFFGLOWPARTICLEWORK *particleP;
    HU3D_MODEL *modelP;
    int objIdx;
    int i;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleElectricEffObj[objIdx] == obj) {
            break;
        }
    }
    objIdx >= 8;
    workP = obj->data;
    partP = workP->part;
    modelP = &Hu3DData[workP->modelId];
    particleSystemP = modelP->hookData;
    particleP = particleSystemP->data;
    for (i = 0; i < 32; i++, partP++, particleP += 6) {
        if (partP->activeNo == effectId) {
            break;
        }
    }
    if (i >= 32) {
        return;
    }
    partP->modelId = modelId;
    if (offset != NULL) {
        partP->modelPos = *offset;
    } else {
        partP->modelPos.x = partP->modelPos.y = partP->modelPos.z = 0.0f;
    }
}

/* CapsuleLandMain creates this ribbon effect while sparks rise from the opening capsule. */
OMOBJ *MBCapsuleStarEffCreate(float yOffset, float widthSpread)
{
    CAPEFFRAYPARTICLEWORK *particleP;
    CAPEFFRAYWORK *workP;
    int j;
    HU3D_MODEL *modelP;
    int i;
    int objIdx;
    OMOBJ *obj;
    void *dlBuf;
    void *dlBegin;
    u32 dataHeap;
    u32 dlBufHeap;
    int dlSizeData;
    u32 dlDataHeap;
    CAPEFFRAYPARTICLEWORK *dataBuf;
    CAPEFFRAYPARTICLEWORK *dataP;
    void *dlBufData;
    void *dlBeginData;
    void *dlData;
    void *dlP;
    float t;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleStarEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
        MBCapsuleStarEffUpdate);
    capsuleStarEffObj[objIdx] = obj;
    workP = obj->data = HuMemDirectMallocNum(HEAP_HEAP, sizeof(CAPEFFRAYWORK), 0x10000000);
    memset(workP, 0, sizeof(CAPEFFRAYWORK));
    workP->objIdx = objIdx;
    workP->alpha = 1.0f;
    workP->modelId = Hu3DHookFuncCreate(MBCapsuleStarEffDraw);
    Hu3DModelCameraSet(workP->modelId, 1);
    Hu3DModelLayerSet(workP->modelId, 5);
    modelP = &Hu3DData[workP->modelId];
    modelP->hookData = workP;
    dataHeap = modelP->mallocNo;
    dataBuf = HuMemDirectMallocNum(2, 128 * sizeof(CAPEFFRAYPARTICLEWORK),
        dataHeap);
    workP->particleP = dataP = dataBuf;
    particleP = dataP;
    memset(particleP, 0, 128 * sizeof(CAPEFFRAYPARTICLEWORK));
    for (i = 0; i < 128; i++, particleP++) {
        particleP->index = i;
        particleP->state = 0;
        particleP->_unk08 = 0;
        particleP->_unk0C = 0;
        particleP->_unk10 = 1.0f;
        particleP->_unk18.x = particleP->_unk18.y = particleP->_unk18.z = 0.0f;
        particleP->_unk24.x = particleP->_unk24.y = particleP->_unk24.z = 0.0f;
        particleP->_unk30.x = particleP->_unk30.y = particleP->_unk30.z = 0.0f;
        for (j = 0; j < 12; j += 2) {
            t = (float)(j / 2) / 5.0f;
            particleP->vtx[j].x = -0.05f - (widthSpread * t);
            particleP->vtx[j].y = yOffset + t;
            particleP->vtx[j].z = 0.0f;
            particleP->vtx[j + 1].x = 0.05f + (widthSpread * t);
            particleP->vtx[j + 1].y = yOffset + t;
            particleP->vtx[j + 1].z = 0.0f;
            particleP->prevVtx[j] = particleP->vtx[j];
            particleP->prevVtx[j + 1] = particleP->vtx[j + 1];
        }
        for (j = 0; j < 12; j++) {
            t = (float)j / 5.0f;
            MBCapsuleEffColorSet(&particleP->color[j],
                MBRandMod(CAPEVENT_EFFECT_RANDOM_RANGE));
            particleP->color[j].a = (127.0f + 64.0f * MBCapsuleEffRandF()) * sin(M_PI * (180.0f * t) / 180.0);
        }
    }
    DCFlushRangeNoSync(workP->particleP, 128 * sizeof(CAPEFFRAYPARTICLEWORK));
    dlBufHeap = modelP->mallocNo;
    dlBufData = HuMemDirectMallocNum(2, CAPEVENT_DISPLAY_LIST_SIZE,
        dlBufHeap);
    dlBeginData = dlBufData;
    dlBegin = dlBuf = dlBeginData;
    DCFlushRange(dlBuf, CAPEVENT_DISPLAY_LIST_SIZE);
    GXBeginDisplayList(dlBegin, CAPEVENT_DISPLAY_LIST_SIZE);
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 12);
    for (i = 0; i < 6; i++) {
        GXPosition1x16(i * 2);
        GXColor1x16(i);
        GXPosition1x16((i * 2) + 1);
        GXColor1x16(i);
    }
    GXEnd();
    workP->displayListSize = GXEndDisplayList();
    dlDataHeap = modelP->mallocNo;
    dlSizeData = workP->displayListSize;
    dlData = HuMemDirectMallocNum(2, dlSizeData, dlDataHeap);
    dlP = dlData;
    workP->displayList = dlP;
    memcpy(workP->displayList, dlBuf, workP->displayListSize);
    DCFlushRange(workP->displayList, workP->displayListSize);
    HuMemDirectFree(dlBuf);
    return obj;
}

/* Updates active ribbon scale, rotation and RGB over each duration. Interpolated alpha is
 * overwritten by the starting alpha times the shared multiplier. */
void MBCapsuleStarEffUpdate(OMOBJ *obj)
{
    CAPEFFRAYWORK *workP;
    CAPEFFRAYPARTICLEWORK *particleWorkP;
    float weight;
    float sinValue;
    int i;
    int j;

    workP = obj->data;
    if (MBKillCheck()
        || capsuleStarEffObj[workP->objIdx] == (OMOBJ *)-1) {
        Hu3DModelKill(workP->modelId);
        capsuleStarEffObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    particleWorkP = workP->particleP;
    for (i = 0; i < 128; i++, particleWorkP++) {
        if (particleWorkP->state) {
            weight = (float)++particleWorkP->_unk08 /
                (float)particleWorkP->_unk0C;
            if (weight >= 1.0f) {
                particleWorkP->state = FALSE;
            } else {
                sinValue = MBSinDeg(180.0f * weight);
                particleWorkP->_unk14 = particleWorkP->_unk10 * sinValue;
                particleWorkP->_unk3C.x = MBCapsuleAngleSumLerp(weight,
                    particleWorkP->_unk24.x, particleWorkP->_unk30.x);
                particleWorkP->_unk3C.y = MBCapsuleAngleSumLerp(weight,
                    particleWorkP->_unk24.y, particleWorkP->_unk30.y);
                particleWorkP->_unk3C.z = MBCapsuleAngleSumLerp(weight,
                    particleWorkP->_unk24.z, particleWorkP->_unk30.z);
                for (j = 0; j < 6; j++) {
                    MBCapsuleColorLerp(weight, &particleWorkP->color[j],
                        &particleWorkP->color[j + 6], &particleWorkP->colorLerp[j]);
                    particleWorkP->colorLerp[j].a = (u8)
                        ((float)particleWorkP->color[j].a * workP->alpha);
                }
            }
        }
    }
    DCFlushRangeNoSync(workP->particleP,
        128 * sizeof(CAPEFFRAYPARTICLEWORK));
}

/* Capsule-opening cleanup marks the ribbon effect for release by its next object update. */
void MBCapsuleStarEffKill(OMOBJ *obj)
{
    int i;
    CAPEFFRAYWORK *workP;

    for (i = 0; i < 8; i++) {
        if (capsuleStarEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    capsuleStarEffObj[workP->objIdx] = (OMOBJ *)-1;
}

/* The model draw hook renders each active ribbon as a blended triangle strip. */
void MBCapsuleStarEffDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    CAPEFFRAYWORK *workP;
    CAPEFFRAYPARTICLEWORK *particleWorkP;
    Mtx transform;
    int i;

    workP = modelP->hookData;
    particleWorkP = workP->particleP;
    GXSetNumTevStages(1);
    GXSetNumTexGens(0);
    GXSetNumChans(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
        GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC,
        GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
        GX_CA_RASA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX,
        GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetCullMode(GX_CULL_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    i = 0;
    particleWorkP = workP->particleP;
    for (; i < 128; i++, particleWorkP++) {
        if (particleWorkP->state) {
            PSMTXIdentity(transform);
            transform[0][0] = 1.3f * (1.0f - particleWorkP->_unk14);
            transform[1][1] = 1.2f * particleWorkP->_unk14;
            transform[2][2] = 1.2f * particleWorkP->_unk14;
            MBMtxRotXDeg(transform, particleWorkP->_unk3C.x);
            MBMtxRotYDeg(transform, particleWorkP->_unk3C.y);
            MBMtxRotZDeg(transform, particleWorkP->_unk3C.z);
            MBMtxTransCat(transform, particleWorkP->_unk18.x,
                particleWorkP->_unk18.y, particleWorkP->_unk18.z);
            PSMTXConcat(*mtx, transform, transform);
            GXLoadPosMtxImm(transform, GX_PNMTX0);
            GXSetArray(GX_VA_POS, particleWorkP->prevVtx, sizeof(HuVecF));
            GXSetArray(GX_VA_CLR0, particleWorkP->colorLerp,
                sizeof(GXColor));
            GXCallDisplayList(workP->displayList, workP->displayListSize);
        }
    }
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    i = 0;
    particleWorkP = workP->particleP;
    for (; i < 128; i++, particleWorkP++) {
        if (particleWorkP->state) {
            PSMTXIdentity(transform);
            transform[0][0] = 1.0f - particleWorkP->_unk14;
            transform[1][1] = particleWorkP->_unk14;
            transform[2][2] = particleWorkP->_unk14;
            MBMtxRotXDeg(transform, particleWorkP->_unk3C.x);
            MBMtxRotYDeg(transform, particleWorkP->_unk3C.y);
            MBMtxRotZDeg(transform, particleWorkP->_unk3C.z);
            MBMtxTransCat(transform, particleWorkP->_unk18.x,
                particleWorkP->_unk18.y, particleWorkP->_unk18.z);
            PSMTXConcat(*mtx, transform, transform);
            GXLoadPosMtxImm(transform, GX_PNMTX0);
            GXSetArray(GX_VA_POS, particleWorkP->prevVtx, sizeof(HuVecF));
            GXSetArray(GX_VA_CLR0, particleWorkP->colorLerp,
                sizeof(GXColor));
            GXCallDisplayList(workP->displayList, workP->displayListSize);
        }
    }
}

/* Capsule-opening events start a ribbon at a position with start and end rotations. */
int MBCapsuleStarEffAdd(OMOBJ *obj, HuVecF *unk04, HuVecF *unk08, HuVecF *unk0C,
    float unk14, int unk10)
{
    CAPEFFRAYWORK *workP;
    int i;
    CAPEFFRAYPARTICLEWORK *particleP;
    int particleNo;

    for (i = 0; i < 8; i++) {
        if (capsuleStarEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    particleP = workP->particleP;
    particleNo = 0;
    while (particleNo < 128) {
        if (particleP->state == 0) {
            break;
        }
        particleNo++;
        particleP++;
    }
    if (particleNo >= 128) {
        return -1;
    }
    particleP->state = 1;
    particleP->_unk08 = 0;
    particleP->_unk0C = unk10;
    particleP->_unk10 = unk14;
    particleP->_unk18 = *unk04;
    particleP->_unk24 = *unk08;
    particleP->_unk30 = *unk0C;
    return particleNo;
}

/* Capsule-opening animation sets the shared alpha multiplier for every ribbon segment. */
void MBCapsuleStarEffAlphaSet(OMOBJ *obj, float alpha)
{
    CAPEFFRAYWORK *workP;
    int i;
    CAPEFFRAYPARTICLEWORK *particleP;

    for (i = 0; i < 8; i++) {
        if (capsuleStarEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    particleP = workP->particleP;
    workP->alpha = alpha;
}

/* Capsule events update whichever position, rotation or matrix they have for the ribbon model. */
void MBCapsuleStarEffTransformSet(OMOBJ *obj, HuVecF *pos, HuVecF *rot, Mtx *mtx)
{
    CAPEFFRAYWORK *workP;
    int i;
    CAPEFFRAYPARTICLEWORK *particleP;

    for (i = 0; i < 8; i++) {
        if (capsuleStarEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    particleP = workP->particleP;
    if (pos != NULL) {
        Hu3DModelPosSet(workP->modelId, pos->x, pos->y, pos->z);
    }
    if (rot != NULL) {
        Hu3DModelRotSet(workP->modelId, rot->x, rot->y, rot->z);
    }
    if (mtx != NULL) {
        Hu3DModelMtxSet(workP->modelId, mtx);
    }
}

/* Creates the capsule shot effect object with six sprite cells and random per-particle colors. */
OMOBJ *MBCapsuleShootEffCreate(void)
{
    CAPEFFSHOOTWORK *workP;
    OMOBJ *obj;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    CAPEFFSHOOTPARTICLEWORK *particleWorkP;
    int objIdx;
    int i;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleShootEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
        MBCapsuleShootEffUpdate);
    capsuleShootEffObj[objIdx] = obj;
    workP = obj->data = HuMemDirectMallocNum(HEAP_HEAP,
        sizeof(CAPEFFSHOOTWORK), 0x10000000);
    memset(workP, 0, sizeof(CAPEFFSHOOTWORK));
    workP->animP = HuSprAnimRead(HuDataReadNum(
        DATANUM(0xf0000, 61), 0x10000000));
    workP->num = 0;
    workP->objIdx = objIdx;
    workP->modelId = CapsuleEffCreate(workP->animP, 128);
    CapsuleEffGridSet((s16)workP->modelId, 1, 6, 0);
    Hu3DModelLayerSet((s16)workP->modelId, 5);
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->_unk20 = 1;
    particleWorkP = (CAPEFFSHOOTPARTICLEWORK *)particleP->data;
    for (i = 0; i < particleP->num; i++, particleWorkP++) {
        MBCapsuleEffColorSet(&particleWorkP->color,
            MBRandMod(CAPEVENT_EFFECT_RANDOM_RANGE));
        particleWorkP->color.a = 127.0f + (64.0f * MBCapsuleEffRandF());
        particleWorkP->color2 = particleWorkP->color;
        particleWorkP->mode = 0;
    }
    return obj;
}

/* Creates the second shot effect object, which uses a single sprite cell. */
OMOBJ *MBCapsuleShootEffCreate2(void)
{
    CAPEFFSHOOTWORK *workP;
    OMOBJ *obj;
    HU3D_MODEL *modelP;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    CAPEFFSHOOTPARTICLEWORK *particleWorkP;
    int objIdx;
    int i;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleShootEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
        MBCapsuleShootEffUpdate);
    capsuleShootEffObj[objIdx] = obj;
    workP = obj->data = HuMemDirectMallocNum(HEAP_HEAP,
        sizeof(CAPEFFSHOOTWORK), 0x10000000);
    memset(workP, 0, sizeof(CAPEFFSHOOTWORK));
    workP->animP = HuSprAnimRead(HuDataReadNum(
        DATANUM(0xf0000, 45), 0x10000000));
    workP->num = 0;
    workP->objIdx = objIdx;
    workP->modelId = CapsuleEffCreate(workP->animP, 128);
    CapsuleEffGridSet((s16)workP->modelId, 1, 1, 0);
    Hu3DModelLayerSet((s16)workP->modelId, 5);
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleP->renderFlags |= 2;
    particleP->renderBlendMode = 1;
    particleWorkP = (CAPEFFSHOOTPARTICLEWORK *)particleP->data;
    for (i = 0; i < particleP->num; i++, particleWorkP++) {
        MBCapsuleEffColorSet(&particleWorkP->color,
            MBRandMod(CAPEVENT_EFFECT_RANDOM_RANGE));
        particleWorkP->mode = 0;
    }
    return obj;
}

/* Moves each shot particle along its interpolated rotation and fades it out. */
void MBCapsuleShootEffUpdate(OMOBJ *obj)
{
    CAPEFFSHOOTWORK *workP;
    HU3D_MODEL *modelP;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    CAPEFFSHOOTPARTICLEWORK *particleWorkP;
    float weight;
    float radius;
    float scale;
    float rotY;
    float rotYSecond;
    float cosWeight;
    float sinRotYResult;
    float sinRotY;
    float sinRotX;
    float cosRotX;
    float cosRotYResult;
    float cosRotY;
    float sinRotXSecond;
    float sinWeight;
    HuVecF rot;
    int i;

    workP = obj->data;
    if (MBKillCheck() || capsuleShootEffObj[workP->objIdx] == (OMOBJ *)-1) {
        Hu3DModelKill(workP->modelId);
        workP->modelId = -1;
        HuSprAnimKill(workP->animP);
        workP->animP = NULL;
        capsuleShootEffObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = (CAPEFFSHOOTPARTICLEWORK *)particleP->data;
    for (i = 0; i < particleP->num; i++, particleWorkP++) {
        if (particleWorkP->mode == 0) {
            continue;
        }
        weight = (float)++particleWorkP->time /
            (float)particleWorkP->timeMax;
        if (weight >= 1.0f) {
            particleWorkP->mode = 0;
            continue;
        }
        cosWeight = MBCosDeg(90.0f * weight);
        scale = particleWorkP->scale * cosWeight;
        radius = particleWorkP->radius;
        rot.x = MBCapsuleAngleSumLerp(weight, particleWorkP->rotA.x,
            particleWorkP->rotB.x);
        rot.y = MBCapsuleAngleSumLerp(weight, particleWorkP->rotA.y,
            particleWorkP->rotB.y);
        rot.z = MBCapsuleAngleSumLerp(weight, particleWorkP->rotA.z,
            particleWorkP->rotB.z);
        rotY = rot.y;
        sinRotYResult = MBSinDeg(rotY);
        sinRotY = sinRotYResult;
        sinRotX = MBSinDeg(rot.x);
        particleWorkP->pos.x = particleWorkP->base.x +
            (radius * (sinRotX * sinRotY));
        cosRotX = MBCosDeg(rot.x);
        particleWorkP->pos.y = particleWorkP->base.y +
            (radius * cosRotX);
        rotYSecond = rot.y;
        cosRotYResult = MBCosDeg(rotYSecond);
        cosRotY = cosRotYResult;
        sinRotXSecond = MBSinDeg(rot.x);
        particleWorkP->pos.z = particleWorkP->base.z +
            (radius * (sinRotXSecond * cosRotY));
        particleWorkP->active = scale;
        particleWorkP->angle = rot.z;
        sinWeight = MBSinDeg(180.0f * weight);
        particleWorkP->color.a = ((int)(255.0f * sinWeight)) & 255;
    }
}

/* Marks a shot effect for release by its next object-manager update. */
void MBCapsuleShootEffKill(OMOBJ *obj)
{
    int i;
    CAPEFFSHOOTWORK *workP;

    for (i = 0; i < 8; i++) {
        if (capsuleShootEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    capsuleShootEffObj[workP->objIdx] = (OMOBJ *)-1;
}

/* Adds a shot particle that sweeps from rotA to rotB around pos. */
int MBCapsuleShootEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *rotA,
    HuVecF *rotB, float radius, float particleScale, int time)
{
    CAPEFFSHOOTWORK *workP;
    int i;
    HU3D_MODEL *modelP;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    CAPEFFSHOOTPARTICLEWORK *particleWorkP;
    int particleNo;

    for (i = 0; i < 8; i++) {
        if (capsuleShootEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    modelP = &Hu3DData[workP->modelId];
    particleP = modelP->hookData;
    particleWorkP = (CAPEFFSHOOTPARTICLEWORK *)particleP->data;
    particleNo = 0;
    while (particleNo < particleP->num) {
        if (particleWorkP->mode == 0) {
            break;
        }
        particleNo++;
        particleWorkP++;
    }
    if (particleNo >= particleP->num) {
        return -1;
    }
    particleWorkP->mode = 1;
    particleWorkP->time = 0;
    particleWorkP->timeMax = time;
    particleWorkP->_unk06 = 0;
    particleWorkP->active = particleScale;
    particleWorkP->base = *pos;
    particleWorkP->rotA = *rotA;
    particleWorkP->rotB = *rotB;
    particleWorkP->scale = particleScale;
    particleWorkP->radius = radius;
    particleWorkP->pat = MBRandMod(particleP->gridNum);
    particleWorkP->color.a = 0;
    return particleNo;
}

/* Updates the shot model's position, rotation or matrix. */
void MBCapsuleShootEffTransformSet(OMOBJ *obj, HuVecF *pos, HuVecF *rot, Mtx *mtx)
{
    CAPEFFSHOOTWORK *workP;
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleShootEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    if (pos != NULL) {
        Hu3DModelPosSet(workP->modelId, pos->x, pos->y, pos->z);
    }
    if (rot != NULL) {
        Hu3DModelRotSet(workP->modelId, rot->x, rot->y, rot->z);
    }
    if (mtx != NULL) {
        Hu3DModelMtxSet(workP->modelId, mtx);
    }
}

/* Capsule-space marker effect: one billboard burst per space holding a capsule, drawn from two
 * models (one per capsule use mode) and attached to the owner's head when they hold one. */
static inline void *MasuEffWorkAlloc(void)
{
    return HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPEFFMASUWORK), 0x10000000);
}

OMOBJ *MBCapsuleMasuEffCreate(void)
{
    static int MasuTeamFileTbl[3] = {DATANUM(0x70000, 0), DATANUM(0x70000, 3), DATANUM(0x70000, 4)};
    static HuVecF vtxData[4] = {
        {-0.5f, 0.0f, -0.5f}, {0.5f, 0.0f, -0.5f}, {0.5f, 0.0f, 0.5f}, {-0.5f, 0.0f, 0.5f}
    };
    int i;
    const int *fileTbl;
    OMOBJ *obj;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    HU3D_MODEL *modelP;
    CAPEFFMASUPARTICLEWORK *particleWorkP;
    CAPEFFMASUWORK *workP;
    int objIdx;
    int num;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleMasuEffObj[objIdx] == NULL) {
            break;
        }
    }
    fileTbl = GWTeamFGet() == FALSE ? MasuFileTbl : MasuTeamFileTbl;
    num = GWTeamFGet() == FALSE ? 13 : 5;
    obj = capsuleMasuEffObj[objIdx] = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, MBCapsuleMasuEffUpdate);
    workP = obj->data = MasuEffWorkAlloc();
    memset(workP, 0, sizeof(CAPEFFMASUWORK));
    workP->objIdx = objIdx;
    workP->num = num;
    workP->animP[0] = HuSprAnimRead(HuDataReadNum(fileTbl[1], 0x10000000));
    workP->modelId[0] = CapsuleEffCreate(workP->animP[0], 8);
    CapsuleEffDataSet(workP->modelId[0], vtxData, NULL, num);
    CapsuleEffGridSet(workP->modelId[0], 1, num, 0);
    Hu3DModelCameraSet(workP->modelId[0], 1);
    Hu3DModelLayerSet(workP->modelId[0], 5);
    modelP = &Hu3DData[workP->modelId[0]];
    particleP = modelP->hookData;
    particleWorkP = (CAPEFFMASUPARTICLEWORK *)particleP->data;
    particleP->renderFlags |= 0x4C;
    for (i = 0; i < particleP->num; i++, particleWorkP++) {
        particleWorkP->mode = 0;
        particleWorkP->pat = 0;
    }
    workP->animP[1] = HuSprAnimRead(HuDataReadNum(fileTbl[2], 0x10000000));
    workP->modelId[1] = CapsuleEffCreate(workP->animP[1], 8);
    CapsuleEffDataSet(workP->modelId[1], vtxData, NULL, num);
    CapsuleEffGridSet(workP->modelId[1], 1, num, 0);
    Hu3DModelCameraSet(workP->modelId[1], 1);
    Hu3DModelLayerSet(workP->modelId[1], 5);
    modelP = &Hu3DData[workP->modelId[1]];
    particleP = modelP->hookData;
    particleWorkP = (CAPEFFMASUPARTICLEWORK *)particleP->data;
    particleP->renderFlags |= 0x4C;
    for (i = 0; i < particleP->num; i++, particleWorkP++) {
        particleWorkP->mode = 0;
        particleWorkP->pat = 0;
    }
    HuDataDirClose(0x70000);
    return capsuleMasuEffObj[objIdx];
}

/* Moves each marker toward its owner's head (or hand item hook) and fades it with the timer. */
void MBCapsuleMasuEffUpdate(OMOBJ *obj)
{
    static HuVecF ofs1 = {0.0f, 70.0f, 0.0f};
    CAPEFFMASUWORK *workP;
    CAPEFFMASUENTRY *entry;
    HU3D_MODEL *modelP0;
    HU3D_MODEL *modelP1;
    CAPEFFPARTICLESYSTEMWORK *particleP0;
    CAPEFFPARTICLESYSTEMWORK *particleP1;
    CAPEFFMASUPARTICLEWORK *particleWorkP0;
    CAPEFFMASUPARTICLEWORK *particleWorkP1;
    CAPEFFMASUPARTICLEWORK *particleWorkP;
    float weight;
    HuVecF pos;
    Mtx mtx;
    int playerModel;
    int i;
    int modelId;

    workP = obj->data;
    entry = workP->entry;
    if (MBKillCheck() || capsuleMasuEffObj[workP->objIdx] == (OMOBJ *)-1) {
        Hu3DModelKill(workP->modelId[0]);
        HuSprAnimKill(workP->animP[0]);
        Hu3DModelKill(workP->modelId[1]);
        HuSprAnimKill(workP->animP[1]);
        capsuleMasuEffObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    modelP0 = &Hu3DData[workP->modelId[0]];
    particleP0 = modelP0->hookData;
    particleWorkP0 = (CAPEFFMASUPARTICLEWORK *)particleP0->data;
    modelP1 = &Hu3DData[workP->modelId[1]];
    particleP1 = modelP1->hookData;
    particleWorkP1 = (CAPEFFMASUPARTICLEWORK *)particleP1->data;
    for (i = 0; i < particleP0->num; i++, particleWorkP0++, particleWorkP1++, entry++) {
        if (entry->activeF == 0) {
            particleWorkP0->mode = 0;
            particleWorkP1->mode = 0;
            continue;
        }
        if ((s16)MBCapsuleUseModeGet(entry->capsuleNo) == 1) {
            particleWorkP = particleWorkP0;
        } else {
            particleWorkP = particleWorkP1;
        }
        weight = (float)entry->time++ / (float)entry->timeMax;
        playerModel = MBPlayerModelGet(entry->playerNo);
        modelId = (s16)MBModelIDGet(playerModel);
        switch (GwPlayer[entry->playerNo].charNo) {
            case 3: {
                static HuVecF ofs1 = {0.0f, 70.0f, 0.0f};

                Hu3DModelObjMtxGet(modelId, CharModelItemHookGet(GwPlayer[entry->playerNo].charNo, 0x10, 4), mtx);
                PSMTXMultVec(mtx, &ofs1, &pos);
                entry->target = pos;
                entry->target = pos;
                entry->cur = entry->target;
                break;
            }
            case 10:
                Hu3DModelObjMtxGet(modelId, "ske_head", mtx);
                PSMTXMultVec(mtx, &ofs1, &pos);
                mtx[0][3] = pos.x;
                mtx[1][3] = pos.y;
                mtx[2][3] = pos.z;
                entry->target.x = mtx[0][3];
                entry->target.y = mtx[1][3];
                entry->target.z = mtx[2][3];
                MBCapsuleVecChase(weight, &entry->from, &entry->target, &entry->cur);
                break;
            default:
                Hu3DModelObjMtxGet(modelId, CharModelItemHookGet(GwPlayer[entry->playerNo].charNo, 0x10, 4), mtx);
                entry->target.x = mtx[0][3];
                entry->target.y = mtx[1][3];
                entry->target.z = mtx[2][3];
                MBCapsuleVecChase(weight, &entry->from, &entry->target, &entry->cur);
                break;
        }
        particleWorkP->pos = entry->cur;
        particleWorkP->scale = 200.0 * cos(M_PI * (90.0f * weight) / 180.0);
        if (weight >= 1.0f) {
            particleWorkP->mode = 0;
            entry->activeF = 0;
        }
    }
}

/* Capsule-opening cleanup marks the marker effect for its next update to release. */
void MBCapsuleMasuEffKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleMasuEffObj[i] == obj) {
            break;
        }
    }
    capsuleMasuEffObj[i] = (OMOBJ *)-1;
}

/* Starts a marker on the capsule space masuId for playerNo; returns the entry slot or the
 * unclamped end index when full. */
/* Team mode marks a capsule space with the team leader's owner icon. */
static inline int CapsuleGrpLeaderGet(int grp)
{
    return MBPlayerGrpFindPlayer(grp, 0);
}

static inline int CapsuleGrpOwnerGet(int grp)
{
    return GwPlayer[CapsuleGrpLeaderGet(grp)].ownerNo;
}

int MBCapsuleMasuEffAdd(OMOBJ *obj, int playerNo, int unk, int masuId, int time)
{
    CAPEFFMASUWORK *workP;
    CAPEFFMASUENTRY *entry;
    HU3D_MODEL *modelP0;
    HU3D_MODEL *modelP1;
    CAPEFFPARTICLESYSTEMWORK *particleP0;
    CAPEFFPARTICLESYSTEMWORK *particleP1;
    CAPEFFMASUPARTICLEWORK *particleWorkP0;
    CAPEFFMASUPARTICLEWORK *particleWorkP1;
    CAPEFFMASUPARTICLEWORK *particleWorkP;
    int i;
    int slot;

    for (i = 0; i < 8; i++) {
        if (capsuleMasuEffObj[i] == obj) {
            break;
        }
    }
    workP = capsuleMasuEffObj[i]->data;
    entry = workP->entry;
    modelP0 = &Hu3DData[workP->modelId[0]];
    particleP0 = modelP0->hookData;
    particleWorkP0 = (CAPEFFMASUPARTICLEWORK *)particleP0->data;
    modelP1 = &Hu3DData[workP->modelId[1]];
    particleP1 = modelP1->hookData;
    particleWorkP1 = (CAPEFFMASUPARTICLEWORK *)particleP1->data;
    for (slot = 0; slot < particleP0->num; slot++, particleWorkP0++, particleWorkP1++, entry++) {
        if (entry->activeF == 0) {
            break;
        }
    }
    entry->activeF = 1;
    entry->playerNo = playerNo;
    entry->unk8 = unk;
    entry->capsuleNo = MBMasuCapsuleGet((s16)masuId);
    entry->masuId = masuId;
    entry->unk14 = 0;
    entry->time = 0;
    entry->timeMax = time;
    MBMasuPosGet((s16)masuId, &entry->from);
    entry->from.y += 10.0f;
    if ((s16)MBCapsuleUseModeGet(entry->capsuleNo) == 1) {
        particleWorkP = particleWorkP0;
    } else {
        particleWorkP = particleWorkP1;
    }
    particleWorkP->mode = 1;
    entry->cur = entry->from;
    particleWorkP->pos = entry->cur;
    particleWorkP->scale = 200.0f;
    if ((s16)MBCapsuleValueMasuIdGet((s16)MBMasuCapsuleGet((s16)masuId)) == 0x28) {
        particleWorkP->pat = workP->num - 1;
    } else if ((int)GwSystem.tagF == FALSE) {
        particleWorkP->pat = GwPlayer[(s16)MBCapsuleMasuPlayerGet((s16)masuId)].charNo;
    } else {
        particleWorkP->pat = CapsuleGrpOwnerGet(CapsuleGrpGet((s16)MBCapsuleMasuPlayerGet((s16)masuId)));
    }

    particleWorkP->color.r = particleWorkP->color.g = particleWorkP->color.b = particleWorkP->color.a = 0xFF;
    return slot;
}

/* Capsule events create this pool to animate and release temporary coins. */
OMOBJ *MBCapsuleCoinEffCreate(void)
{
    OMOBJ *obj;
    int i;
    CAPEFFCOINWORK *workP;
    int objIdx;
    CAPEFFCOINWORK *workP2;
    void *workData;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleCoinEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleCoinEffObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleCoinEffUpdate);
    workP = HuMemDirectMallocNum(HEAP_HEAP, 128 * sizeof(CAPEFFCOINWORK), 0x10000000);
    obj->data = workP;
    workData = workP;
    workP2 = workP;
    memset(workP2, 0, 128 * sizeof(CAPEFFCOINWORK));
    workP2->objIdx = objIdx;
    for (i = 0; i < 128; i++, workP2++) {
        workP2->modelId = -1;
        workP2->activeF = 0;
        workP2->mode = 1;
        workP2->timeMax = 0;
        workP2->time = 0;
        workP2->gravity = 0.0f;
        workP2->maxY = -1e6f;
        workP2->pos.x = workP2->pos.y = workP2->pos.z = 0.0f;
        workP2->rot.x = workP2->rot.y = workP2->rot.z = 0.0f;
        workP2->scale.x = workP2->scale.y = workP2->scale.z = 1.0f;
        workP2->vel.x = workP2->vel.y = workP2->vel.z = 0.0f;
    }
    return obj;
}

/* The object manager moves active coins and emits their landing particles or coin flash. */
void MBCapsuleCoinEffUpdate(OMOBJ *obj)
{
    CAPEFFCOINWORK *workP;
    HuVecF posTemp;
    HuVecF velTemp;
    GXColor colorTemp;
    GXColor color1;
    GXColor color2;
    GXColor color3;
    float speed;
    float randF;
    float angle;
    float angleX;
    float alpha;
    int i;
    int j;

    workP = obj->data;
    if (MBKillCheck()
        || capsuleCoinEffObj[workP->objIdx] == (OMOBJ *)-1) {
        for (i = 0; i < 128; i++, workP++) {
            if (workP->modelId >= 0) {
                MBCoinMdlNumDec(workP->modelId);
            }
            workP->modelId = -1;
        }
        workP = obj->data;
        capsuleCoinEffObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    for (i = 0; i < 128; i++, workP++) {
        if (!workP->activeF) {
            continue;
        }
        PSVECAdd(&workP->pos, &workP->vel, &workP->pos);
        workP->vel.y -= workP->gravity;
        workP->vel.y *= 0.95f;
        workP->rot.y += workP->rotSpeed;
        MBCoinMdlPosSetV(workP->modelId, &workP->pos);
        MBCoinMdlRotSetV(workP->modelId, &workP->rot);
        MBCoinMdlScaleSetV(workP->modelId, &workP->scale);
        if (workP->mode == 0) {
            workP->fade = workP->fade - workP->fadeStep;
            speed = 1.0f - workP->fade;
            alpha = MBCosDeg(90.0f * (speed * speed));
            MBCoinMdlAlphaSet(workP->modelId, alpha);
        }
        if (++workP->time > workP->timeMax
            || (workP->vel.y < 0.0f
                && workP->pos.y < workP->maxY)) {
            workP->activeF = FALSE;
            if (workP->modelId >= 0) {
                MBCoinMdlNumDec(workP->modelId);
            }
            workP->modelId = -1;
            switch (workP->mode) {
            case 1: {
                HuVecF pos;
                HuVecF vel;
                GXColor *colorP;
                HuVecF *velP;
                HuVecF *posP;
                float cosAngleX1;
                float sinAngle;
                float cosAngleX2;
                float cosAngle;
                float sinAngleX;

                for (j = 0, angle = 0.0f; j < 16; j++) {
                    angle += 22.5f * (1.0f + MBCapsuleEffRandF());
                    posTemp = workP->pos;
                    speed = 2.5f * (1.0f + MBCapsuleEffRandF());
                    angleX = 45.0f - (90.0f * MBCapsuleEffRandF());
                    cosAngleX1 = MBCosDeg(angleX);
                    sinAngle = MBSinDeg(angle);
                    velTemp.x = speed * (sinAngle * cosAngleX1);
                    cosAngleX2 = MBCosDeg(angleX);
                    cosAngle = MBCosDeg(angle);
                    velTemp.y = speed * (cosAngle * cosAngleX2);
                    sinAngleX = MBSinDeg(angleX);
                    velTemp.z = speed * sinAngleX;
                    randF = MBCapsuleEffRandF();
                    colorTemp.r = 192.0f + (63.0f * randF);
                    colorTemp.g = 192.0f + (63.0f * randF);
                    colorTemp.b = 64.0f + (63.0f * randF);
                    colorTemp.a = 192.0f + (63.0f * MBCapsuleEffRandF());
                    if (workP->glowObj) {
                        color1 = colorTemp;
                        colorP = &color1;
                        vel = velTemp;
                        velP = &vel;
                        pos = posTemp;
                        posP = &pos;
                        MBCapsuleGlowEffAdd(workP->glowObj, posP, velP,
                            (int)(60.0f * (1.0f + (0.5f *
                                MBCapsuleEffRandF()))),
                            100.0f * (0.3f + (0.1f *
                                MBCapsuleEffRandF())), 0.0f, 0.0f, colorP);
                    }
                }
                break;
            }

            case 2: {
                HuVecF pos;
                HuVecF vel;
                GXColor *colorP;
                HuVecF *velP;
                HuVecF *posP;
                float cosAngleX1;
                float sinAngle;
                float cosAngleX2;
                float cosAngle;
                float sinAngleX;

                for (j = 0, angle = 0.0f; j < 32; j++) {
                    angle += 22.5f * (1.0f + MBCapsuleEffRandF());
                    posTemp = workP->pos;
                    speed = 2.5f * (1.0f + MBCapsuleEffRandF());
                    angleX = 45.0f - (90.0f * MBCapsuleEffRandF());
                    cosAngleX1 = MBCosDeg(angleX);
                    sinAngle = MBSinDeg(angle);
                    velTemp.x = speed * (sinAngle * cosAngleX1);
                    cosAngleX2 = MBCosDeg(angleX);
                    cosAngle = MBCosDeg(angle);
                    velTemp.y = speed * (cosAngle * cosAngleX2);
                    sinAngleX = MBSinDeg(angleX);
                    velTemp.z = speed * sinAngleX;
                    randF = MBCapsuleEffRandF();
                    colorTemp.r = 192.0f + (63.0f * randF);
                    colorTemp.g = 192.0f + (63.0f * randF);
                    colorTemp.b = 64.0f + (63.0f * randF);
                    colorTemp.a = 192.0f + (63.0f * MBCapsuleEffRandF());
                    if (workP->glowObj) {
                        color2 = colorTemp;
                        colorP = &color2;
                        vel = velTemp;
                        velP = &vel;
                        pos = posTemp;
                        posP = &pos;
                        MBCapsuleGlowEffAdd(workP->glowObj, posP, velP,
                            (int)(60.0f * (1.0f + (0.5f *
                                MBCapsuleEffRandF()))),
                            100.0f * (0.3f + (0.1f *
                                MBCapsuleEffRandF())), 0.0f, 0.0f, colorP);
                    }
                }
                break;
            }

            case 3: {
                HuVecF pos;
                HuVecF vel;
                GXColor *colorP;
                HuVecF *velP;
                HuVecF *posP;
                float cosAngleX1;
                float sinAngle;
                float cosAngleX2;
                float cosAngle;
                float sinAngleX;

                for (j = 0, angle = 0.0f; j < 16; j++) {
                    angle += 22.5f * (1.0f + MBCapsuleEffRandF());
                    posTemp = workP->pos;
                    speed = 50.0f * (1.0f + (0.2f * MBCapsuleEffRandF()));
                    angleX = -(75.0f + (15.0f * MBCapsuleEffRandF()));
                    cosAngleX1 = MBCosDeg(angleX);
                    sinAngle = MBSinDeg(angle);
                    velTemp.x = speed * (sinAngle * cosAngleX1);
                    cosAngleX2 = MBCosDeg(angleX);
                    cosAngle = MBCosDeg(angle);
                    velTemp.y = speed * (cosAngle * cosAngleX2);
                    sinAngleX = MBSinDeg(angleX);
                    velTemp.z = speed * sinAngleX;
                    randF = MBCapsuleEffRandF();
                    colorTemp.r = 192.0f + (63.0f * randF);
                    colorTemp.g = 192.0f + (63.0f * randF);
                    colorTemp.b = 64.0f + (63.0f * randF);
                    colorTemp.a = 192.0f + (63.0f * MBCapsuleEffRandF());
                    if (workP->glowObj) {
                        color3 = colorTemp;
                        colorP = &color3;
                        vel = velTemp;
                        velP = &vel;
                        pos = posTemp;
                        posP = &pos;
                        MBCapsuleGlowEffAdd(workP->glowObj, posP, velP, 6,
                            100.0f * (0.3f + (0.1f *
                                MBCapsuleEffRandF())), 0.0f,
                            CAPEVENT_GRAVITY * (1.0f / 3.0f), colorP);
                    }
                }
                break;
            }

            case 4:
                posTemp = workP->pos;
                posTemp.y -= 50.0f;
                MBCoinCollectEffCreate(&posTemp);
                break;
            }
        }
    }
}

/* Capsule event cleanup marks the coin pool for release on its next object-manager update. */
void MBCapsuleCoinEffKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleCoinEffObj[i] == obj) {
            break;
        }
    }
    capsuleCoinEffObj[i] = (OMOBJ *)-1;
}

/* Capsule event scripts use this count to wait until every temporary coin has finished. */
int MBCapsuleCoinEffNumGet(OMOBJ *obj)
{
    int i;
    CAPEFFCOINWORK *workP;
    int objIdx;
    int count;

    count = 0;
    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleCoinEffObj[objIdx] == obj) {
            break;
        }
    }
    workP = obj->data;
    for (i = 0; i < 128; i++, workP++) {
        if (workP->activeF) {
            count++;
        }
    }
    return count;
}

/* Capsule events launch one coin from pos with velocity, scale, gravity and a frame lifetime. */
int MBCapsuleCoinEffAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel, float scale,
    float gravity, int time, int arg)
{
    CAPEFFCOINWORK *workP;
    int i;
    int coinNo;

    for (i = 0; i < 8; i++) {
        if (capsuleCoinEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    coinNo = 0;
    while (coinNo < 128) {
        if (workP->activeF == 0) {
            break;
        }
        coinNo++;
        workP++;
    }
    if (coinNo >= 128) {
        return -1;
    }
    workP->activeF = 1;
    workP->mode = arg;
    workP->timeMax = time;
    workP->time = 0;
    workP->gravity = gravity;
    workP->maxY = -1e6f;
    workP->fade = 1.0f;
    workP->fadeStep = 1.0f / (float)time;
    workP->pos = *pos;
    workP->rot.y = 360.0f * MBCapsuleEffRandF();
    workP->rot.x = 30.0f * (-0.5f + MBCapsuleEffRandF());
    workP->rot.z = 0.0f;
    workP->scale.x = workP->scale.y = workP->scale.z = scale;
    workP->vel = *vel;
    workP->rotSpeed = 10.0f * (-0.5f + MBCapsuleEffRandF());
    workP->modelId = MBCoinObjCreate2();
    MBCoinMdlPosSetV(workP->modelId, &workP->pos);
    MBCoinMdlRotSetV(workP->modelId, &workP->rot);
    MBCoinMdlScaleSetV(workP->modelId, &workP->scale);
    return coinNo;
}

/* Coin event callers set the height below which a falling coin can be retired. */
BOOL MBCapsuleCoinEffMaxYSet(OMOBJ *obj, int coinNo, float maxY)
{
    CAPEFFCOINWORK *workP;
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleCoinEffObj[i] == obj) {
            break;
        }
    }
    workP = obj->data;
    workP = &workP[coinNo];
    workP->maxY = maxY;
    return TRUE;
}

/* Capsule events launch a radial burst of coins from the supplied board position. */
void MBCapsuleCoinShardEffAdd(OMOBJ *obj, HuVecF *pos, int num)
{
    HuVecF pos2;
    HuVecF vel;
    s16 angleRand;
    float angleRandF;
    s16 angleXRand;
    float angleXRandF;
    s16 speedRand;
    float speedRandF;
    float cosAngleX1;
    float sinAngle;
    float cosAngleX2;
    float cosAngle;
    float sinAngleX;
    float angle;
    float angleX;
    float speed;
    int i;

    CAP_EFF_RAND_NEXT();
    angleRand = MBCapsuleEffData[MBCapsuleEffNum];
    angleRandF = (float)angleRand * (1.0f / 32767.0f);
    angle = 360.0f * angleRandF;
    for (i = 0; i < num; i++) {
        angle += 360.0f * (1.0f / (float)num);
        pos2 = *pos;
        pos2.y += 100.0f;
        CAP_EFF_RAND_NEXT();
        angleXRand = MBCapsuleEffData[MBCapsuleEffNum];
        angleXRandF = (float)angleXRand * (1.0f / 32767.0f);
        angleX = 65.0f + (15.0f * angleXRandF);
        CAP_EFF_RAND_NEXT();
        speedRand = MBCapsuleEffData[MBCapsuleEffNum];
        speedRandF = (float)speedRand * (1.0f / 32767.0f);
        speed = 20.0f * (0.8f + (0.4f * speedRandF));
        cosAngleX1 = MBCosDeg(angleX);
        sinAngle = MBSinDeg(angle);
        vel.x = speed * (sinAngle * cosAngleX1);
        cosAngleX2 = MBCosDeg(angleX);
        cosAngle = MBCosDeg(angle);
        vel.z = speed * (cosAngle * cosAngleX2);
        sinAngleX = MBSinDeg(angleX);
        vel.y = speed * sinAngleX;
        MBCapsuleCoinEffAdd(obj, &pos2, &vel, 0.75f, CAPEVENT_GRAVITY / 12.0f, 30, 0);
    }
}

/* Coin events attach one glow-particle effect to every coin in this pool. */
void MBCapsuleCoinGlowSet(OMOBJ *obj, OMOBJ *glowObj)
{
    CAPEFFCOINWORK *workP;
    int objIdx;
    int i;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleCoinEffObj[objIdx] == obj) {
            break;
        }
    }
    workP = obj->data;
    for (i = 0; i < 128; i++, workP++) {
        workP->glowObj = glowObj;
    }
}

/* Capsule events award coins with the falling-coin effect and no award-message hook. */
void MBCapsuleCoinAddExec(
    OMOBJ *obj, int playerNo, int coinNum, BOOL highF)
{
    CapsuleCoinAddExec(obj, playerNo, coinNum, highF, NULL);
}

/* Capsule coin rewards rain coins onto the player, wait for them, then show the award. */
static void CapsuleCoinAddExec(OMOBJ *obj, int playerNo, int coinNum, BOOL highF,
    void (*hook)(void))
{
    HuVecF playerPos;
    HuVecF pos;
    HuVecF vel;
    float maxY;
    int delay;
    int i;
    int coinNo;
    void (*hookP)(void);

    if (coinNum <= 0) {
        return;
    }
    if (coinNum <= 5) {
        delay = 5;
    } else if (coinNum <= 10) {
        delay = 3;
    } else if (coinNum <= 20) {
        delay = 2;
    } else {
        delay = 1;
    }
    for (i = 0; i < coinNum; i++) {
        MBPlayerPosGet(playerNo, &playerPos);
        pos = playerPos;
        if (highF) {
            pos.y += 600.0f;
        } else {
            pos.y += 300.0f;
        }
        pos.x += 0.5f * (100.0f * (-0.5f +
            MBCapsuleEffRandF()));
        vel.x = vel.y = vel.z = 0.0f;
        coinNo = MBCapsuleCoinEffAdd(obj, &pos, &vel, 0.75f, 4.9f, 30, 4);
        if (coinNo >= 0) {
            int objNo;
            CAPEFFCOINWORK *workP;

            maxY = 150.0f + playerPos.y;
            for (objNo = 0; objNo < 8; objNo++) {
                if (capsuleCoinEffObj[objNo] == obj) {
                    break;
                }
            }
            workP = obj->data;
            workP += coinNo;
            workP->maxY = maxY;
        }
        HuPrcSleep(delay);
    }
    while (MBCapsuleCoinEffNumGet(obj) > 0) {
        HuPrcVSleep();
    }
    if (hook != NULL) {
        hookP = hook;
        hookP();
    }
    MBCoinAddProcExec(0, playerNo, coinNum, coinNum, FALSE, FALSE, FALSE, FALSE);
    MBCapsuleCoinDispExec(playerNo, coinNum, TRUE, TRUE);
}

/* Capsule events create this manager for coins that travel to a player or screen target. */
OMOBJ *MBCapsuleCoinManCreate(void)
{
    CAPCOINMANWORK *workP;
    OMOBJ *obj;
    void *workData;
    CAPCOINMANWORK *workBase;
    HU3D_MODEL *modelP;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    int objIdx;
    int i;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleCoinManObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleCoinManObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleCoinManUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP,
        64 * sizeof(CAPCOINMANWORK), 0x10000000);
    memset(workBase = workP = obj->data = workData, 0,
        64 * sizeof(CAPCOINMANWORK));
    workP->objIdx = objIdx;
    for (i = 0; i < 64; i++, workP++) {
        workP->modelId = -1;
        workP->activeF = 0;
        workP->screenSpaceF = 1;
        workP->playerNo = -1;
        workP->coinNum = 0;
        workP->time = 0;
        workP->timeMax = 0;
        workP->arcHeight = 0.0f;
        workP->pos.x = workP->pos.y = workP->pos.z = 0.0f;
        workP->targetPos.x = workP->targetPos.y = workP->targetPos.z = 0.0f;
    }
    return obj;
}

/* Moves managed coins toward their targets and awards positive values when their timers end.
 * The coins are retired before an interpolation weight of 1 is rendered. */
void MBCapsuleCoinManUpdate(OMOBJ *obj)
{
    CAPCOINMANWORK *workP;
    HuVecF pos;
    HuVecF pos3D;
    float weight;
    float sinValue;
    int i;

    workP = obj->data;
    if (MBKillCheck()
        || capsuleCoinManObj[workP->objIdx] == (OMOBJ *)-1) {
        for (i = 0; i < 64; i++, workP++) {
            if (workP->modelId >= 0) {
                MBCoinMdlNumDec((s16)workP->modelId);
            }
            workP->modelId = -1;
        }
        workP = obj->data;
        capsuleCoinManObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    for (i = 0; i < 64; i++, workP++) {
        if (workP->activeF) {
            weight = (float)workP->time / (float)workP->timeMax;
            MBCapsuleVecChase(weight, &workP->pos, &workP->targetPos, &pos);
            if (workP->arcHeight) {
                sinValue = MBSinDeg(180.0f * weight);
                pos.y += workP->arcHeight * sinValue;
            }
            if (workP->screenSpaceF) {
                Hu3D2Dto3D(&pos, 1, &pos3D);
                MBCoinMdlPosSetV((s16)workP->modelId, &pos3D);
            } else {
                MBCoinMdlPosSetV((s16)workP->modelId, &pos);
            }
            if (++workP->time >= workP->timeMax) {
                MBCoinMdlNumDec((s16)workP->modelId);
                workP->modelId = -1;
                workP->activeF = FALSE;
                if (workP->playerNo != -1 && workP->coinNum > 0) {
                    MBPlayerCoinAdd(workP->playerNo, workP->coinNum);
                    if (!workP->screenSpaceF) {
                        MBPlayerPosGet(workP->playerNo, &pos);
                        pos.y += 50.0f;
                        MBCoinCollectEffCreate(&pos);
                    }
                }
            }
        }
    }
}

/* Capsule event cleanup marks managed coins for release on the next object-manager update. */
void MBCapsuleCoinManKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleCoinManObj[i] == obj) {
            break;
        }
    }
    capsuleCoinManObj[i] = (OMOBJ *)-1;
}

/* Capsule event scripts use this count to wait for managed coin animations. */
int MBCapsuleCoinManNumGet(OMOBJ *obj)
{
    CAPCOINMANWORK *workP;
    int objIdx;
    int i;
    int count;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleCoinManObj[objIdx] == obj) {
            break;
        }
    }
    workP = obj->data;
    i = 0;
    count = 0;
    for (; i < 64; i++, workP++) {
        if (workP->activeF) {
            count++;
        }
    }
    return count;
}

/* Capsule events create a managed coin with a target, player award and travel duration. */
int MBCapsuleCoinManObjAdd(OMOBJ *obj, HuVecF *pos, HuVecF *targetPos,
    float scale, float arcHeight, int timeMax, int playerNo, int coinNum,
    int screenSpaceF)
{
    CAPCOINMANWORK *workP;
    int objIdx;
    int workNo;
    float angle;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleCoinManObj[objIdx] == obj) {
            break;
        }
    }
    workP = obj->data;
    workNo = 0;
    for (; workNo < 64; workNo++, workP++) {
        if (!workP->activeF) {
            break;
        }
    }
    if (workNo >= 64) {
        return -1;
    }
    workP->activeF = TRUE;
    workP->screenSpaceF = screenSpaceF;
    workP->playerNo = playerNo;
    workP->coinNum = coinNum;
    workP->time = 0;
    workP->timeMax = timeMax;
    workP->arcHeight = arcHeight;
    workP->pos = *pos;
    workP->targetPos = *targetPos;
    workP->modelId = MBCoinObjCreate2();
    MBCoinMdlPosSetV((s16)workP->modelId, &workP->pos);
    angle = 360.0f * MBCapsuleEffRandF();
    MBCoinMdlRotSet((s16)workP->modelId,
        50.0f * (-0.5f + MBCapsuleEffRandF()), angle, 0.0f);
    MBCoinMdlScaleSet((s16)workP->modelId, scale, scale, scale);
    return workNo;
}

/* Starts a coin on a mode-selected, player-independent screen-space route with randomized
 * target X, duration and arc height. At timer expiry, positive coinNum is awarded when
 * playerNo is not -1. */
int MBCapsuleCoinManAdd2(OMOBJ *obj, int mode, int playerNo, int coinNum)
{
    CAPCOINMANWORK *workP;
    int workNo;
    int objIdx;
    int result;
    int time;
    HuVecF pos;
    HuVecF targetPos;
    float arcHeight;
    float angle;

    if (mode == 0) {
        pos.x = 80.0f;
        pos.y = 240.0f;
        pos.z = 1000.0f;
        targetPos.x = 496.0f;
        targetPos.y = 240.0f;
        targetPos.z = 1000.0f;
        targetPos.x += 25.0f * (0.5f - MBCapsuleEffRandF());
    } else {
        pos.x = 396.0f;
        pos.y = 240.0f;
        pos.z = 1000.0f;
        targetPos.x = 180.0f;
        targetPos.y = 240.0f;
        targetPos.z = 1000.0f;
        targetPos.x += 25.0f * (0.5f - MBCapsuleEffRandF());
    }
    time = (int)(30.0f * (1.0f
        + (0.3f * MBCapsuleEffRandF())));
    arcHeight = -75.0f + (1.0f
        + (0.35f * MBCapsuleEffRandF()));
    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleCoinManObj[objIdx] == obj) {
            break;
        }
    }
    workP = obj->data;
    workNo = 0;
    for (; workNo < 64; workNo++, workP++) {
        if (!workP->activeF) {
            break;
        }
    }
    if (workNo >= 64) {
        result = -1;
    } else {
        workP->activeF = TRUE;
        workP->screenSpaceF = TRUE;
        workP->playerNo = playerNo;
        workP->coinNum = coinNum;
        workP->time = 0;
        workP->timeMax = time;
        workP->arcHeight = arcHeight;
        workP->pos = pos;
        workP->targetPos = targetPos;
        workP->modelId = MBCoinObjCreate2();
        MBCoinMdlPosSetV((s16)workP->modelId, &workP->pos);
        angle = 360.0f * MBCapsuleEffRandF();
        MBCoinMdlRotSet((s16)workP->modelId,
            50.0f * (-0.5f + MBCapsuleEffRandF()), angle, 0.0f);
        MBCoinMdlScaleSet((s16)workP->modelId, 0.3f, 0.3f, 0.3f);
        result = workNo;
    }
    if (result != -1) {
        return coinNum;
    } else {
        return 0;
    }
}

/* Capsule events animate a coin from from to to. At timer expiry, positive coinNum is awarded
 * when playerNo is not -1. */
int MBCapsuleCoinManAdd(OMOBJ *obj, HuVecF *from, HuVecF *to,
    int playerNo, BOOL coinNum)
{
    CAPCOINMANWORK *workP;
    int workNo;
    int objIdx;
    int result;
    int time;
    float arcHeight;
    float angle;

    time = (int)(60.0f * (0.3f
        + (0.05f * MBCapsuleEffRandF())));
    arcHeight = 100.0f * (2.0f
        + (0.5f * MBCapsuleEffRandF()));

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleCoinManObj[objIdx] == obj) {
            break;
        }
    }
    workP = obj->data;
    workNo = 0;
    for (; workNo < 64; workNo++, workP++) {
        if (!workP->activeF) {
            break;
        }
    }
    if (workNo >= 64) {
        result = -1;
    } else {
        workP->activeF = TRUE;
        workP->screenSpaceF = 0;
        workP->playerNo = playerNo;
        workP->coinNum = coinNum;
        workP->time = 0;
        workP->timeMax = time;
        workP->arcHeight = arcHeight;
        workP->pos = *from;
        workP->targetPos = *to;
        workP->modelId = MBCoinObjCreate2();
        MBCoinMdlPosSetV((s16)workP->modelId, &workP->pos);
        angle = 360.0f * MBCapsuleEffRandF();
        MBCoinMdlRotSet((s16)workP->modelId,
            50.0f * (-0.5f + MBCapsuleEffRandF()),
            angle, 0.0f);
        MBCoinMdlScaleSet((s16)workP->modelId, 1.0f, 1.0f, 1.0f);
        result = workNo;
    }
    if (result != -1) {
        return coinNum;
    } else {
        return 0;
    }
}

/* Capsule events create this manager for stars that travel to the screen or a player. */
OMOBJ *MBCapsuleStarManCreate(void)
{
    CAPSTARMANWORK *workP;
    OMOBJ *obj;
    void *workData;
    CAPSTARMANWORK *workBase;
    HU3D_MODEL *modelP;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    int objIdx;
    int i;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleStarManObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleStarManObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleStarManUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP,
        3 * sizeof(CAPSTARMANWORK), 0x10000000);
    memset(workBase = workP = obj->data = workData, 0,
        3 * sizeof(CAPSTARMANWORK));
    workP->objIdx = objIdx;
    for (i = 0; i < 3; i++, workP++) {
        workP->modelId = MBStarObjCreate();
        MBStarObjDispSet(workP->modelId, FALSE);
        workP->activeF = 0;
        workP->screenSpaceF = 0;
        workP->playerNo = -1;
        workP->starNum = 0;
        workP->time = 0;
        workP->timeMax = 0;
        workP->arcHeight = 0.0f;
        workP->pos.x = workP->pos.y = workP->pos.z = 0.0f;
        workP->targetPos.x = workP->targetPos.y = workP->targetPos.z = 0.0f;
    }
    return obj;
}

/* Moves managed stars toward their targets and awards positive values when their timers end.
 * The stars are hidden before an interpolation weight of 1 is rendered. */
void MBCapsuleStarManUpdate(OMOBJ *obj)
{
    CAPSTARMANWORK *workP;
    HuVecF pos;
    HuVecF pos3D;
    float sinWeight;
    float weight;
    int i;

    workP = obj->data;
    if (MBKillCheck()
        || capsuleStarManObj[workP->objIdx] == (OMOBJ *)-1) {
        for (i = 0; i < 3; i++, workP++) {
            if (workP->modelId != -1) {
                MBStarObjKill(workP->modelId);
            }
        }
        workP = obj->data;
        capsuleStarManObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    for (i = 0; i < 3; i++, workP++) {
        if (workP->activeF && workP->modelId != -1) {
            weight = (float)workP->time / (float)workP->timeMax;
            PSVECSubtract(&workP->targetPos, &workP->pos, &pos);
            PSVECScale(&pos, &pos, weight);
            PSVECAdd(&workP->pos, &pos, &pos);
            if (workP->arcHeight) {
                sinWeight = MBSinDeg(180.0f * weight);
                pos.y += workP->arcHeight * sinWeight;
            }
            if (workP->screenSpaceF) {
                Hu3D2Dto3D(&pos, 1, &pos3D);
                MBStarObjPosSetV(workP->modelId, &pos3D);
            } else {
                MBStarObjPosSetV(workP->modelId, &pos);
            }
            if (++workP->time >= workP->timeMax) {
                MBStarObjDispSet(workP->modelId, FALSE);
                workP->activeF = FALSE;
                if (workP->playerNo != -1 && workP->starNum > 0) {
                    if (!workP->screenSpaceF) {
                        MBPlayerPosGet(workP->playerNo, &pos);
                        pos.y += 50.0f;
                        MBCoinCollectEffCreate(&pos);
                    }
                    MBPlayerStarAdd(workP->playerNo, workP->starNum);
                }
            }
        }
    }
}

/* Capsule event cleanup marks managed stars for release on their next object-manager update. */
void MBCapsuleStarManKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleStarManObj[i] == obj) {
            break;
        }
    }
    capsuleStarManObj[i] = (OMOBJ *)-1;
}

/* Capsule event scripts use this count to wait for every managed star animation. */
int MBCapsuleStarManNumGet(OMOBJ *obj)
{
    CAPSTARMANWORK *workP;
    int objIdx;
    int i;
    int count;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleStarManObj[objIdx] == obj) {
            break;
        }
    }
    workP = obj->data;
    i = 0;
    count = 0;
    for (; i < 3; i++, workP++) {
        if (workP->activeF) {
            count++;
        }
    }
    return count;
}

/* Capsule events place one traveling star with its destination, duration and award. */
int MBCapsuleStarManObjAdd(OMOBJ *obj, HuVecF *pos, HuVecF *targetPos,
    float scale, float arcHeight, int timeMax, int playerNo, int starNum,
    int screenSpaceF)
{
    CAPSTARMANWORK *workP;
    int objIdx;
    int workNo;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleStarManObj[objIdx] == obj) {
            break;
        }
    }
    workP = obj->data;
    workNo = 0;
    for (; workNo < 3; workNo++, workP++) {
        if (!workP->activeF) {
            break;
        }
    }
    if (workNo >= 3) {
        return -1;
    }
    workP->activeF = TRUE;
    workP->screenSpaceF = screenSpaceF;
    workP->playerNo = playerNo;
    workP->starNum = starNum;
    workP->time = 0;
    workP->timeMax = timeMax;
    workP->arcHeight = arcHeight;
    workP->pos = *pos;
    workP->targetPos = *targetPos;
    MBStarObjDispSet(workP->modelId, TRUE);
    MBStarObjPosSetV(workP->modelId, &workP->pos);
    MBStarObjScaleSet(workP->modelId, scale, scale, scale);
    return workNo;
}

/* Starts a star on a mode-selected, player-independent screen-space route with randomized
 * target X, duration and arc height. At timer expiry, positive starNum is awarded when
 * playerNo is not -1. */
int MBCapsuleStarManAdd2(OMOBJ *obj, int mode, int playerNo, int starNum)
{
    CAPSTARMANWORK *workP;
    int workNo;
    int objIdx;
    int result;
    int time;
    HuVecF pos;
    HuVecF targetPos;
    float arcHeight;

    if (mode == 0) {
        pos.x = 80.0f;
        pos.y = 240.0f;
        pos.z = 1000.0f;
        targetPos.x = 496.0f;
        targetPos.y = 240.0f;
        targetPos.z = 1000.0f;
        targetPos.x += 25.0f * (0.5f - MBCapsuleEffRandF());
    } else {
        pos.x = 396.0f;
        pos.y = 240.0f;
        pos.z = 1000.0f;
        targetPos.x = 180.0f;
        targetPos.y = 240.0f;
        targetPos.z = 1000.0f;
        targetPos.x += 25.0f * (0.5f - MBCapsuleEffRandF());
    }
    time = (int)(30.0f * (1.0f
        + (0.3f * MBCapsuleEffRandF())));
    arcHeight = -75.0f + (1.0f
        + (0.35f * MBCapsuleEffRandF()));
    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleStarManObj[objIdx] == obj) {
            break;
        }
    }
    workP = obj->data;
    workNo = 0;
    for (; workNo < 3; workNo++, workP++) {
        if (!workP->activeF) {
            break;
        }
    }
    if (workNo >= 3) {
        result = -1;
    } else {
        workP->activeF = TRUE;
        workP->screenSpaceF = TRUE;
        workP->playerNo = playerNo;
        workP->starNum = starNum;
        workP->time = 0;
        workP->timeMax = time;
        workP->arcHeight = arcHeight;
        workP->pos = pos;
        workP->targetPos = targetPos;
        MBStarObjDispSet(workP->modelId, TRUE);
        MBStarObjPosSetV(workP->modelId, &workP->pos);
        MBStarObjScaleSet(workP->modelId, 0.15f, 0.15f, 0.15f);
        result = workNo;
    }
    if (result != -1) {
        return starNum;
    } else {
        return 0;
    }
}

/* Starts a star traveling from from toward to. At timer expiry, starNum supplies the award amount
 * only when it is positive and playerNo is not -1. */
int MBCapsuleStarManAdd(OMOBJ *obj, HuVecF *from, HuVecF *to,
    int playerNo, BOOL starNum)
{
    CAPSTARMANWORK *workP;
    int workNo;
    int objIdx;
    int result;
    int time;
    float arcHeight;

    time = (int)(60.0f * (0.3f
        + (0.05f * MBCapsuleEffRandF())));
    arcHeight = 100.0f * (2.0f
        + (0.5f * MBCapsuleEffRandF()));

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleStarManObj[objIdx] == obj) {
            break;
        }
    }
    workP = obj->data;
    workNo = 0;
    for (; workNo < 3; workNo++, workP++) {
        if (!workP->activeF) {
            break;
        }
    }
    if (workNo >= 3) {
        result = -1;
    } else {
        workP->activeF = TRUE;
        workP->screenSpaceF = 0;
        workP->playerNo = playerNo;
        workP->starNum = starNum;
        workP->time = 0;
        workP->timeMax = time;
        workP->arcHeight = arcHeight;
        workP->pos = *from;
        workP->targetPos = *to;
        MBStarObjDispSet(workP->modelId, TRUE);
        MBStarObjPosSetV(workP->modelId, &workP->pos);
        MBStarObjScaleSet(workP->modelId, 1.0f, 1.0f, 1.0f);
        result = workNo;
    }
    if (result != -1) {
        return starNum;
    } else {
        return 0;
    }
}

/* Capsule-loss events create this pool to animate the colored marks that leave a capsule. */
OMOBJ *MBCapsuleLoseEffCreate(void)
{
    CAPEFFCAPLOSEWORK *workP;
    OMOBJ *obj;
    void *workData;
    int objIdx;
    int i;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleLoseEffObj[objIdx] == NULL) {
            break;
        }
    }
    obj = capsuleLoseEffObj[objIdx] =
        omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
            MBCapsuleLoseEffUpdate);
    workData = HuMemDirectMallocNum(HEAP_HEAP,
        6 * sizeof(CAPEFFCAPLOSEWORK), 0x10000000);
    obj->data = workData;
    workP = workData;
    memset(workP, 0, 6 * sizeof(CAPEFFCAPLOSEWORK));
    workP->objIdx = objIdx;
    for (i = 0; i < 6; i++, workP++) {
        workP->activeF = 0;
        workP->colorObjId = -1;
        workP->capsuleNo = -1;
        workP->_unk10 = -1;
        workP->_unk14 = 0;
        workP->time = 0;
        workP->pos.x = workP->pos.y = workP->pos.z = 0.0f;
        workP->vel.x = workP->vel.x = workP->vel.x = 0.0f;
    }
    return obj;
}

/* The object manager moves and fades active capsule-loss marks, then releases each one. */
void MBCapsuleLoseEffUpdate(OMOBJ *obj)
{
    CAPEFFCAPLOSEWORK *workP;
    int i;

    workP = obj->data;
    if (MBKillCheck()
        || capsuleLoseEffObj[workP->objIdx] == (OMOBJ *)-1) {
        for (i = 0; i < 6; i++, workP++) {
            if (workP->colorObjId != -1) {
                MBCapsuleObjKill(workP->colorObjId);
            }
            workP->colorObjId = -1;
        }
        workP = obj->data;
        capsuleLoseEffObj[workP->objIdx] = NULL;
        omDelObjEx(MBObjMan, obj);
        return;
    }
    for (i = 0; i < 6; i++, workP++) {
        if (workP->activeF) {
            PSVECAdd(&workP->pos, &workP->vel, &workP->pos);
            workP->vel.y -= 4.9000006f;
            workP->vel.y *= 0.98f;
            workP->_unk14++;
            MBCapsuleObjPosSetV(workP->colorObjId, &workP->pos);
            MBCapsuleObjAlphaSet(workP->colorObjId, (u8)(255.0f
                - (255.0f * ((float)workP->_unk14
                / (float)workP->time))));
            if (workP->_unk14 >= workP->time) {
                if (workP->colorObjId != -1) {
                    MBCapsuleObjKill(workP->colorObjId);
                }
                workP->colorObjId = -1;
                workP->activeF = 0;
            }
        }
    }
}

/* Capsule event cleanup marks the loss effect for release on its next object-manager update. */
void MBCapsuleLoseEffKill(OMOBJ *obj)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (capsuleLoseEffObj[i] == obj) {
            break;
        }
    }
    capsuleLoseEffObj[i] = (OMOBJ *)-1;
}

/* Capsule events use this count to wait until all capsule-loss marks have faded. */
int MBCapsuleLoseEffNumGet(OMOBJ *obj)
{
    CAPEFFCAPLOSEWORK *workP;
    int objIdx;
    int i;
    int count;

    for (objIdx = 0; objIdx < 8; objIdx++) {
        if (capsuleLoseEffObj[objIdx] == obj) {
            break;
        }
    }
    workP = obj->data;
    i = 0;
    count = 0;
    for (; i < 6; i++, workP++) {
        if (workP->activeF) {
            count++;
        }
    }
    return count;
}

/* Creates a colored capsule marker in the first free slot with its movement, scale and lifetime;
 * returns the slot, or -1 when the pool is full. */
int MBCapsuleLoseEffObjAdd(OMOBJ *obj, HuVecF *pos, HuVecF *vel, float scale, int time,
    int capsuleNo)
{
    int objNo;
    CAPEFFCAPLOSEWORK *workP;
    int workNo;

    for (objNo = 0; objNo < 8; objNo++) {
        if (capsuleLoseEffObj[objNo] == obj) {
            break;
        }
    }
    workP = obj->data;
    workNo = 0;
    while (workNo < 6) {
        if (workP->activeF == 0) {
            break;
        }
        workNo++;
        workP++;
    }
    if (workNo >= 6) {
        return -1;
    }
    workP->activeF = 1;
    workP->colorObjId = MBCapsuleObjCreate(capsuleNo, TRUE);
    MBModelAttrSet(workP->colorObjId, ((1 << 30) | (1 << 0)));
    workP->capsuleNo = capsuleNo;
    workP->_unk10 = -1;
    workP->_unk14 = 0;
    workP->time = time;
    workP->pos = *pos;
    workP->vel = *vel;
    MBCapsuleObjPosSet(workP->colorObjId, pos->x, pos->y, pos->z);
    MBCapsuleObjScaleSet(workP->colorObjId, scale, scale, scale);
    MBCapsuleObjLayerSet(workP->colorObjId, 3);
    return workNo;
}

/* When a player loses capsules, the effect object throws out capsule markers. */
void MBCapsuleLoseEffAdd(OMOBJ *obj, int playerNo, int count, float radius)
{
    HuVecF playerPos;
    HuVecF pos;
    HuVecF vel;
    int capsuleNo;
    int i;
    int objNo;
    float sinAnglePos;
    float cosAnglePos;
    float cosAngleX1;
    float sinAngle;
    float cosAngleX2;
    float cosAngle;
    float sinAngleX;
    float angle;
    float speed;
    float angleX;

    for (objNo = 0; objNo < 8; objNo++) {
        if (capsuleLoseEffObj[objNo] == obj) {
            break;
        }
    }
    MBPlayerPosGet(playerNo, &playerPos);
    if (count > MBPlayerCapsuleMaxGet()) {
        count = MBPlayerCapsuleMaxGet();
    }
    angle = 360.0f * MBCapsuleEffRandF();
    for (i = 0; i < count; i++) {
        capsuleNo = MBPlayerCapsuleGet(playerNo, i);
        if (capsuleNo != -1) {
            int objNo2;
            CAPEFFCAPLOSEWORK *workP;
            int workNo;

            speed = 65.0f * (1.0f + (0.1f * MBCapsuleEffRandF()));
            angleX = 75.0f + (15.0f * MBCapsuleEffRandF());
            angle += (360.0f / (float)count) +
                (10.0f * MBCapsuleEffRandF());
            sinAnglePos = MBSinDeg(angle);
            pos.x = playerPos.x + (radius * sinAnglePos);
            cosAnglePos = MBCosDeg(angle);
            pos.z = playerPos.z + (radius * cosAnglePos);
            pos.y = playerPos.y;
            cosAngleX1 = MBCosDeg(angleX);
            sinAngle = MBSinDeg(angle);
            vel.x = speed * (sinAngle * cosAngleX1);
            cosAngleX2 = MBCosDeg(angleX);
            cosAngle = MBCosDeg(angle);
            vel.z = speed * (cosAngle * cosAngleX2);
            sinAngleX = MBSinDeg(angleX);
            vel.y = speed * sinAngleX;
            for (objNo2 = 0; objNo2 < 8; objNo2++) {
                if (capsuleLoseEffObj[objNo2] == obj) {
                    break;
                }
            }
            workP = obj->data;
            workNo = 0;
            while (workNo < 6) {
                if (workP->activeF == 0) {
                    break;
                }
                workNo++;
                workP++;
            }
            if (workNo < 6) {
                workP->activeF = 1;
                workP->colorObjId = MBCapsuleObjCreate(capsuleNo, TRUE);
                MBModelAttrSet(workP->colorObjId, ((1 << 30) | (1 << 0)));
                workP->capsuleNo = capsuleNo;
                workP->_unk10 = -1;
                workP->_unk14 = 0;
                workP->time = 30;
                workP->pos = pos;
                workP->vel = vel;
                MBCapsuleObjPosSet(workP->colorObjId, pos.x, pos.y, pos.z);
                MBCapsuleObjScaleSet(workP->colorObjId, 0.5f, 0.5f, 0.5f);
                MBCapsuleObjLayerSet(workP->colorObjId, 3);
            }
        }
    }
}

/* Starts one vacuum coin flight from pos toward the vacuum target. */
static void VacuumEffAdd(CAPVACUUMCOIN *coin, HuVecF *pos, float scale, float spread)
{
    HuVecF origin;
    HuVecF destination;
    HuVecF displacement;
    int i;
    float distance;

    origin = capsuleVacuumCoinPos[0];
    destination = capsuleVacuumCoinPos[1];
    coin->time = 0;
    coin->timeMax = 0;
    coin->delay = -1;
    coin->unk14 = 0;
    coin->prevPos = *pos;
    coin->pos = coin->prevPos;
    for (i = 0; i < 4; i++) {
        coin->history[i] = coin->pos;
    }
    coin->startPos = *pos;
    coin->endPos = destination;
    PSVECSubtract(&coin->endPos, &coin->startPos, &displacement);
    distance = PSVECMag(&displacement);
    PSVECScale(&displacement, &displacement, spread);
    coin->control.x = displacement.x + 0.2f *
        (distance * (-0.5f + MBCapsuleEffRandF()));
    coin->control.y = displacement.y + 0.2f *
        (distance * (-0.5f + MBCapsuleEffRandF()));
    coin->control.z = displacement.z + 0.2f *
        (distance * (-0.5f + MBCapsuleEffRandF()));
    PSVECAdd(&coin->control, &coin->startPos, &coin->control);
    PSVECSubtract(&coin->endPos, &coin->startPos, &displacement);
    coin->rotZ = 360.0f * MBCapsuleEffRandF();
    coin->spinSpeedSlope = 10.0f + 5.0f * MBCapsuleEffRandF();
    coin->startDrift = PSVECMag(&displacement);
    coin->spiralRadius = 0.35f * coin->startDrift + 100.0f *
        (1.0f + MBCapsuleEffRandF());
    coin->scale = 1.0f;
    if (scale <= 0.0f) {
        scale = 0.01f;
    }
    coin->timeMax = coin->startDrift / (50.0f * scale);
    if (coin->timeMax < 1) {
        coin->timeMax = 1;
    }
}

/* Blends the curved flight with a shrinking spiral and keeps recent positions for trails. */
static void VacuumEffAdd2(CAPVACUUMCOIN *coin)
{
    Mtx rotation;
    HuVecF origin;
    HuVecF destination;
    HuVecF direction;
    HuVecF offset;
    HuVecF position;
    HuVecF curvePosition;
    HuVecF spiralPosition;
    float progress;
    float blend;
    int i;

    origin = capsuleVacuumCoinPos[0];
    destination = capsuleVacuumCoinPos[1];
    progress = (float)++coin->time / (float)coin->timeMax;
    coin->endPos = destination;
    MBCapsuleBezierGetV(progress, &coin->startPos.x, &coin->control.x,
        &coin->endPos.x, &curvePosition.x);
    PSVECSubtract(&destination, &origin, &direction);
    if (PSVECMag(&direction) > 0.0f) {
        PSVECNormalize(&direction, &direction);
    }
    PSVECScale(&direction, &direction, coin->startDrift * (0.3f * CapsuleCosDeg(90.0f * progress)));
    PSVECAdd(&origin, &direction, &spiralPosition);
    if ((coin->rotZ += coin->scale *
        (5.0f + progress * coin->spinSpeedSlope)) > 360.0f) {
        coin->rotZ -= 360.0f;
    }
    PSVECSubtract(&destination, &origin, &direction);
    mtxRot(rotation, 0.0f, 0.0f, 0.0f);
    offset.x = (1.0f - 0.9f * progress) * (coin->spiralRadius * CapsuleSinDeg(coin->rotZ));
    offset.y = 0.0f;
    offset.z = (1.0f - 0.9f * progress) * (coin->spiralRadius * CapsuleCosDeg(coin->rotZ));
    PSMTXMultVec(rotation, &offset, &offset);
    PSVECAdd(&spiralPosition, &offset, &spiralPosition);
    if (progress < 0.75f) {
        blend = 1.333333f * progress;
    } else {
        blend = 1.0f;
    }
    blend = CapsuleSinDeg(90.0f * blend);
    blend *= blend;
    position.x = curvePosition.x + blend * (spiralPosition.x - curvePosition.x);
    position.y = curvePosition.y + blend * (spiralPosition.y - curvePosition.y);
    position.z = curvePosition.z + blend * (spiralPosition.z - curvePosition.z);
    coin->prevPos = coin->pos;
    coin->pos = position;
    if (coin->unk14) {
        for (i = 2; i > 0; i--) {
            CapsuleVecCopy(&coin->history[i], &coin->history[i - 1]);
        }
        CapsuleVecCopy(&coin->history[0], &coin->pos);
    }
}

/* Creates the vacuum trail effect: 256 flights of three chained particles. */
void MBCapsuleVacuumEffCreate(void)
{
    static HuVecF vtxData[8] = {
        {-0.5f, 0.0f, 0.5f}, {0.5f, 0.0f, 0.5f}, {0.5f, 0.0f, -0.5f}, {-0.5f, 0.0f, -0.5f},
        {-0.5f, 0.5f, 0.0f}, {0.5f, 0.5f, 0.0f}, {0.5f, -0.5f, 0.0f}, {-0.5f, -0.5f, 0.0f}
    };
    CAPVACUUMEFFWORK *work;
    CAPVACUUMCOIN *coin;
    HU3D_MODEL *modelP;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    void *mem;
    void *coinMem;
    int i;

    CapsuleVacuumEffObj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, MBCapsuleVacuumEffUpdate);
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPVACUUMEFFWORK), 0x10000000);
    CapsuleVacuumEffObj->data = mem;
    work = mem;
    memset(work, 0, sizeof(CAPVACUUMEFFWORK));
    work->animP = HuSprAnimRead(HuDataSelHeapReadNum(DATANUM(0xf0000, 63), 0x10000000, HEAP_DATA));
    coinMem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPVACUUMCOIN) * 256, 0x10000000);
    work->coin = coinMem;
    coin = coinMem;
    memset(work->coin, 0, sizeof(CAPVACUUMCOIN) * 256);
    for (i = 0; i < 256; i++, coin++) {
        coin->idx = -1;
        coin->activeF = 0;
    }
    work->tpLvl = 1.0f;
    work->func = VacuumEffAdd2;
    work->modelId = CapsuleEffCreate(work->animP, 768);
    CapsuleEffDataSet(work->modelId, vtxData, NULL, 9);
    CapsuleEffGridSet(work->modelId, 3, 3, 1);
    Hu3DModelLayerSet(work->modelId, 5);
    modelP = &Hu3DData[work->modelId];
    particleP = modelP->hookData;
    particleP->renderFlags |= 0x5C;
}

/* Advances every active vacuum flight and lays its three particles along the trail. */
void MBCapsuleVacuumEffUpdate(OMOBJ *obj)
{
    CAPVACUUMEFFWORK *work;
    u8 prevAlpha;
    HU3D_MODEL *modelP;
    u8 curAlpha;
    u8 alpha;
    CAPEFFPARTICLESYSTEMWORK *particleP;
    HuVecF dir;
    HuVecF prevPos;
    HuVecF curPos;
    HuVecF prevRot;
    HuVecF curRot;
    float mag;
    float prevActive;
    float curActive;
    int j;
    CAPVACUUMCOIN *coin;
    int i;
    CAPEFFVACUUMPARTICLEWORK *particleWorkP;
    void *coinMem;

    if (MBKillCheck() || CapsuleVacuumEffObj == NULL) {
        work = obj->data;
        HuSprAnimKill(work->animP);
        Hu3DModelKill(work->modelId);
        coinMem = work->coin;
        HuMemDirectFree(coinMem);
        omDelObjEx(MBObjMan, obj);
        return;
    }
    work = CapsuleVacuumEffObj->data;
    coin = work->coin;
    modelP = &Hu3DData[work->modelId];
    particleP = modelP->hookData;
    particleWorkP = (CAPEFFVACUUMPARTICLEWORK *)particleP->data;
    prevPos.x = prevPos.y = prevPos.z = 0.0f;
    prevRot = prevPos;
    curRot = prevRot;
    curPos = curRot;
    for (i = 0; i < 256; i++, coin++) {
        i = i; // MATCH HACK
        if (coin->activeF == 0) {
            particleWorkP += 3;
            continue;
        }
        work->func(coin);
        if (coin->time >= coin->timeMax || --coin->delay == 0) {
            coin->idx = -1;
            coin->activeF = 0;
            for (j = 0; j < 3; j++, particleWorkP++) {
                particleWorkP->mode = 0;
            }
            continue;
        }
        alpha = particleWorkP->color.a + particleWorkP->fadeStep;
        particleWorkP->color.a = alpha;
        if (alpha > particleWorkP->fadeMax) {
            alpha = particleWorkP->fadeMax;
        }
        for (j = 0; j < 3; particleWorkP++, j++) {
            CapsuleVecCopy(&curPos, &particleWorkP->pos);
            CapsuleVecCopy(&curRot, &particleWorkP->rot);
            curActive = particleWorkP->active;
            curAlpha = particleWorkP->color.a;
            if (j == 0) {
                PSVECSubtract(&coin->history[j], &coin->history[j + 1], &dir);
                mag = PSVECMag(&dir);
                PSVECScale(&dir, &dir, 0.5f);
                PSVECAdd(&coin->history[j + 1], &dir, &particleWorkP->pos);
                MBCapsuleVecRotGet(&dir, &particleWorkP->rot);
                particleWorkP->color.a = (float)alpha * work->tpLvl;
            } else {
                CapsuleVecCopy(&particleWorkP->pos, &prevPos);
                CapsuleVecCopy(&particleWorkP->rot, &prevRot);
                particleWorkP->active = prevActive;
                particleWorkP->color.a = (float)prevAlpha * work->tpLvl;
            }
            CapsuleVecCopy(&prevPos, &curPos);
            CapsuleVecCopy(&prevRot, &curRot);
            prevActive = curActive;
            prevAlpha = curAlpha;
        }
    }
}

/* Marks the vacuum trail effect for release by its next update. */
void MBCapsuleVacuumEffKill(void)
{
    void *data;

    if (CapsuleVacuumEffObj != NULL) {
        data = CapsuleVacuumEffObj->data;
        CapsuleVacuumEffObj = NULL;
    }
}

/* Starts a vacuum flight at pos in the first free slot. */
void MBCapsuleVacuumEffAdd(HuVecF *pos, BOOL delayF)
{
    CAPVACUUMEFFWORK *work;
    CAPVACUUMCOIN *coin;
    CAPEFFVACUUMPARTICLEWORK *particleWorkP;
    CAPEFFVACUUMPARTICLEWORK *trailP;
    HU3D_MODEL *modelP;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *particleP;
    HuVecF dir;
    float mag;
    int i;
    int j;

    if (CapsuleVacuumEffObj == NULL) {
        return;
    }
    work = CapsuleVacuumEffObj->data;
    coin = work->coin;
    modelP = &Hu3DData[work->modelId];
    particleP = modelP->hookData;
    particleWorkP = particleP->data;
    for (i = 0; i < 256; i++, coin++, particleWorkP += 3) {
        if (coin->idx < 0) {
            break;
        }
    }
    if (i >= 256) {
        return;
    }
    VacuumEffAdd(coin, pos, 1.0f + MBCapsuleEffRandF(), 0.75f);
    coin->idx = i;
    coin->spiralRadius *= 1.0f + 0.2f * MBCapsuleEffRandF();
    coin->unk14 = 1;
    if (delayF) {
        coin->delay = 20;
    } else {
        coin->delay = -1;
    }
    coin->activeF = 1;
    particleWorkP->mode = 1;
    particleWorkP->active = 100.0f * (1.25f + 0.5f * MBCapsuleEffRandF());
    particleWorkP->sizeY = 0.5f;
    particleWorkP->pos = *pos;
    particleWorkP->pat = (frand() & 0x7FFF) % 3 * 3;
    particleWorkP->color.r = particleWorkP->color.g = particleWorkP->color.b = 255;
    particleWorkP->color.a = 0;
    particleWorkP->fadeMax = 64.0f + 64.0f * MBCapsuleEffRandF();
    particleWorkP->fadeStep = 8;
    PSVECSubtract(&capsuleVacuumCoinPos[0], pos, &dir);
    mag = sqrtf(dir.x * dir.x + dir.z * dir.z);
    particleWorkP->rot.x = 180.0 * (atan2(-dir.y, mag) / M_PI);
    particleWorkP->rot.y = 180.0 * (atan2(dir.x, dir.z) / M_PI);
    particleWorkP->rot.z = 0.0f;
    trailP = particleWorkP + 1;
    for (j = 1; j < 3; j++, trailP++) {
        trailP->mode = 1;
        trailP->active = particleWorkP->active;
        trailP->sizeY = particleWorkP->sizeY;
        CapsuleVecCopy(&trailP->pos, &particleWorkP->pos);
        CapsuleVecCopy(&trailP->rot, &particleWorkP->rot);
        trailP->pat = particleWorkP->pat + j;
        trailP->color.a = particleWorkP->color.a;
    }
}

/* Sets the transparency level of the vacuum effect. */
void MBCapsuleVacuumEffTPLvlSet(float tpLvl)
{
    CAPVACUUMEFFWORK *work;

    if (CapsuleVacuumEffObj != NULL) {
        work = CapsuleVacuumEffObj->data;
        work->tpLvl = tpLvl;
    }
}

void MBCapsuleVacuumCoinCreate(void)
{
    CAPVACUUMCOINWORK *work;
    CAPVACUUMCOIN *coin;
    void *mem;
    void *coinMem;
    int i;

    CapsuleVacuumCoinObj = omAddObjEx(MBObjMan, -0x8000, 0, 0, -1, MBCapsuleVacuumCoinUpdate);
    mem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPVACUUMCOINWORK), 0x10000000);
    CapsuleVacuumCoinObj->data = mem;
    work = mem;
    memset(work, 0, sizeof(CAPVACUUMCOINWORK));
    coinMem = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(CAPVACUUMCOIN) * 32, 0x10000000);
    work->coin = coinMem;
    coin = coinMem;
    memset(work->coin, 0, sizeof(CAPVACUUMCOIN) * 32);
    work->readyF = 0;
    for (i = 0; i < 32; i++, coin++) {
        coin->coinId = MBCoinObjCreate2();
        MBCoinMdlDispSet(coin->coinId, 0);
        coin->activeF = 0;
    }
    work->readyF = 1;
}

int MBCapsuleVacuumCoinReset(HuVecF *pos, BOOL delayF)
{
    CAPVACUUMCOINWORK *work;
    CAPVACUUMCOIN *coin;
    int i;

    if (CapsuleVacuumCoinObj == NULL) {
        return -1;
    }
    work = CapsuleVacuumCoinObj->data;
    coin = work->coin;
    for (i = 0; i < 32; i++, coin++) {
        if (coin->activeF == 0) {
            break;
        }
    }
    if (i >= 32) {
        return -1;
    }
    VacuumEffAdd(coin, pos, 1.0f, 0.5f);
    coin->scale = 0.5f + 0.5f * (MBRandMod(0x10000000) * (1.0f / (1 << 28)));
    if (delayF) {
        coin->delay = 15;
    }
    MBCoinMdlDispSet(coin->coinId, 1);
    coin->activeF = 1;
    coin->idx = i;
    coin->rot.x = 180.0f * (MBRandMod(0x10000000) * (1.0f / (1 << 28)));
    coin->rot.y = 180.0f * (MBRandMod(0x10000000) * (1.0f / (1 << 28)));
    coin->rot.z = 0.0f;
    MBCoinMdlPosSetV(coin->coinId, &coin->startPos);
    MBCoinMdlRotSetV(coin->coinId, &coin->rot);
    return i;
}

void MBCapsuleVacuumCoinUpdate(OMOBJ *obj)
{
    CAPVACUUMCOINWORK *work;
    CAPVACUUMCOIN *coin;
    int i;
    void *coinMem;

    if (MBKillCheck() || CapsuleVacuumCoinObj == NULL) {
        work = obj->data;
        coin = work->coin;
        for (i = 0; i < 32; i++, coin++) {
            MBCoinMdlNumDec(coin->coinId);
        }
        coinMem = work->coin;
        HuMemDirectFree(coinMem);
        omDelObjEx(MBObjMan, obj);
        return;
    }
    work = CapsuleVacuumCoinObj->data;
    coin = work->coin;
    if (work->readyF) {
        for (i = 0; i < 32; i++, coin++) {
            if (coin->activeF) {
                VacuumEffAdd2(coin);
                coin->rot.z = coin->rotZ;
                MBCoinMdlPosSetV(coin->coinId, &coin->pos);
                MBCoinMdlRotSetV(coin->coinId, &coin->rot);
                if (coin->time >= coin->timeMax || --coin->delay == 0) {
                    MBCoinMdlDispSet(coin->coinId, 0);
                    coin->activeF = 0;
                }
            }
        }
    }
}

/* Counts active vacuum coins. */
int MBCapsuleVacuumCoinNumGet(void)
{
    CAPVACUUMCOINWORK *work;
    int i;
    int num;
    CAPVACUUMCOIN *coin;

    if (CapsuleVacuumCoinObj == NULL) {
        return 0;
    }
    work = CapsuleVacuumCoinObj->data;
    coin = work->coin;
    for (i = 0, num = 0; i < 32; i++, coin++) {
        if (coin->activeF) {
            num++;
        }
    }
    return num;
}

void MBCapsuleVacuumCoinKill(void)
{
    CAPVACUUMCOINWORK *work;
    void *coinMem;

    if (CapsuleVacuumCoinObj != NULL) {
        work = CapsuleVacuumCoinObj->data;
        coinMem = work->coin;
        CapsuleVacuumCoinObj = NULL;
    }
}

void MBCapsuleVacuumCoinPosSet(HuVecF *start, HuVecF *end)
{
    capsuleVacuumCoinPos[0] = *start;
    capsuleVacuumCoinPos[1] = *end;
}

/* Capsule effect setup creates particle storage and indexed quads for a hook model. */
static s16 CapsuleEffCreate(ANIMDATA *animP, s16 max)
{
    CAPEFFPARTICLESYSTEMWORK *workP;
    CAPEFFGLOWPARTICLEWORK *particleP;
    s16 i;
    HuVec2f *st;
    HU3D_MODEL *modelP;
    HuVecF *vtx;
    s16 modelId;
    void *dlBuf;
    void *dlBegin;
    u32 workHeap;
    u32 particleHeap;
    u32 vertexHeap;
    u32 stHeap;
    u32 dlBufHeap;
    int dlSizeData;
    u32 dlDataHeap;
    void *workData;
    void *workBase;
    void *particleData;
    void *particleBase;
    void *vertexData;
    void *vertexBase;
    void *stData;
    void *stBase;
    void *dlBufData;
    void *dlBufBase;
    void *dlData;
    void *dlBase;

    modelId = Hu3DHookFuncCreate(CapsuleEffDraw);
    Hu3DModelCameraSet(modelId, (1 << 0));
    modelP = &Hu3DData[modelId];
    workHeap = modelP->mallocNo;
    workData = HuMemDirectMallocNum(2,
        sizeof(CAPEFFPARTICLESYSTEMWORK), workHeap);
    workBase = workData;
    modelP->hookData = workP = workBase;
    memset(workP, 0, sizeof(CAPEFFPARTICLESYSTEMWORK));
    workP->animP = animP;
    HuSprAnimLock(animP);
    workP->num = max;
    workP->renderBlendMode = 0;
    workP->renderFlags = 0;
    workP->_unk4C = 0;
    workP->_unk5C = 0;
    workP->_unk28 = 0;
    workP->_unk21 = 0;
    workP->_unk23[0] = 0;
    workP->_unk30 = 0;
    workP->mode = workP->phase = 0;
    workP->grid = NULL;
    workP->baseVtx = NULL;
    workP->gridNum = 16;
    workP->texBank = 0;

    particleHeap = modelP->mallocNo;
    particleData = HuMemDirectMallocNum(2,
        max * sizeof(CAPEFFGLOWPARTICLEWORK), particleHeap);
    particleBase = particleData;
    workP->data = particleP = particleBase;
    memset(particleP, 0, max * sizeof(CAPEFFGLOWPARTICLEWORK));
    for (i = 0; i < max; i++, particleP++) {
        particleP->mode = 0;
        particleP->active = 0.0f;
        particleP->sizeX = particleP->sizeY = particleP->sizeZ = 1.0f;
        particleP->rotX = particleP->rotY = particleP->angle = 0.0f;
        particleP->alpha = 0.0f;
        particleP->alphaMax = 1.0f;
        particleP->pos.x = 0.0f;
        particleP->pos.y = 0.0f;
        particleP->pos.z = 0.0f;
        particleP->color.r = particleP->color.g = particleP->color.b =
            particleP->color.a = 255;
        particleP->pat = 0;
    }
    vertexHeap = modelP->mallocNo;
    vertexData = HuMemDirectMallocNum(2,
        max * sizeof(HuVecF) * 4, vertexHeap);
    vertexBase = vertexData;
    workP->vertices = vtx = vertexBase;
    for (i = 0; i < max * 4; i++, vtx++) {
        vtx->x = vtx->y = vtx->z = 0.0f;
    }
    stHeap = modelP->mallocNo;
    stData = HuMemDirectMallocNum(2,
        max * sizeof(HuVec2f) * 4, stHeap);
    stBase = stData;
    workP->texCoords = st = stBase;
    for (i = 0; i < max; i++) {
        st->x = 0.0f;
        st->y = 0.0f;
        st++;
        st->x = 1.0f;
        st->y = 0.0f;
        st++;
        st->x = 1.0f;
        st->y = 1.0f;
        st++;
        st->x = 0.0f;
        st->y = 1.0f;
        st++;
    }

    dlBufHeap = modelP->mallocNo;
    dlBufData = HuMemDirectMallocNum(2,
        CAPEVENT_DISPLAY_LIST_SIZE, dlBufHeap);
    dlBufBase = dlBufData;
    dlBegin = dlBuf = dlBufBase;
    DCFlushRange(dlBuf, CAPEVENT_DISPLAY_LIST_SIZE);
    GXBeginDisplayList(dlBegin, CAPEVENT_DISPLAY_LIST_SIZE);
    GXBegin(GX_QUADS, GX_VTXFMT0, max * 4);
    for (i = 0; i < max; i++) {
        GXPosition1x16(i * 4);
        GXColor1x16(i);
        GXTexCoord1x16(i * 4);
        GXPosition1x16((i * 4) + 1);
        GXColor1x16(i);
        GXTexCoord1x16((i * 4) + 1);
        GXPosition1x16((i * 4) + 2);
        GXColor1x16(i);
        GXTexCoord1x16((i * 4) + 2);
        GXPosition1x16((i * 4) + 3);
        GXColor1x16(i);
        GXTexCoord1x16((i * 4) + 3);
    }
    GXEnd();
    workP->displayListSize = GXEndDisplayList();
    dlDataHeap = modelP->mallocNo;
    dlSizeData = workP->displayListSize;
    dlData = HuMemDirectMallocNum(2, dlSizeData, dlDataHeap);
    dlBase = dlData;
    workP->displayList = dlBase;
    memcpy(workP->displayList, dlBuf, workP->displayListSize);
    DCFlushRange(workP->displayList, workP->displayListSize);
    HuMemDirectFree(dlBuf);
    return modelId;
}

/* Creates a second particle model that shares the display list of an existing one. */
static s16 CapsuleEffLink(s16 srcModelId)
{
    CAPEFFPARTICLESYSTEMWORK *srcP;
    CAPEFFPARTICLESYSTEMWORK *workP;
    CAPEFFGLOWPARTICLEWORK *particleP;
    HU3D_MODEL *modelP;
    HU3D_MODEL *srcModelP;
    HuVec2f *st;
    HuVecF *vtx;
    s16 modelId;
    s16 i;
    int max;
    u32 workHeap;
    u32 particleHeap;
    u32 vertexHeap;
    u32 stHeap;
    void *workData;
    void *workBase;
    void *particleData;
    void *particleBase;
    void *vertexData;
    void *vertexBase;
    void *stData;
    void *stBase;

    srcModelP = &Hu3DData[srcModelId];
    srcP = srcModelP->hookData;
    modelId = Hu3DHookFuncCreate(srcModelP->hookFunc);
    Hu3DModelCameraSet(modelId, (1 << 0));
    modelP = &Hu3DData[modelId];
    workHeap = modelP->mallocNo;
    workData = HuMemDirectMallocNum(2,
        sizeof(CAPEFFPARTICLESYSTEMWORK), workHeap);
    workBase = workData;
    modelP->hookData = workP = workBase;
    memset(workP, 0, sizeof(CAPEFFPARTICLESYSTEMWORK));
    workP->animP = srcP->animP;
    workP->num = srcP->num;
    max = workP->num;
    workP->renderBlendMode = 0;
    workP->renderFlags = srcP->renderFlags;
    workP->_unk4C = 0;
    workP->_unk5C = 0;
    workP->_unk28 = 0;
    workP->_unk21 = 0;
    workP->_unk30 = 0;
    workP->mode = workP->phase = 0;
    workP->grid = srcP->grid;
    workP->baseVtx = srcP->baseVtx;
    workP->gridNum = srcP->gridNum;
    particleHeap = modelP->mallocNo;
    particleData = HuMemDirectMallocNum(2,
        max * sizeof(CAPEFFGLOWPARTICLEWORK), particleHeap);
    particleBase = particleData;
    workP->data = particleP = particleBase;
    for (i = 0; i < max; i++, particleP++) {
        particleP->mode = 0;
        particleP->active = 0.0f;
        particleP->rotX = particleP->rotY = particleP->angle = 0.0f;
        particleP->alpha = 0.0f;
        particleP->alphaMax = 1.0f;
        particleP->pos.x = 0.0f;
        particleP->pos.y = 0.0f;
        particleP->pos.z = 0.0f;
        particleP->color.r = particleP->color.g = particleP->color.b =
            particleP->color.a = 255;
        particleP->pat = 0;
    }
    vertexHeap = modelP->mallocNo;
    vertexData = HuMemDirectMallocNum(2,
        max * sizeof(HuVecF) * 4, vertexHeap);
    vertexBase = vertexData;
    workP->vertices = vtx = vertexBase;
    for (i = 0; i < max * 4; i++, vtx++) {
        vtx->x = vtx->y = vtx->z = 0.0f;
    }
    stHeap = modelP->mallocNo;
    stData = HuMemDirectMallocNum(2,
        max * sizeof(HuVec2f) * 4, stHeap);
    stBase = stData;
    workP->texCoords = st = stBase;
    for (i = 0; i < max; i++) {
        st->x = 0.0f;
        st->y = 0.0f;
        st++;
        st->x = 1.0f;
        st->y = 0.0f;
        st++;
        st->x = 1.0f;
        st->y = 1.0f;
        st++;
        st->x = 0.0f;
        st->y = 1.0f;
        st++;
    }
    workP->displayListSize = srcP->displayListSize;
    workP->displayList = srcP->displayList;
    return modelId;
}

static void CapsuleEffDraw(HU3D_MODEL *modelP, Mtx *mtx)
{
    static HuVec2f baseSTQuarter[] = {{0,0},{0.25f,0},{0.25f,0.25f},{0,0.25f}};
    static HuVec2f baseST[] = {{0,0},{1,0},{1,1},{0,1}};
    CAPEFFPARTICLESYSTEMWORK *workP;
    CAPEFFGLOWPARTICLEWORK *particleP;
    HuVecF *vertexP;
    HuVec2f *stP;
    Mtx mtxInv;
    union {
        Mtx mtx;
        ROMtx romtx;
    } basePosMtx;
    s16 patX;
    s16 patY;
    s16 dataFmt;
    s16 i;
    s16 j;

    workP = modelP->hookData;
    /* Keep a particle model from advancing its display state twice in one frame. */
    if (workP->_unk2C == GlobalCounter && !shadowModelDrawF) {
        return;
    }
    if (workP->_unk5C && workP->_unk5C != modelP) {
        CapsuleEffDraw(workP->_unk5C, mtx);
    }
    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0,
        GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    if (shadowModelDrawF) {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ONE, GX_CC_ZERO, GX_CC_ZERO,
            GX_CC_ZERO);
        GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
    } else {
        dataFmt = workP->animP->bmp->dataFmt & 0xF;
        if (dataFmt == 7 || dataFmt == 8) {
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ONE, GX_CC_RASC,
                GX_CC_ZERO);
        } else {
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC,
                GX_CC_ZERO);
        }
        if (workP->renderFlags & CAPEVENT_PARTICLE_ATTR_ZWRITE_OFF) {
            GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);
        } else if (modelP->attr & (1 << 1)) {
            /* This hook enables depth writes when the model's ZWRITE_OFF attribute is set. */
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
        } else {
            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        }
    }
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA,
        GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1,
        GX_TRUE, GX_TEVPREV);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX,
        GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_NONE);
    HuSprTexLoad(workP->animP, workP->texBank, GX_TEXMAP0, GX_CLAMP, GX_CLAMP,
        GX_LINEAR);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    switch (workP->renderBlendMode) {
        case 0:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA,
                GX_BL_INVSRCALPHA, GX_LO_NOOP);
            break;
        case 1:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE,
                GX_LO_NOOP);
            break;
        case 2:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVSRCALPHA,
                GX_LO_NOOP);
            break;
    }
    if (workP->renderFlags & CAPEVENT_PARTICLE_ATTR_NO_CULL) {
        GXSetCullMode(GX_CULL_NONE);
    } else {
        GXSetCullMode(GX_CULL_BACK);
    }
    if (HmfInverseMtxF3X3(*mtx, mtxInv) == FALSE) {
        PSMTXIdentity(mtxInv);
    }
    PSMTXReorder(mtxInv, basePosMtx.romtx);
    if (workP->_unk4C) {
        CAPEFFPARTICLEHOOK hook = workP->_unk4C;

        hook(modelP, workP, *mtx);
    }

    particleP = workP->data;
    vertexP = workP->vertices;
    stP = workP->texCoords;
    if (workP->renderFlags & CAPEVENT_PARTICLE_ATTR_IDENTITY_VIEW) {
        PSMTXIdentity(mtxInv);
        PSMTXIdentity(basePosMtx.mtx);
    }
    CapsuleEffUpdate(workP, workP->vertices, mtxInv, 1.0f);

    particleP = workP->data;
    stP = workP->texCoords;
    if (!(workP->renderFlags & CAPEVENT_PARTICLE_ATTR_FULL_TEXTURE_UV)) {
        if (workP->grid == NULL) {
            for (i = 0; i < workP->num; i++, particleP++) {
                patX = particleP->pat & 3;
                patY = (particleP->pat >> 2) & 3;
                for (j = 0; j < 4; j++, stP++) {
                    stP->x = (float)patX * 0.25f + baseSTQuarter[j].x;
                    stP->y = (float)patY * 0.25f + baseSTQuarter[j].y;
                }
            }
        } else {
            for (i = 0; i < workP->num; i++, particleP++) {
                for (j = 0; j < 4; j++, stP++) {
                    stP->x = workP->grid[(particleP->pat * 4) + j].x;
                    stP->y = workP->grid[(particleP->pat * 4) + j].y;
                }
            }
        }
    } else if (!(workP->renderFlags & CAPEVENT_PARTICLE_ATTR_UV_LOCKED)) {
        for (i = 0; i < workP->num; i++, particleP++) {
            for (j = 0; j < 4; j++, stP++) {
                stP->x = baseST[j].x;
                stP->y = baseST[j].y;
            }
        }
        workP->renderFlags |= CAPEVENT_PARTICLE_ATTR_UV_LOCKED;
    }
    if (workP->renderFlags & CAPEVENT_PARTICLE_ATTR_PASS2) {
        CapsuleEffUpdate(workP, workP->_unk48, mtxInv, 0.75f);
        DCFlushRangeNoSync(workP->_unk48, workP->num * sizeof(HuVecF) * 4);
    }
    DCFlushRangeNoSync(workP->vertices,
        workP->num * sizeof(HuVecF) * 4);
    DCFlushRangeNoSync(workP->texCoords,
        workP->num * sizeof(HuVec2f) * 4);
    DCFlushRangeNoSync(workP->data,
        workP->num * sizeof(CAPEFFGLOWPARTICLEWORK));
    PPCSync();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetArray(GX_VA_POS, workP->vertices, sizeof(HuVecF));
    GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetArray(GX_VA_CLR0, &workP->data->color,
        sizeof(CAPEFFGLOWPARTICLEWORK));
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX16);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetArray(GX_VA_TEX0, workP->texCoords, sizeof(HuVec2f));
    GXCallDisplayList(workP->displayList, workP->displayListSize);
    if (workP->renderFlags & CAPEVENT_PARTICLE_ATTR_PASS2) {
        switch (workP->renderBlendMode2) {
            case 0:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA,
                    GX_BL_INVSRCALPHA, GX_LO_NOOP);
                break;
            case 1:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE,
                    GX_LO_NOOP);
                break;
            case 2:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVSRCALPHA,
                    GX_LO_NOOP);
                break;
        }
        GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetArray(GX_VA_POS, workP->_unk48, sizeof(HuVecF));
        GXSetVtxDesc(GX_VA_CLR0, GX_INDEX16);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetArray(GX_VA_CLR0, &workP->data->color2,
            sizeof(CAPEFFGLOWPARTICLEWORK));
        GXCallDisplayList(workP->displayList, workP->displayListSize);
    }
}

/* Clears four consecutive vertices. */
static inline void CapsuleVtxClear(HuVecF *vtx)
{
    vtx->x = vtx->y = vtx->z = 0.0f;
    vtx++;
    vtx->x = vtx->y = vtx->z = 0.0f;
    vtx++;
    vtx->x = vtx->y = vtx->z = 0.0f;
    vtx++;
    vtx->x = vtx->y = vtx->z = 0.0f;
    vtx++;
}

/* The model render hook builds capsule particle vertices and draws their quads. */
/* Builds the four transformed quad corners of every live particle into the vertex buffer. */
static void CapsuleEffUpdate(CAPEFFPARTICLESYSTEMWORK *workP, HuVecF *vertexParam, Mtx mtxInv, float scale)
{
    static HuVecF basePos[] = {{-0.5f,0.5f,0.0f},{0.5f,0.5f,0.0f},{0.5f,-0.5f,0.0f},{-0.5f,-0.5f,0.0f}};
    Mtx particleMtx;
    HuVecF baseVtxOrig[4];
    HuVecF baseVtx[4];
    CAPEFFGLOWPARTICLEWORK *particleP;
    int i;
    HuVecF *vertexP;
    float sizeZ;
    float sizeY;
    float sizeX;

    particleP = workP->data;
    vertexP = vertexParam;
    if (workP->baseVtx == NULL) {
        baseVtxOrig[0] = basePos[0];
        baseVtxOrig[1] = basePos[1];
        baseVtxOrig[2] = basePos[2];
        baseVtxOrig[3] = basePos[3];
    } else {
        baseVtxOrig[0] = workP->baseVtx[0];
        baseVtxOrig[1] = workP->baseVtx[1];
        baseVtxOrig[2] = workP->baseVtx[2];
        baseVtxOrig[3] = workP->baseVtx[3];
    }
    PSVECScale(&baseVtxOrig[0], &baseVtxOrig[0], scale);
    PSVECScale(&baseVtxOrig[1], &baseVtxOrig[1], scale);
    PSVECScale(&baseVtxOrig[2], &baseVtxOrig[2], scale);
    PSVECScale(&baseVtxOrig[3], &baseVtxOrig[3], scale);
    baseVtx[0] = baseVtxOrig[0];
    baseVtx[1] = baseVtxOrig[1];
    baseVtx[2] = baseVtxOrig[2];
    baseVtx[3] = baseVtxOrig[3];
    if (workP->renderFlags & CAPEVENT_PARTICLE_ATTR_SCALE_XY) {
        for (i = 0; i < workP->num; i++, particleP++) {
            if (particleP->mode == 0) {
                CapsuleVtxClear(vertexP);
                vertexP += 4;
                continue;
            }
            sizeX = particleP->sizeX;
            sizeY = particleP->sizeY;
            sizeZ = particleP->sizeZ;
            baseVtx[0].x = baseVtxOrig[0].x * sizeX;
            baseVtx[0].y = baseVtxOrig[0].y * sizeY;
            baseVtx[0].z = baseVtxOrig[0].z * sizeZ;
            baseVtx[1].x = baseVtxOrig[1].x * sizeX;
            baseVtx[1].y = baseVtxOrig[1].y * sizeY;
            baseVtx[1].z = baseVtxOrig[1].z * sizeZ;
            baseVtx[2].x = baseVtxOrig[2].x * sizeX;
            baseVtx[2].y = baseVtxOrig[2].y * sizeY;
            baseVtx[2].z = baseVtxOrig[2].z * sizeZ;
            baseVtx[3].x = baseVtxOrig[3].x * sizeX;
            baseVtx[3].y = baseVtxOrig[3].y * sizeY;
            baseVtx[3].z = baseVtxOrig[3].z * sizeZ;
            PSVECScale(&baseVtx[0], &baseVtx[0], particleP->active);
            PSVECScale(&baseVtx[1], &baseVtx[1], particleP->active);
            PSVECScale(&baseVtx[2], &baseVtx[2], particleP->active);
            PSVECScale(&baseVtx[3], &baseVtx[3], particleP->active);
            mtxRot(particleMtx, particleP->rotX, particleP->rotY, particleP->angle);
            PSMTXConcat(mtxInv, particleMtx, particleMtx);
            particleMtx[0][3] = particleP->pos.x;
            particleMtx[1][3] = particleP->pos.y;
            particleMtx[2][3] = particleP->pos.z;
            PSMTXMultVecArray(particleMtx, baseVtx, vertexP, 4);
            vertexP += 4;
        }
    } else if (workP->renderFlags & CAPEVENT_PARTICLE_ATTR_ROTATE_3D) {
        for (i = 0; i < workP->num; i++, particleP++) {
            if (particleP->mode == 0) {
                CapsuleVtxClear(vertexP);
                vertexP += 4;
                continue;
            }
            PSVECScale(&baseVtxOrig[0], &baseVtx[0], particleP->active);
            PSVECScale(&baseVtxOrig[1], &baseVtx[1], particleP->active);
            PSVECScale(&baseVtxOrig[2], &baseVtx[2], particleP->active);
            PSVECScale(&baseVtxOrig[3], &baseVtx[3], particleP->active);
            mtxRot(particleMtx, particleP->rotX, particleP->rotY, particleP->angle);
            PSMTXConcat(mtxInv, particleMtx, particleMtx);
            particleMtx[0][3] = particleP->pos.x;
            particleMtx[1][3] = particleP->pos.y;
            particleMtx[2][3] = particleP->pos.z;
            PSMTXMultVecArray(particleMtx, baseVtx, vertexP, 4);
            vertexP += 4;
        }
    } else {
        for (i = 0; i < workP->num; i++, particleP++) {
            if (particleP->mode == 0) {
                CapsuleVtxClear(vertexP);
                vertexP += 4;
                continue;
            }
            PSVECScale(&baseVtxOrig[0], &baseVtx[0], particleP->active);
            PSVECScale(&baseVtxOrig[1], &baseVtx[1], particleP->active);
            PSVECScale(&baseVtxOrig[2], &baseVtx[2], particleP->active);
            PSVECScale(&baseVtxOrig[3], &baseVtx[3], particleP->active);
            if (!particleP->angle) {
                PSMTXCopy(mtxInv, particleMtx);
            } else {
                PSMTXRotRad(particleMtx, 'Z', particleP->angle);
                PSMTXConcat(mtxInv, particleMtx, particleMtx);
            }
            particleMtx[0][3] = particleP->pos.x;
            particleMtx[1][3] = particleP->pos.y;
            particleMtx[2][3] = particleP->pos.z;
            PSMTXMultVecArray(particleMtx, baseVtx, vertexP, 4);
            vertexP += 4;
        }
    }
}

/* Points a particle model at caller-supplied vertex data. */
static void CapsuleEffDataSet(s16 modelId, HuVecF *vtx, HuVec2f *grid, int gridNum)
{
    HU3D_MODEL *modelP;
    CAPEFFPARTICLESYSTEMWORK *workP;

    modelP = &Hu3DData[modelId];
    workP = modelP->hookData;
    workP->baseVtx = vtx;
    workP->grid = grid;
    workP->gridNum = gridNum;
}

/* Capsule particle setup maps each grid cell to four texture coordinates. */
static void CapsuleEffGridSet(s16 modelId, int xNum, int yNum, int mode)
{
    HU3D_MODEL *model;
    CAPEFFGLOWKINOKOPARTICLESYSTEMWORK *work;
    HuVec2f *grid;
    int mallocNo;
    void *gridData;
    HuVec2f *gridBase;
    float xStep;
    float yStep;
    int gridNum;
    int y;
    int x;

    if (xNum < 1) {
        xNum = 1;
    }
    if (yNum < 1) {
        yNum = 1;
    }
    gridNum = xNum * yNum;
    xStep = 1.0f / (float)xNum;
    yStep = 1.0f / (float)yNum;
    model = &Hu3DData[modelId];
    work = model->hookData;
    work->gridNum = gridNum;
    mallocNo = model->mallocNo;
    gridData = HuMemDirectMallocNum(2,
        gridNum * sizeof(HuVec2f) * 4, mallocNo);
    gridBase = gridData;
    work->grid = grid = gridBase;
    memset(grid, 0, gridNum * sizeof(HuVec2f) * 4);
    for (y = 0; y < yNum; y++) {
        for (x = 0; x < xNum; x++) {
            /* Nonzero mode swaps the X/Y loop indices but keeps their original step sizes.
             * Rectangular grids can therefore produce texture coordinates beyond 1. */
            if (mode) {
                grid->x = (float)y * xStep;
                grid->y = (float)x * yStep;
                grid++;
                grid->x = (float)(y + 1) * xStep;
                grid->y = (float)x * yStep;
                grid++;
                grid->x = (float)(y + 1) * xStep;
                grid->y = (float)(x + 1) * yStep;
                grid++;
                grid->x = (float)y * xStep;
                grid->y = (float)(x + 1) * yStep;
                grid++;
            } else {
                grid->x = (float)x * xStep;
                grid->y = (float)y * yStep;
                grid++;
                grid->x = (float)(x + 1) * xStep;
                grid->y = (float)y * yStep;
                grid++;
                grid->x = (float)(x + 1) * xStep;
                grid->y = (float)(y + 1) * yStep;
                grid++;
                grid->x = (float)x * xStep;
                grid->y = (float)(y + 1) * yStep;
                grid++;
            }
        }
    }
}

/* Allocates the second vertex buffer used by the extra render pass of a particle model. */
static void CapsuleEffVertexCreate(s16 modelId)
{
    HU3D_MODEL *modelP;
    CAPEFFPARTICLESYSTEMWORK *workP;
    int size;
    u32 heap;
    void *data;
    void *base;

    modelP = &Hu3DData[modelId];
    workP = modelP->hookData;
    heap = modelP->mallocNo;
    size = workP->num * 12 * 4;
    data = HuMemDirectMallocNum(2, size, heap);
    base = data;
    workP->_unk48 = base;
    memset(workP->_unk48, 0, workP->num * 12 * 4);
    workP->renderFlags |= 0x80;
    workP->renderBlendMode = 0;
    workP->renderBlendMode2 = 1;
}

/* Capsule effect setup selects a color from the seven-color palette by index. */
void MBCapsuleEffColorSet(GXColor *color, int colorNo)
{
    if (colorNo < 0) {
        colorNo *= -1;
    }
    *color = ev_CapsuleRandomColorTbl[colorNo % 7];
}

/* Capsule events use this to wait until a player's motion transition has ended. */
BOOL MBCapsulePlayerMotShiftCheck(int playerNo)
{
    int mbModelId;
    HU3D_MODELID modelId;

    mbModelId = MBPlayerModelGet(playerNo);
    modelId = MBModelIDGet(mbModelId);
    if (Hu3DMotionShiftIDGet(modelId) == -1) {
        return TRUE;
    }
    return FALSE;
}

/* Sets a model motion directly or with an 8-frame blend; blended playback waits for the shift and
 * non-looping end, while direct non-looping playback always sleeps once and repeats only while the
 * end check is true. */
void MBCapsulePlayerMotShiftSet(
    int modelId, int motionNo, u32 attr, BOOL shiftF)
{
    if (shiftF) {
        MBMotionShiftSet(modelId, motionNo, 0.0f, 8.0f, attr);
        if (attr & ((1 << 30) | (1 << 0))) {
            do {
                HuPrcVSleep();
            } while (MBMotionShiftIDGet(modelId) != -1);
        } else {
            do {
                HuPrcVSleep();
            } while (MBMotionShiftIDGet(modelId) != -1);
            do {
                HuPrcVSleep();
            } while (!MBMotionEndCheck(modelId));
        }
    } else {
        MBMotionSet(modelId, motionNo, attr);
        if (!(attr & ((1 << 30) | (1 << 0)))) {
            do {
                HuPrcVSleep();
            } while (MBMotionEndCheck(modelId));
        }
    }
}

/* Sets a player's motion directly or with an 8-frame blend; blended playback waits for the shift
 * and non-looping end, while direct non-looping playback always sleeps once and repeats only while
 * the end check is true. */
void MBCapsulePlayerMotShiftWait(
    int playerNo, int motionNo, u32 attr, BOOL shiftF)
{
    int objId;

    objId = MBPlayerModelGet(playerNo);
    if (shiftF) {
        MBPlayerMotionShiftSet(playerNo, motionNo, 0.0f, 8.0f, attr);
        if (attr & ((1 << 30) | (1 << 0))) {
            do {
                HuPrcVSleep();
            } while (MBMotionShiftIDGet(objId) != -1);
        } else {
            do {
                HuPrcVSleep();
            } while (MBMotionShiftIDGet(objId) != -1);
            do {
                HuPrcVSleep();
            } while (!MBMotionEndCheck(objId));
        }
    } else {
        MBPlayerMotionSet(playerNo, motionNo, attr);
        if (!(attr & ((1 << 30) | (1 << 0)))) {
            do {
                HuPrcVSleep();
            } while (MBMotionEndCheck(objId));
        }
    }
}

/* Starts a board-model motion and queues its successor. time counts updates that meet the
 * completion check; nextShiftF picks a blended or direct switch to the successor. */
void MBCapsuleModelMotionSet(int modelId, int time, int motNo, int nextMotNo,
    u32 attr, u32 nextAttr, BOOL shiftF, BOOL nextShiftF)
{
    OMOBJ *obj;
    CAPMODELMOTIONWORK *work;
    int i;

    for (i = 0; i < 16; i++) {
        if (capsuleModelMotionObj[i] == NULL) {
            break;
        }
    }
    obj = capsuleModelMotionObj[i] = omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
        MBCapsuleModelMotionUpdate);
    work = obj->data = HuMemDirectMallocNum(
        HEAP_HEAP, sizeof(CAPMODELMOTIONWORK), 0x10000000);
    memset(work, 0, sizeof(CAPMODELMOTIONWORK));
    work->modelId = modelId;
    work->time = time;
    work->motNo = motNo;
    work->nextMotNo = nextMotNo;
    work->attr = attr;
    work->nextAttr = nextAttr;
    work->shiftF = shiftF;
    work->nextShiftF = nextShiftF;
    if (shiftF) {
        MBMotionShiftSet((s16)modelId, motNo, 0.0f, 8.0f, attr);
    } else {
        MBMotionSet((s16)modelId, motNo, attr);
    }
}

/* The object manager checks an engine-model motion and starts its queued successor. */
void MBCapsuleModelMotionUpdate(OMOBJ *obj)
{
    CAPMODELMOTIONWORK *work = obj->data;
    BOOL done = FALSE;
    int i;

    if (MBKillCheck()) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (work->attr & ((1 << 30) | (1 << 0))) {
        if (MBMotionShiftIDGet((s16)work->modelId) == -1) {
            float maxTime = MBMotionMaxTimeGet((s16)work->modelId);

            if (MBMotionTimeGet((s16)work->modelId) + 1.0f >= maxTime) {
                done = TRUE;
            }
        }
        if (MBMotionShiftIDGet((s16)work->modelId) == -1) {
            if (work->motNo != MBMotionGet((s16)work->modelId)) {
                done = TRUE;
            }
        }
    } else {
        if (MBMotionShiftIDGet((s16)work->modelId) == -1) {
            if (MBMotionEndCheck((s16)work->modelId)) {
                done = TRUE;
            }
        }
        if (MBMotionShiftIDGet((s16)work->modelId) == -1) {
            if (work->motNo != MBMotionGet((s16)work->modelId)) {
                done = TRUE;
            }
        }
    }
    if (done && --work->time <= 0) {
        if (work->nextShiftF) {
            MBMotionShiftSet((s16)work->modelId, work->nextMotNo, 0.0f, 8.0f, work->nextAttr);
        } else {
            MBMotionSet((s16)work->modelId, work->nextMotNo, work->nextAttr);
        }
        for (i = 0; i < 16; i++) {
            if (capsuleModelMotionObj[i] == obj) {
                capsuleModelMotionObj[i] = NULL;
            }
        }
        omDelObjEx(MBObjMan, obj);
    }
}

/* Starts a player motion after delay updates (at once if not positive) and queues its successor.
 * time counts updates that meet the completion check. */
static inline void CapsulePlayerMotionAdd(int playerNo, int time, int delay, int motNo, int nextMotNo,
    u32 attr, int unk1C, BOOL shiftF, u32 nextAttr)
{
    OMOBJ *obj;
    CAPPLAYERMOTIONWORK *work;
    int i;

    for (i = 0; i < 8; i++) {
        if (capsulePlayerMotionObj[i] == NULL) {
            break;
        }
    }
    obj = capsulePlayerMotionObj[i] = omAddObjEx(MBObjMan, CAPEVENT_EFFECT_OBJ_PRIORITY, 0, 0, -1,
        MBCapsulePlayerMotionUpdate);
    work = obj->data = HuMemDirectMallocNum(
        HEAP_HEAP, sizeof(CAPPLAYERMOTIONWORK), 0x10000000);
    memset(work, 0, sizeof(CAPPLAYERMOTIONWORK));
    work->playerNo = playerNo;
    work->time = time;
    work->delay = delay;
    work->motNo = motNo;
    work->nextMotNo = nextMotNo;
    work->attr = attr;
    work->unk1C = unk1C;
    work->shiftF = shiftF;
    work->nextAttr = nextAttr;
    if (work->delay <= 0) {
        if (shiftF) {
            MBPlayerMotionShiftSet(playerNo, motNo, 0.0f, 8.0f, attr);
        } else {
            MBPlayerMotionSet(playerNo, motNo, attr);
        }
    }
}

void MBCapsulePlayerMotionSet(int playerNo, int time, int motNo, int nextMotNo,
    u32 attr, int unk1C, BOOL shiftF, u32 nextAttr)
{
    MBCapsulePlayerMotionSet2(playerNo, time, 0, motNo, nextMotNo, attr, unk1C, shiftF, nextAttr);
}

void MBCapsulePlayerMotionSet2(int playerNo, int time, int delay, int motNo, int nextMotNo,
    u32 attr, int unk1C, BOOL shiftF, u32 nextAttr)
{
    CapsulePlayerMotionAdd(playerNo, time, delay, motNo, nextMotNo, attr, unk1C, shiftF, nextAttr);
}

/* The object manager checks a player motion and starts its queued successor. */
void MBCapsulePlayerMotionUpdate(OMOBJ *obj)
{
    CAPPLAYERMOTIONWORK *work = obj->data;
    BOOL done = FALSE;
    int i;

    if (MBKillCheck()) {
        omDelObjEx(MBObjMan, obj);
        return;
    }
    if (work->delay > 0) {
        if (--work->delay <= 0) {
            if (work->shiftF) {
                MBPlayerMotionShiftSet(work->playerNo, work->motNo, 0.0f, 8.0f, work->attr);
            } else {
                MBPlayerMotionSet(work->playerNo, work->motNo, work->attr);
            }
        }
        return;
    }
    if (work->attr & ((1 << 30) | (1 << 0))) {
        if (MBMotionShiftIDGet(MBPlayerModelGet(work->playerNo)) == -1) {
            float maxTime = MBPlayerMotionMaxTimeGet(work->playerNo);

            if (1.0f + MBPlayerMotionTimeGet(work->playerNo) >= maxTime) {
                done = TRUE;
            }
        }
        if (MBMotionShiftIDGet(MBPlayerModelGet(work->playerNo)) == -1) {
            if (work->motNo != MBPlayerMotionBackupGet(work->playerNo)) {
                done = TRUE;
            }
        }
    } else {
        if (MBMotionShiftIDGet(MBPlayerModelGet(work->playerNo)) == -1) {
            if (MBPlayerMotionEndCheck(work->playerNo)) {
                done = TRUE;
            }
        }
        if (MBMotionShiftIDGet(MBPlayerModelGet(work->playerNo)) == -1) {
            if (work->motNo != MBPlayerMotionBackupGet(work->playerNo)) {
                done = TRUE;
            }
        }
    }
    if (done && --work->time <= 0) {
        if (work->nextAttr) {
            MBPlayerMotionShiftSet(work->playerNo, work->nextMotNo, 0.0f, 8.0f, work->nextAttr);
        } else {
            MBPlayerMotionSet(work->playerNo, work->nextMotNo, work->nextAttr);
        }
        for (i = 0; i < 8; i++) {
            if (capsulePlayerMotionObj[i] == obj) {
                capsulePlayerMotionObj[i] = NULL;
            }
        }
        omDelObjEx(MBObjMan, obj);
    }
}

/* Blends the model from its current pose into motNo (which supplies the end time), optionally
 * waiting for the blend and the motion to finish. */
void MBCapsulePlayerIdleWait(int modelId, int motNo, int nextMotNo, u32 attr, BOOL waitF)
{
    int curMot;
    int curTime;
    int maxTime;

    curMot = MBMotionGet(modelId);
    curTime = MBMotionTimeGet(modelId);
    MBMotionSet(modelId, motNo, 0);
    maxTime = MBMotionMaxTimeGet(modelId);
    MBMotionSet(modelId, curMot, 0);
    MBMotionTimeSet(modelId, curTime);
    MBMotionShiftSet(modelId, motNo, maxTime, 8.0f, 0x40000004);
    if (waitF) {
        while (MBMotionShiftIDGet(modelId) != -1) {
            HuPrcVSleep();
        }
        while (!MBMotionEndCheck(modelId)) {
            HuPrcVSleep();
        }
        if (nextMotNo >= 0) {
            MBMotionShiftSet(modelId, nextMotNo, 0.0f, 8.0f, attr);
        }
    }
}

void MBCapsulePlayerWinPlay(int playerNo, int teamF, int motLoadF)
{
    MBCapsulePlayerWinPlay2(playerNo, teamF, motLoadF, 1);
}

void MBCapsulePlayerLosePlay(int playerNo, int teamF, int motLoadF)
{
    MBCapsulePlayerLosePlay2(playerNo, teamF, motLoadF, 1);
}

void MBCapsulePlayerWinPlay2(int playerNo, int teamF, int motLoadF, int waitF)
{
    CAPSULE_PLAYER_WINLOSE(playerNo, teamF, motLoadF, waitF, 9, 0x201);
}

void MBCapsulePlayerLosePlay2(int playerNo, int teamF, int motLoadF, int waitF)
{
    CAPSULE_PLAYER_WINLOSE(playerNo, teamF, motLoadF, waitF, 10, 0x207);
}

/* Capsule event scenes set every player idle, then wait for all motion shifts. */
void MBCapsulePlayerIdleSet(void)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        MBPlayerMotIdleSet(i);
    }
    while (TRUE) {
        for (i = 0; i < MBPlayerNum; i++) {
            if (!MBCapsulePlayerMotShiftCheck(i)) {
                break;
            }
        }
        HuPrcVSleep();
        if (i >= MBPlayerNum) {
            break;
        }
    }
}

/* A capsule event turns a player to the requested angle and waits for the turn. */
void MBCapsulePlayerRotate(int playerNo, float angle)
{
    MBPlayerRotateStart(playerNo, angle, 15);
    while (MBPlayerRotateCheck(playerNo) == FALSE) {
        HuPrcVSleep();
    }
}

int MBCapsulePlayerSquishSet(int *playerNo, int masuId)
{
    return MBCapsulePlayerSquishVibrateSet(playerNo, masuId, FALSE);
}

/* Poses every player on the space at frame 20 of motion 10 and freezes playback. voiceF
 * optionally suppresses the character voice for motion 46. */
int MBCapsulePlayerSquishVibrateSet(int *out, int masuId, BOOL voiceF)
{
    int playerNoWork[8];
    int i;
    int playerNum = 0;

    if (out == NULL) {
        out = playerNoWork;
    }
    for (i = 0; i < MBPlayerNum; i++) {
        if (masuId == GwPlayer[i].masuId) {
            out[playerNum++] = i;
        }
    }
    for (i = 0; i < playerNum; i++) {
        MBPlayerCommonMotionCreate(out[i], 14);
        if (voiceF) {
            CharMotionVoiceOnSet(GwPlayer[out[i]].charNo, 33, FALSE);
        }
        MBPlayerMotionSet(out[i], 14, 0);
        MBPlayerMotionTimeSet(out[i], 20.0f);
        MBPlayerMotionSpeedSet(out[i], 0.0f);
    }
    return playerNum;
}

/* Capsule stun scenes wait for the hit pose, then both supported types loop motion 6. */
void MBCapsulePlayerStunSet(int *playerNo, int playerNum, int waitTime)
{
    int i;

    for (i = 0; i < playerNum; i++) {
        MBPlayerMotionSpeedSet(playerNo[i], 1.0f);
    }
    for (i = 0; i < playerNum; i++) {
        MBPlayerCommonMotionCreate(playerNo[i], 11);
        HuPrcVSleep();
    }
    i = 0;
    do {
        HuPrcVSleep();
        for (i = 0; i < playerNum; i++) {
            if (!MBPlayerMotionEndCheck(playerNo[i])) {
                break;
            }
        }
    } while (i < playerNum);
    for (i = 0; i < playerNum; i++) {
        MBPlayerMotionShiftSet(playerNo[i], 11, 0.0f, 8.0f, ((1 << 30) | (1 << 0)));
        CharMotionVoiceOnSet(GwPlayer[playerNo[i]].charNo, 33, TRUE);
    }
    i = 0;
    do {
        HuPrcVSleep();
        for (i = 0; i < playerNum; i++) {
            if (!MBCapsulePlayerMotShiftCheck(playerNo[i])) {
                break;
            }
        }
    } while (i < playerNum);
    HuPrcSleep(waitTime);
    for (i = 0; i < playerNum; i++) {
        MBPlayerMotionShiftSet(playerNo[i], 1, 0.0f, 8.0f, ((1 << 30) | (1 << 0)));
    }
    i = 0;
    do {
        HuPrcVSleep();
        for (i = 0; i < playerNum; i++) {
            if (!MBCapsulePlayerMotShiftCheck(playerNo[i])) {
                break;
            }
        }
    } while (i < playerNum);
    for (i = 0; i < playerNum; i++) {
        MBPlayerCommonMotionKill(playerNo[i], 14);
        MBPlayerCommonMotionKill(playerNo[i], 11);
    }
}

/* When a capsule shocks a player, the other players on the same space play the hit pose before
 * the queued idle motion. */
void MBCapsulePlayerShockSet(int playerNo)
{
    int masuId;
    int i;

    masuId = GwPlayer[playerNo].masuId;
    for (i = 0; i < MBPlayerNum; i++) {
        if (i != playerNo && masuId == GwPlayer[i].masuId) {
            MBCapsulePlayerMotionSet2(i, 0, 0, 4, 1, 0, (1 << 30) | (1 << 0), TRUE, TRUE);
        }
    }
}

static void CameraViewSet(int playerNo, int viewNo)
{
    CameraViewSet2(playerNo, viewNo, 0);
}

/* Moves the board camera to the player's capsule view. camF picks the capsule offset view. */
static void CameraViewSet2(int playerNo, int viewNo, int camF)
{
    static HuVecF viewRot = {-33.0f, 0.0f, 0.0f};
    int view;

    if (GwSystem.playerMode < 6) {
        if (viewNo != -1) {
            view = viewNo;
        } else {
            view = MBCameraViewNoGet();
        }
        MBCameraSkipSet(1);
        switch (view) {
            case 0:
                if (!camF) {
                    MBCameraViewSet(playerNo, view);
                } else {
                    MBCameraPlayerViewSet(playerNo, &viewRot, &capsuleViewOfs, 1800.0f, -1.0f, 21);
                }
                break;
            case 1:
                if (!camF) {
                    MBCameraViewSet(playerNo, view);
                } else {
                    MBCameraPlayerViewSet(playerNo, &viewRot, &capsuleViewOfs, 2100.0f, -1.0f, 21);
                }
                break;
            case 2:
                if (!camF) {
                    MBCameraViewSet(playerNo, view);
                } else {
                    MBCameraPlayerViewSet(playerNo, &viewRot, &capsuleViewOfs, 3200.0f, -1.0f, 21);
                }
                break;
        }
        MBCameraMotionWait();
    }
}

static void CameraViewNextSet(int playerNo, int capsuleNo)
{
    switch (capsuleFunc[capsuleNo].cameraViewMode) {
        case 1:
            MBCameraPlayerViewNextSet(playerNo, 0);
            break;
        case 2:
            MBCameraPlayerViewNextSet(playerNo, 1);
            break;
    }
}

/* Shows or hides the status windows according to the capsule's status display mode. */
static void StatusDispReset(int playerNo, int capsuleNo)
{
    int j;

    playerNo = CapsuleGrpGet(playerNo);
    switch (capsuleFunc[capsuleNo].statusDispMode) {
        case 0:
            if (!MBCapsuleStatusDispCheck(playerNo)) {
                if (MBStatusDispGet(playerNo) != 0) {
                    MBCapsuleStatusDispSetAll(0, 1);
                    MBStatusDispFocusSet(playerNo, 1);
                    while (!MBStatusMoveCheck(playerNo)) {
                        HuPrcVSleep();
                    }
                } else {
                    for (j = 0; j < MBPlayerTurnNum; j++) {
                        if (j != playerNo) {
                            MBStatusDispFocusSet(j, 0);
                        }
                    }
                    do {
                        HuPrcVSleep();
                        for (j = 0; j < MBPlayerTurnNum; j++) {
                            if (!MBStatusMoveCheck(j)) {
                                break;
                            }
                        }
                    } while (j < MBPlayerTurnNum);
                }
            }
            break;
        case 1:
            MBCapsuleStatusDispSetAll(1, 0);
            break;
        case 2:
            MBCapsuleStatusDispSetAll(0, 0);
            break;
    }
}

/* Requests the type-selected rumble pattern for each player; omVibrate applies it only to human
 * players with rumble enabled while the wipe remains in its dummy state. */
void MBCapsuleVibrate(int type)
{
    int i;

    for (i = 0; i < MBPlayerTurnNum; i++) {
        switch (type) {
            case 0:
                omVibrate(i, 20, 4, 4);
                break;

            case 1:
                omVibrate(i, 20, 7, 3);
                break;

            case 2:
                omVibrate(i, 20, 20, 0);
                break;
        }
    }
}

BOOL MBCapsuleCullPlayerCheck(int playerNo)
{
    return MBCapsuleCullCheck(playerNo, 0);
}

/* Tests whether the player's projected board-space bounds reach the view.
 * Capsule throw and movement events use this before showing off-screen players. */
BOOL MBCapsuleCullCheck(int playerNo, int masuId)
{
    static float charSize[][2] = {
        { 100.0f, 175.0f },
        { 100.0f, 200.0f },
        { 110.0f, 220.0f },
        { 100.0f, 175.0f },
        { 175.0f, 175.0f },
        { 110.0f, 220.0f },
        { 200.0f, 260.0f },
        { 100.0f, 150.0f },
        { 175.0f, 175.0f },
        { 100.0f, 150.0f },
        { 100.0f, 175.0f },
        { 100.0f, 175.0f },
        { 150.0f, 125.0f },
        { 150.0f, 125.0f },
        { 150.0f, 125.0f },
    };
    static HuVecF pointEdge[] = {
        { 0.0f, 0.0f, 0.0f },
        { -1.0f, 2.0f, 0.0f },
        { 1.0f, 2.0f, 0.0f },
        { -1.0f, -1.0f, 0.0f },
        { 1.0f, -1.0f, 0.0f },
    };
    HuVecF pos;
    HuVecF edge;
    int charNo;
    int i;

    if (masuId <= 0) {
        MBPlayerPosGet(playerNo, &pos);
    } else {
        MBMasuPosGet((s16)masuId, &pos);
    }
    charNo = GwPlayer[playerNo].charNo;
    for (i = 0; i < 5; i++) {
        edge.x = pointEdge[i].x * charSize[charNo][0];
        edge.y = pointEdge[i].y * charSize[charNo][1];
        edge.z = pointEdge[i].z * charSize[charNo][0];
        PSVECAdd(&edge, &pos, &edge);
        if (MBCapsulePointCullCheck(&edge)) {
            return TRUE;
        }
    }
    return FALSE;
}

/* Checks a world position against the normalized camera view rectangle. */
BOOL MBCapsulePointCullCheck(HuVecF *pos)
{
    HuVecF posNorm;

    MB3DtoPosNorm(pos, 1, &posNorm);
    if (fabs(posNorm.x) <= 1.0
        && fabs(posNorm.y) <= 1.0) {
        return TRUE;
    }
    return FALSE;
}

/* Counts players on a space; capsule movement uses this to detect shared spaces. */
int MBCapsulePlayerMasuNumGet(int masuId)
{
    int i;
    int count;

    i = 0;
    count = 0;
    for (; i < MBPlayerNum; i++) {
        if (masuId == GwPlayer[i].masuId) {
            count++;
        }
    }
    return count;
}

/* Capsule targeting uses the first player index other than the acting player. */
int MBCapsulePlayerNoSearch(int playerNo)
{
    int i;

    for (i = 0; i < MBPlayerNum; i++) {
        if (i != playerNo) {
            return i;
        }
    }
    return -1;
}

/* Builds a player list, optionally sorting by level and moving the priority
 * player to the front. Capsule event scenes use this to order participants. */
int MBCapsulePlayerOrderGet(
    int *order, int excludePlayer, int priorityPlayer, BOOL orderF)
{
    int i;
    int count;
    int j;
    int temp;

    i = 0;
    count = 0;
    for (; i < MBPlayerNum; i++) {
        if (i != excludePlayer) {
            order[count] = i;
            count++;
        }
    }
    if (orderF != FALSE) {
        for (i = 0; i < count - 1; i++) {
            for (j = i + 1; j < count; j++) {
                if (GwPlayer[order[i]].level > GwPlayer[order[j]].level) {
                    temp = order[i];
                    order[i] = order[j];
                    order[j] = temp;
                }
            }
        }
        for (i = 0; i < count; i++) {
            if (order[i] == priorityPlayer && i != 0) {
                temp = order[i];
                order[i] = order[0];
                order[0] = temp;
            }
        }
    }
    return count;
}

/* Capsule events show the coin result above the player. winMotF waits for the win/lose pose
 * even when waitF is FALSE. waitF waits for the display and, with winMotF, restores idle. */
int MBCapsuleCoinDispExec(int playerNo, int coinNum, BOOL winMotF, BOOL waitF)
{
    HuVecF pos;
    int dispNo;
    int coinDisp;

    MBPlayerPosGet(playerNo, &pos);
    pos.y += 250.0f;
    dispNo = MBCoinDispPlayerCreate(0, playerNo, coinNum, 1, TRUE);
    coinDisp = (s16)dispNo;
    if (winMotF) {
        if (coinNum > 0) {
            MBPlayerCommonMotionCreate(playerNo, 9);
            MBCapsulePlayerMotShiftWait(playerNo, 9, 0, TRUE);
        } else {
            MBPlayerCommonMotionCreate(playerNo, 10);
            MBPlayerWinLoseVoicePlay(playerNo, 10, 0x207);
            MBCapsulePlayerMotShiftWait(playerNo, 10, 0, TRUE);
        }
    }
    if (waitF) {
        do {
            HuPrcVSleep();
        } while (MBCoinDispKillCheck(coinDisp) == FALSE);
        if (winMotF) {
            MBCapsulePlayerMotShiftWait(playerNo, 1, ((1 << 30) | (1 << 0)), TRUE);
            if (coinNum > 0) {
                MBPlayerCommonMotionKill(playerNo, 9);
            } else {
                MBPlayerCommonMotionKill(playerNo, 10);
            }
        }
    }
    return coinDisp;
}

/* Reports whether a space has either branch attribute used by capsule routes. */
BOOL MBCapsuleMasuMoveCheck(int masuId)
{
    if ((MBMasuMoveFlagGet(masuId) & MBBranchMoveFlagGet())
        || (MBMasuFlagGet(masuId) & MBBranchFlagGet())) {
        return TRUE;
    }
    return FALSE;
}

/* Capsule movement takes the first open link; a Battan space skips its first exit only when
 * it has at least two links. */
#pragma dont_inline on
s16 MBCapsuleMasuNextGet(s16 masuId, HuVecF *pos)
{
    s16 linkTbl[10];
    s16 i;
    s16 nextMasu;
    s16 linkNum;
    s16 battanF;
    BOOL blockedF;
    int linkMasu;

    if (masuId <= 0) {
        return -1;
    }
    linkNum = MBMasuPathNoLoopCheck(masuId, linkTbl);
    if (MBMasuMoveFlagGet(masuId) & MASU_FLAG_BATTAN) {
        battanF = TRUE;
    } else {
        battanF = FALSE;
    }
    for (i = 0; i < linkNum; i++) {
        linkMasu = linkTbl[i];
        if ((MBMasuMoveFlagGet(linkMasu) & MBBranchMoveFlagGet())
            || (MBMasuFlagGet(linkMasu) & MBBranchFlagGet())) {
            blockedF = TRUE;
        } else {
            blockedF = FALSE;
        }
        if (!blockedF) {
            if (!battanF || linkNum < 2 || i != 0) {
                nextMasu = linkTbl[i];
                break;
            }
        }
    }
    if (i >= linkNum) {
        return -1;
    }
    if (pos != NULL) {
        MBMasuPosGet(nextMasu, pos);
    }
    return nextMasu;
}
#pragma dont_inline reset

/* Capsule movement randomly chooses an open link, with the same Battan exit rule. */
s16 MBCapsuleMasuFireNextGet(s16 masuId, HuVecF *pos)
{
    s16 masuTbl[MASU_LINK_MAX];
    s16 linkTbl[10];
    s16 i;
    s16 validNum;
    s16 no;
    s16 linkNum;
    s16 battanF;
    BOOL blockedF;
    int linkMasu;

    if (masuId <= 0) {
        return -1;
    }
    linkNum = MBMasuPathNoLoopCheck(masuId, linkTbl);
    if (MBMasuMoveFlagGet(masuId) & MASU_FLAG_BATTAN) {
        battanF = TRUE;
    } else {
        battanF = FALSE;
    }
    for (i = 0, validNum = 0; i < linkNum; i++) {
        linkMasu = linkTbl[i];
        if ((MBMasuMoveFlagGet(linkMasu) & MBBranchMoveFlagGet())
            || (MBMasuFlagGet(linkMasu) & MBBranchFlagGet())) {
            blockedF = TRUE;
        } else {
            blockedF = FALSE;
        }
        if (!blockedF) {
            if (!battanF || linkNum < 2 || i != 0) {
                masuTbl[validNum] = linkTbl[i];
                validNum++;
            }
        }
    }
    if (validNum <= 0) {
        return -1;
    }
    if (validNum > 1) {
        no = MBRandMod(validNum);
    } else {
        no = 0;
    }
    if (pos != NULL) {
        MBMasuPosGet(masuTbl[no], pos);
    }
    return masuTbl[no];
}

/* Capsule movement finds the first parent space that is not a branch space. */
#pragma dont_inline on
s16 MBCapsuleMasuPrevFlagGet(s16 masuId, HuVecF *pos)
{
    s16 linkTbl[MASU_LINK_MAX * 4];
    s16 prevMasu;
    s16 i;
    s16 linkNum;
    BOOL blockedF;
    int linkMasu;

    if (masuId <= 0) {
        return -1;
    }
    linkNum = MBMasuLinkSrcGet(masuId, linkTbl);
    for (i = 0; i < linkNum; i++) {
        linkMasu = linkTbl[i];
        if ((MBMasuMoveFlagGet(linkMasu) & MBBranchMoveFlagGet())
            || (MBMasuFlagGet(linkMasu) & MBBranchFlagGet())) {
            blockedF = TRUE;
        } else {
            blockedF = FALSE;
        }
        if (blockedF) {
            continue;
        }
        prevMasu = linkTbl[i];
        break;
    }
    if (i >= linkNum) {
        return -1;
    }
    if (pos != NULL) {
        MBMasuPosGet(prevMasu, pos);
    }
    return prevMasu;
}
#pragma dont_inline reset

/* Capsule movement gets the first parent space, including a branch space. */
s16 MBCapsuleMasuPrevGet(s16 masuId, HuVecF *pos)
{
    s16 linkTbl[MASU_LINK_MAX * 2];
    s16 prevMasu;
    s16 i;
    s16 linkNum;

    if (masuId <= 0) {
        return -1;
    }
    linkNum = MBMasuLinkSrcGet(masuId, linkTbl);
    for (i = 0; i < linkNum; i++) {
        prevMasu = linkTbl[i];
        break;
    }
    if (i >= linkNum) {
        return -1;
    }
    if (pos != NULL) {
        MBMasuPosGet(prevMasu, pos);
    }
    return prevMasu;
}

int MBCapsuleComBestGet(int playerNo, int selection)
{
    return MBCapsuleComMasuBestGet(playerNo, selection, FALSE);
}

/* Capsule computer targeting filters teammates and can limit targets to one space. */
int MBCapsuleComMasuBestGet(int playerNo, int selection, BOOL sameF)
{
    int playerList[8];
    int i;
    int playerNum;

    for (i = 0, playerNum = 0; i < MBPlayerTurnNum; i++) {
        if ((int)GwSystem.tagF != FALSE) {
            if (!MBPlayerGrpCheckSame(playerNo, i)) {
                continue;
            }
        }
        if (sameF) {
            if (GwPlayer[playerNo].masuId != GwPlayer[i].masuId) {
                continue;
            }
        }
        if (i == playerNo) {
            continue;
        }
        playerList[playerNum] = i;
        playerNum++;
    }
    return MBCapsulePlayerBestGet(playerNo, selection, playerList, playerNum);
}

/* Capsule computer targeting sorts modes 0-2 by descending coins, stars or capsules and
 * returns the first candidate. The weight loop never reduces its roll, so later candidates
 * cannot be selected. The initial shuffle breaks top-value ties; other modes choose uniformly. */
int MBCapsulePlayerBestGet(int playerNo, int selection, int *playerList,
    int playerNum)
{
    static int randChanceTbl[8] = { 100, 60, 30, 10 };
    int candidates[8];
    int candidateNum;
    int random1;
    int random2;
    int choiceNum;
    int chanceTotal;
    int chanceRoll;
    int i;
    int j;
    int temp;

    for (i = 0, candidateNum = 0; i < playerNum; i++) {
        if (playerList[i] >= 0) {
            candidates[candidateNum] = playerList[i];
            candidateNum++;
        }
    }
    if (candidateNum <= 0) {
        return -1;
    }
    if (candidateNum == 1) {
        return candidates[0];
    }
    for (i = 0; i < 64; i++) {
        random1 = MBRandMod(candidateNum);
        random2 = MBRandMod(candidateNum);
        if (random1 != random2) {
            temp = candidates[random1];
            candidates[random1] = candidates[random2];
            candidates[random2] = temp;
        }
    }
    switch (selection) {
        case 0:
            for (i = 0; i < candidateNum - 1; i++) {
                for (j = i + 1; j < candidateNum; j++) {
                    if (MBPlayerCoinGet(candidates[i])
                        < MBPlayerCoinGet(candidates[j])) {
                        temp = candidates[i];
                        candidates[i] = candidates[j];
                        candidates[j] = temp;
                    }
                }
            }
            for (i = 0, choiceNum = 0; i < candidateNum; i++) {
                if (MBPlayerCoinGet(candidates[i]) > 0) {
                    choiceNum++;
                }
            }
            if (choiceNum <= 0) {
                choiceNum = candidateNum;
            }
            break;

        case 1:
            for (i = 0; i < candidateNum - 1; i++) {
                for (j = i + 1; j < candidateNum; j++) {
                    if (MBPlayerStarGet(candidates[i])
                        < MBPlayerStarGet(candidates[j])) {
                        temp = candidates[i];
                        candidates[i] = candidates[j];
                        candidates[j] = temp;
                    }
                }
            }
            for (i = 0, choiceNum = 0; i < candidateNum; i++) {
                if (MBPlayerStarGet(candidates[i]) > 0) {
                    choiceNum++;
                }
            }
            if (choiceNum <= 0) {
                choiceNum = candidateNum;
            }
            break;

        case 2:
            for (i = 0; i < candidateNum - 1; i++) {
                for (j = i + 1; j < candidateNum; j++) {
                    if (MBPlayerCapsuleNumGet(candidates[i])
                        < MBPlayerCapsuleNumGet(candidates[j])) {
                        temp = candidates[i];
                        candidates[i] = candidates[j];
                        candidates[j] = temp;
                    }
                }
            }
            for (i = 0, choiceNum = 0; i < candidateNum; i++) {
                if (MBPlayerCapsuleNumGet(candidates[i]) > 0) {
                    choiceNum++;
                }
            }
            if (choiceNum <= 0) {
                choiceNum = candidateNum;
            }
            break;

        default:
            if (candidateNum > 0) {
                return candidates[MBRandMod(candidateNum)];
            }
            return -1;
    }
    if (choiceNum == 1) {
        return candidates[0];
    }
    for (i = 0, chanceTotal = 0; i < choiceNum; i++) {
        chanceTotal += randChanceTbl[i];
    }
    chanceRoll = MBCapsuleEffRandF() * chanceTotal;
    for (i = 0; i < choiceNum; i++) {
        if (chanceRoll < randChanceTbl[i]) {
            break;
        }
    }
    if (i >= choiceNum) {
        return candidates[0];
    }
    return candidates[i];
}

/* Finds the selected player's slot, then adjusts it for earlier negative entries. The loop bound
 * shrinks with that adjustment, so it can stop before all earlier negative entries are counted. */
int MBCapsulePlayerRankGet(
    int playerNo, int selection, int *playerList, int playerNum)
{
    int selectedPlayer;
    int selectedIndex;
    int i;

    selectedPlayer = MBCapsulePlayerBestGet(
        playerNo, selection, playerList, playerNum);
    for (i = 0; i < playerNum; i++) {
        if (selectedPlayer == playerList[i]) {
            selectedIndex = i;
            break;
        }
    }
    for (i = 0; i < selectedIndex; i++) {
        if (playerList[i] < 0) {
            selectedIndex--;
        }
    }
    return selectedIndex;
}

int MBCapsulePlayerCoinSubGet(int playerNo, int coinNum)
{
    return coinNum;
}

float MBCapsuleAngleWrap(float a, float b)
{
    float result;

    if (a >= 360) {
        a -= 360;
    } else if (a < 0) {
        a += 360;
    }
    if (b >= 360) {
        b -= 360;
    } else if (b < 0) {
        b += 360;
    }
    result = a - b;
    if (result <= -180.0f) {
        result += 360;
    } else if (result >= 180.0f) {
        result -= 360;
    }
    return result;
}

/* Moves angle a toward b by at most t degrees. */
float MBCapsuleAngleLerp(float a, float b, float t)
{
    float result;
    float delta;

    if (a >= 360.0) {
        a -= 360.0;
    } else if (a < 0.0) {
        a += 360.0;
    }
    if (b >= 360.0) {
        b -= 360.0;
    } else if (b < 0.0) {
        b += 360.0;
    }
    delta = (a - b) + 360.0;
    if (fabs(delta) >= 360.0) {
        delta = fmod(delta, 360.0);
    }
    if (delta < 180.0) {
        if (delta <= t) {
            result = delta;
        } else {
            result = t;
        }
    } else {
        if ((360.0 - delta) <= t) {
            result = -(360.0 - delta);
        } else {
            result = -t;
        }
    }
    result += b;
    if (result >= 360.0) {
        result -= 360.0;
    } else if (result < 0.0) {
        result += 360.0;
    }
    return result;
}

float MBCapsuleAngleSumLerp(float t, float a, float b)
{
    float wrapAngle = MBCapsuleAngleWrap(b, a);

    return MBCapsuleAngleLerp(b, a, fabs(wrapAngle * t));
}

/* Returns the heading the board camera would need to face the given angle. */
static float CapsuleRotCamera(float angle)
{
    MBCAMERA *camera = MBCameraGet();
    Mtx mtx;
    HuVecF vec;

    mtxRot(mtx, camera->rot.x, camera->rot.y, camera->rot.z);
    vec.x = sin((M_PI * angle) / 180.0);
    vec.y = 0;
    vec.z = cos((M_PI * angle) / 180.0);
    PSMTXMultVec(mtx, &vec, &vec);
    return 180.0 * (atan2(vec.x, vec.z) / M_PI);
}

void MBCapsuleVecChase(float weight, HuVecF *src, HuVecF *target, HuVecF *out)
{
    HuVecF delta;

    PSVECSubtract(target, src, &delta);
    PSVECScale(&delta, &delta, weight);
    PSVECAdd(src, &delta, out);
}

/* Moves four vectors a fraction of the way toward their targets. */
void MBCapsuleMtxChase(float t, HuVecF *cur, HuVecF *target, HuVecF *out)
{
    HuVecF *curP = cur;
    HuVecF *targetP = target;
    HuVecF *outP = out;
    int i;
    HuVecF delta;

    for (i = 0; i < 4; curP++, targetP++, outP++, i++) {
        PSVECSubtract(targetP, curP, &delta);
        PSVECScale(&delta, &delta, t);
        PSVECAdd(curP, &delta, outP);
    }
}

void MBCapsuleVecRotGet(HuVecF *vec, HuVecF *rot)
{
    HuVecF result;

    result.x = (180.0*(atan2((-vec->y),
        (sqrtf((vec->x*vec->x)+(vec->z*vec->z)))) / M_PI));
    result.y = (180.0*(atan2(vec->x, vec->z) / M_PI));
    result.z = 0.0f;
    *rot = result;
}

void MBCapsuleColorLerp(float t, GXColor *a, GXColor *b, GXColor *out)
{
    out->r = ((int)((float)a->r + (t * ((float)b->r - (float)a->r)))) & 255;
    out->g = ((int)((float)a->g + (t * ((float)b->g - (float)a->g)))) & 255;
    out->b = ((int)((float)a->b + (t * ((float)b->b - (float)a->b)))) & 255;
    out->a = ((int)((float)a->a + (t * ((float)b->a - (float)a->a)))) & 255;
}

void MBCapsuleHermiteConstGet(float t, float *a, float *b, float *c, float *d)
{
    float square = t * t;
    float cube = t * square;
    float blend = ((3.0 * square) - cube) - cube;

    *a = 1.0 - blend;
    *b = blend;
    *c = t + ((cube - square) - square);
    *d = cube - square;
}

float MBCapsuleHermiteConstGet2(float t, float a, float b, float c, float d)
{
    float delta;
    float h00;
    float h01;
    float h10;
    float h11;
    float result;
    float half0;
    float half1;
    float tangent0;
    float tangent1;
    int deltaInt;

    delta = c - b;
    deltaInt = c - b;
    if (b == c) {
        tangent0 = delta;
    } else {
        half0 = 0.5f;
        tangent0 = half0 * (delta + (b - a));
    }
    if (b == d) {
        tangent1 = delta;
    } else {
        half1 = 0.5f;
        tangent1 = half1 * (delta + (d - c));
    }
    MBCapsuleHermiteConstGet(t, &h00, &h01, &h10, &h11);
    return result = (h00 * b) + (h01 * c) + (h10 * tangent0)
        + (h11 * tangent1);
}

void MBCapsuleHermiteGetV(float t, HuVecF *a, HuVecF *b, HuVecF *c, HuVecF *d, HuVecF *out)
{
    out->x = MBCapsuleHermiteConstGet2(t, a->x, b->x, c->x, d->x);
    out->y = MBCapsuleHermiteConstGet2(t, a->y, b->y, c->y, d->y);
    out->z = MBCapsuleHermiteConstGet2(t, a->z, b->z, c->z, d->z);
}

float MBCapsuleBezierGet(float t, float a, float b, float c)
{
    float temp = 1.0 - t;
    float result = (a * (temp * temp))
        + (temp * t * b * 2.0) + (t * t * c);

    return result;
}

void MBCapsuleBezierGetV(float t, float *a, float *b, float *c, float *out)
{
    int i;

    for (i = 0; i < 3; i++) {
        *out++ = MBCapsuleBezierGet(t, *a++, *b++, *c++);
    }
}

float MBCapsuleBezierSlopeGet(float t, float a, float b, float c)
{
    float result = 2.0 * (((t - 1.0) * a) + ((1.0 - (2.0 * t)) * b)
        + (t * c));

    return result;
}

/* Normalizes the Bezier path direction, defaulting to +Z if flat. */
void MBCapsuleBezierNormGetV(float t, float *a, float *b, float *c, float *out)
{
    int i;
    float temp[3];
    float mag;

    for (i = 0; i < 3; i++) {
        temp[i] = MBCapsuleBezierSlopeGet(t, *a++, *b++, *c++);
    }
    mag = sqrtf((temp[0]*temp[0])+(temp[1]*temp[1])+(temp[2]*temp[2]));
    if (mag) {
        mag = 1.0 / mag;
        for (i = 0; i < 3; i++) {
            *out++ = temp[i] * mag;
        }
    } else {
        *out++ = 0;
        *out++ = 0;
        *out++ = 1;
    }
}
