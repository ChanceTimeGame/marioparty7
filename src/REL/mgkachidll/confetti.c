/* mgkachidll: confetti of the final ceremony. */
#include "REL/mgkachidll.h"

/* Declared last address first. */
MGKACHI_CONFETTI_PIECE lbl_1_bss_364[MGKACHI_CONFETTI_MAX];
MGKACHI_CONFETTI lbl_1_bss_358;

GXColor lbl_1_data_2E8[4] = { { 0xFF, 0x40, 0x40, 0xFF }, { 0xFF, 0xFF, 0x00, 0xFF }, { 0x00, 0x80, 0xFF, 0xFF }, { 0x40, 0xFF, 0x40, 0xFF } };
char lbl_1_data_2F8[] = "m569_ef2";

/* Hook model: draws every live piece of confetti with the one confetti model. */
void fn_1_111D4(HU3D_MODEL *modelP, Mtx *mtx)
{
    Mtx matrix;
    HU3D_MODEL *mdlP;
    s32 i;
    HSF_DATA *hsf;
    HSF_OBJECT *objPtr;
    MGKACHI_CONFETTI_PIECE *piece;
    HSF_MATERIAL *material;
    s32 j;

    Hu3DModelObjDrawInit();
    mdlP = &Hu3DData[lbl_1_bss_358.mdlId];
    hsf = mdlP->hsf;
    objPtr = Hu3DModelObjPtrGet(lbl_1_bss_358.mdlId, lbl_1_data_2F8);
    for (i = 0; i < MGKACHI_CONFETTI_MAX; i++) {
        piece = &lbl_1_bss_364[i];
        if (piece->on) {
            mtxRot(matrix, piece->rot.x, piece->rot.y, piece->rot.z);
            mtxTransCat(matrix, piece->pos.x, piece->pos.y, piece->pos.z);
            mtxScaleCat(matrix, 1.5f, 1.5f, 1.5f);
            PSMTXConcat(*mtx, matrix, matrix);
            Hu3DModelObjPtrDraw(lbl_1_bss_358.mdlId, objPtr, matrix);
            for (j = 0, material = hsf->material; j < hsf->materialNum; j++, material++) {
                material->color[0] = piece->color.r;
                material->color[1] = piece->color.g;
                material->color[2] = piece->color.b;
            }
        }
    }
}

/* Moves the confetti; a piece vanishes four frames after it reached the floor. */
void fn_1_1132C(void)
{
    s32 i;
    MGKACHI_CONFETTI_PIECE *piece;

    if (lbl_1_bss_358.num != 0) {
        for (i = 0; i < MGKACHI_CONFETTI_MAX; i++) {
            piece = &lbl_1_bss_364[i];
            if (piece->on) {
                if (piece->landF) {
                    piece->landTime++;
                    if (piece->landTime > 3) {
                        piece->landF = piece->on = 0;
                        lbl_1_bss_358.num--;
                    }
                } else {
                    PSVECAdd(&piece->pos, &piece->vel, &piece->pos);
                    PSVECAdd(&piece->rot, &piece->rotVel, &piece->rot);
                    if (piece->pos.y <= lbl_1_bss_358.floorY) {
                        piece->pos.y = lbl_1_bss_358.floorY;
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
void fn_1_11458(void)
{
    s32 i;

    lbl_1_bss_358.mdlId = Hu3DModelCreate(HuDataSelHeapReadNum(0xBF0017, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelCameraSet(lbl_1_bss_358.mdlId, 1);
    Hu3DModelAttrSet(lbl_1_bss_358.mdlId, 1);
    lbl_1_bss_358.hookMdlId = Hu3DHookFuncCreate(fn_1_111D4);
    Hu3DModelCameraSet(lbl_1_bss_358.hookMdlId, 1);
    Hu3DModelLayerSet(lbl_1_bss_358.hookMdlId, 1);
    lbl_1_bss_358.floorY = 0.0f;
    lbl_1_bss_358.num = 0;
    for (i = 0; i < MGKACHI_CONFETTI_MAX; i++) {
        lbl_1_bss_364[i].on = 0;
        lbl_1_bss_364[i].landF = 0;
    }
}

void fn_1_11574(void)
{
    Hu3DModelKill(lbl_1_bss_358.mdlId);
    Hu3DModelKill(lbl_1_bss_358.hookMdlId);
}

/* Emits num pieces of confetti from a sphere of radius 150 around pos. */
void fn_1_115B0(HuVecF *pos, s32 num)
{
    s32 count;
    s32 i;
    MGKACHI_CONFETTI_PIECE *piece;
    f32 rotX;
    f32 radius;
    f32 rotY;

    for (count = 0, i = 0; i < MGKACHI_CONFETTI_MAX; i++) {
        if (count == num) {
            break;
        }
        piece = &lbl_1_bss_364[i];
        if (!piece->on) {
            piece->on = 1;
            count++;
            lbl_1_bss_358.num++;

            radius = (f32)frandmod(15000) / 100.0f;
            rotX = frandmod(360);
            rotY = frandmod(360);
            piece->pos.x = pos->x + radius * (sin(M_PI * rotY / 180.0) * cos(M_PI * rotX / 180.0));
            piece->pos.y = pos->y + radius * -sin(M_PI * rotX / 180.0);
            piece->pos.z = pos->z + radius * (cos(M_PI * rotY / 180.0) * cos(M_PI * rotX / 180.0));

            piece->vel.x = 0.8f * (((f32)frandmod(201) - 100.0) / 100.0);
            piece->vel.y = -6.5f * ((f32)frandmod(100) / 100.0f);
            if (piece->vel.y > -2.6000001f) {
                piece->vel.y = -2.6000001f;
            }
            piece->vel.z = 0.5 * (((f32)frandmod(201) - 100.0) / 100.0);

            piece->rot.x = piece->rot.y = piece->rot.z = 0.0f;
            piece->rotVel.x = 14.0 * (((f32)frandmod(201) - 100.0) / 100.0);
            piece->rotVel.y = 14.0 * (((f32)frandmod(201) - 100.0) / 100.0);
            piece->rotVel.z = 14.0 * (((f32)frandmod(201) - 100.0) / 100.0);
            piece->color = lbl_1_data_2E8[frandmod(4)];
            piece->landTime = 0;
        }
    }
}
