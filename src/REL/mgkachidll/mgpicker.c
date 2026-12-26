/* mgkachidll: the shuffled minigame list and the picker object that shows it. */
#include "REL/mgkachidll.h"

/* Declared last address first. */
u8 lbl_1_bss_260[0x40]; /* shuffled minigame numbers minus 0x2BD */
s32 lbl_1_bss_25C; /* picker shuffle sound handle */
u8 lbl_1_bss_259; /* current entry of lbl_1_bss_260 */
u8 lbl_1_bss_258; /* number of entries in lbl_1_bss_260 */

/* Builds and shuffles the list of unlocked minigames for a team type (0 = 4 player, 1 = 2 vs 2, 2 = 1 vs 3).
 * Left out: MgDataTbl flags 0x200 (microphone), 0x80 (not on boards) and 0x40, and the games 705 and 727. */
void fn_1_F114(u8 teamType)
{
    u8 list[0x40];
    s16 i;

    switch (teamType) {
        case 0:
            lbl_1_bss_259 = 0;
            lbl_1_bss_258 = 0;
            for (i = 0; i < 100; i++) {
                if (MgDataTbl[i].ovl == 0xFFFF) {
                    break;
                }
                if (!(MgDataTbl[i].flag & 0x40) && !(MgDataTbl[i].flag & 0x200) && !(MgDataTbl[i].flag & 0x80) && i != 4
                    && MgDataTbl[i].type == MG_TYPE_4P && GWMgUnlockGet(i + 0x2BD)) {
                    list[lbl_1_bss_258] = i;
                    lbl_1_bss_258++;
                    if (lbl_1_bss_258 >= 0x40) {
                        break;
                    }
                }
            }
            break;
        case 1:
            lbl_1_bss_259 = 0;
            lbl_1_bss_258 = 0;
            for (i = 0; i < 100; i++) {
                if (MgDataTbl[i].ovl == 0xFFFF) {
                    break;
                }
                if (!(MgDataTbl[i].flag & 0x40) && !(MgDataTbl[i].flag & 0x200) && !(MgDataTbl[i].flag & 0x80) && i != 26
                    && MgDataTbl[i].type == MG_TYPE_2VS2 && GWMgUnlockGet(i + 0x2BD)) {
                    list[lbl_1_bss_258] = i;
                    lbl_1_bss_258++;
                    if (lbl_1_bss_258 >= 0x40) {
                        break;
                    }
                }
            }
            break;
        case 2:
            lbl_1_bss_259 = 0;
            lbl_1_bss_258 = 0;
            for (i = 0; i < 100; i++) {
                if (MgDataTbl[i].ovl == 0xFFFF) {
                    break;
                }
                if (!(MgDataTbl[i].flag & 0x40) && !(MgDataTbl[i].flag & 0x200) && !(MgDataTbl[i].flag & 0x80)
                    && MgDataTbl[i].type == MG_TYPE_1VS3 && GWMgUnlockGet(i + 0x2BD)) {
                    list[lbl_1_bss_258] = i;
                    lbl_1_bss_258++;
                    if (lbl_1_bss_258 >= 0x40) {
                        break;
                    }
                }
            }
            break;
    }
    for (i = 0; i < 32; i++) {
        fn_1_F5B4(list, lbl_1_bss_258);
    }
    for (i = 0; i < lbl_1_bss_258; i++) {
        lbl_1_bss_260[i] = list[i];
    }
}

/* Shuffles a byte list. */
void fn_1_F5B4(u8 *list, s16 num)
{
    u8 copy[0x40];
    s16 i;
    s16 no;

    for (i = 0; i < num; i++) {
        copy[i] = list[i];
    }
    for (i = 0; i < num; i++) {
        no = rand8() % (num - i);
        list[i] = copy[no];
        copy[no] = copy[num - 1 - i];
    }
}

/* Object function: creates the picker sprites, then stops itself; fn_1_F794 gives it fn_1_F8AC. */
void fn_1_F698(OMOBJ *obj)
{
    HUSPR_GROUPID grpId;
    HUSPRID sprId;
    ANIMDATA *anim;

    grpId = fn_1_FC3C(lbl_1_bss_0, lbl_1_bss_258, lbl_1_bss_260, lbl_1_bss_259);
    obj->work[ROULETTE_WORK_GRP] = grpId;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0xBD0013, HU_MEMNUM_OVL, HEAP_DATA));
    sprId = HuSprCreate(anim, 100, 0);
    HuSprGrpMemberSet(grpId, 2, sprId);
    HuSprGrpAttrSet(grpId, HUSPR_ATTR_DISPOFF);
    obj->objFunc = NULL;
    omSetStatBit(obj, 0x100);
}

void fn_1_F774(void)
{
    fn_1_FE7C();
}

/* Picker command: 0 drop in and shuffle, 1 slide out, 2 stop on the chosen game and play its movie. */
void fn_1_F794(s16 mode)
{
    OMOBJ *obj = lbl_1_bss_18;

    if (obj != NULL) {
        if (mode == 0) {
            lbl_1_bss_25C = HuAudFXPlay(0x3AE);
            fn_1_FEBC(1);
        }
        if (mode == 2) {
            HuAudFXPlay(0x3AF);
            HuAudFXStop(lbl_1_bss_25C);
            fn_1_FEBC(2);
            return;
        }
        obj->work[ROULETTE_WORK_MODE] = mode;
        obj->work[ROULETTE_WORK_TIME] = 0;
        obj->work[ROULETTE_WORK_MAXTIME] = 30;
        obj->objFunc = fn_1_F8AC;
        if (mode == 0) {
            HuSprGrpAttrReset(obj->work[ROULETTE_WORK_GRP], HUSPR_ATTR_DISPOFF);
            HuSprGrpPosSet(obj->work[ROULETTE_WORK_GRP], 288.0f, -500.0f);
        }
        if (mode != 2) {
            HuAudFXPlay(0x3B0);
        }
    }
}

/* Object function: slides the picker in from the top or out to the left. */
void fn_1_F8AC(OMOBJ *obj)
{
    f32 pos;

    switch ((s32)obj->work[ROULETTE_WORK_MODE]) {
        case 0:
            pos = fn_1_FEDC(-380.0f, 220.0f, obj->work[ROULETTE_WORK_TIME], obj->work[ROULETTE_WORK_MAXTIME]);
            HuSprGrpPosSet(obj->work[ROULETTE_WORK_GRP], 288.0f, pos);
            break;
        case 1:
            pos = fn_1_100A0(288.0f, -312.0f, obj->work[ROULETTE_WORK_TIME], obj->work[ROULETTE_WORK_MAXTIME]);
            HuSprGrpPosSet(obj->work[ROULETTE_WORK_GRP], pos, 220.0f);
            break;
    }
    if (++obj->work[ROULETTE_WORK_TIME] > obj->work[ROULETTE_WORK_MAXTIME]) {
        obj->objFunc = NULL;
    }
}
