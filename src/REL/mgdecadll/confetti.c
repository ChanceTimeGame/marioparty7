/* mgdecadll: confetti of the ceremony (unused). */
#include "REL/mgdecadll.h"

/* .bss, declared last address first. */
DECA_CONFETTI_PIECE lbl_1_bss_15C[DECA_CONFETTI_MAX];
DECA_CONFETTI lbl_1_bss_150;

/* .data of the confetti. */
GXColor lbl_1_data_1578[4] = { { 0xFF, 0x40, 0x40, 0xFF }, { 0xFF, 0xFF, 0x00, 0xFF }, { 0x00, 0x80, 0xFF, 0xFF }, { 0x40, 0xFF, 0x40, 0xFF } };

/* Hook model: draws every live piece of confetti with the one confetti model. */
void fn_1_B4F8(HU3D_MODEL *modelP, Mtx *mtx)
{
    Mtx matrix;
    HU3D_MODEL *mdlP;
    s32 i;
    HSF_DATA *hsf;
    HSF_OBJECT *objPtr;
    DECA_CONFETTI_PIECE *piece;
    HSF_MATERIAL *material;
    s32 j;

    Hu3DModelObjDrawInit();
    mdlP = &Hu3DData[lbl_1_bss_150.mdlId];
    hsf = mdlP->hsf;
    objPtr = Hu3DModelObjPtrGet(lbl_1_bss_150.mdlId, "m569_ef2");
    for (i = 0; i < DECA_CONFETTI_MAX; i++) {
        piece = &lbl_1_bss_15C[i];
        if (piece->on) {
            mtxRot(matrix, piece->rot.x, piece->rot.y, piece->rot.z);
            mtxTransCat(matrix, piece->pos.x, piece->pos.y, piece->pos.z);
            mtxScaleCat(matrix, 1.5f, 1.5f, 1.5f);
            PSMTXConcat(*mtx, matrix, matrix);
            Hu3DModelObjPtrDraw(lbl_1_bss_150.mdlId, objPtr, matrix);
            /* Colors the shared material after the draw, as in mgkachidll. */
            j = 0;
            material = hsf->material;
            while (j < hsf->materialNum) {
                material->color[0] = piece->color.r;
                material->color[1] = piece->color.g;
                material->color[2] = piece->color.b;
                j++;
                material++;
            }
        }
    }
}

/* Moves the confetti; a piece vanishes four frames after it reached the floor. */
void fn_1_B650(void)
{
    s32 i;
    DECA_CONFETTI_PIECE *piece;

    if (lbl_1_bss_150.num != 0) {
        for (i = 0; i < DECA_CONFETTI_MAX; i++) {
            piece = &lbl_1_bss_15C[i];
            if (piece->on) {
                if (piece->landF) {
                    piece->landTime++;
                    if (piece->landTime > 3) {
                        piece->landF = piece->on = 0;
                        lbl_1_bss_150.num--;
                    }
                } else {
                    PSVECAdd(&piece->pos, &piece->vel, &piece->pos);
                    PSVECAdd(&piece->rot, &piece->rotVel, &piece->rot);
                    if (piece->pos.y <= lbl_1_bss_150.floorY) {
                        piece->pos.y = lbl_1_bss_150.floorY;
                        piece->rot.x = -90.0f;
                        piece->rot.z = 0.0f;
                        piece->landF = 1;
                    }
                }
            }
        }
    }
}

/* Creates the confetti model and the hook that draws the pieces. */
void fn_1_B77C(void)
{
    s32 i;

    lbl_1_bss_150.mdlId = Hu3DModelCreate(HuDataSelHeapReadNum(DECA_DATA(0xA), HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(lbl_1_bss_150.mdlId, 1);
    Hu3DModelAttrSet(lbl_1_bss_150.mdlId, 1);
    lbl_1_bss_150.hookMdlId = Hu3DHookFuncCreate(fn_1_B4F8);
    Hu3DModelCameraSet(lbl_1_bss_150.hookMdlId, 1);
    Hu3DModelLayerSet(lbl_1_bss_150.hookMdlId, 1);
    lbl_1_bss_150.floorY = 0.0f;
    lbl_1_bss_150.num = 0;
    for (i = 0; i < DECA_CONFETTI_MAX; i++) {
        lbl_1_bss_15C[i].on = 0;
        lbl_1_bss_15C[i].landF = 0;
    }
}

void fn_1_B898(void)
{
    Hu3DModelKill(lbl_1_bss_150.mdlId);
    Hu3DModelKill(lbl_1_bss_150.hookMdlId);
}

void fn_1_B8D4(f32 floorY)
{
    lbl_1_bss_150.floorY = floorY;
}

/* Emits num pieces of confetti from a sphere of radius 100 around pos. */
void fn_1_B8E4(HuVecF *pos, s32 num)
{
    s32 count;
    s32 i;
    DECA_CONFETTI_PIECE *piece;
    f32 rotX;
    f32 radius;
    f32 rotY;

    count = 0;
    for (i = 0; i < DECA_CONFETTI_MAX; i++) {
        if (count == num) {
            break;
        }
        piece = &lbl_1_bss_15C[i];
        if (!piece->on) {
            piece->on = 1;
            count++;
            lbl_1_bss_150.num++;

            radius = (f32)frandmod(10000) / 100.0f;
            rotX = frandmod(360);
            rotY = frandmod(360);
            piece->pos.x = pos->x + radius * (sin(M_PI * rotY / 180.0) * cos(M_PI * rotX / 180.0));
            piece->pos.y = pos->y + radius * -sin(M_PI * rotX / 180.0);
            piece->pos.z = pos->z + radius * (cos(M_PI * rotY / 180.0) * cos(M_PI * rotX / 180.0));

            piece->vel.x = 0.9f * (((f32)frandmod(201) - 100.0) / 100.0);
            piece->vel.y = -6.5f * ((f32)frandmod(100) / 100.0f);
            if (piece->vel.y > -2.6000001f) {
                piece->vel.y = -2.6000001f;
            }
            piece->vel.z = 0.5 * (((f32)frandmod(201) - 100.0) / 100.0);

            piece->rot.x = piece->rot.y = piece->rot.z = 0.0f;
            piece->rotVel.x = 14.0 * (((f32)frandmod(201) - 100.0) / 100.0);
            piece->rotVel.y = 14.0 * (((f32)frandmod(201) - 100.0) / 100.0);
            piece->rotVel.z = 14.0 * (((f32)frandmod(201) - 100.0) / 100.0);
            piece->color = lbl_1_data_1578[frandmod(4)];
            piece->landTime = 0;
        }
    }
}
