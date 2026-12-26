/* bdresultdll unit 2 (.text 0x16BE4..0x17BC8): message window, easing, sprite and model helpers. */

#include "dolphin/math.h" /* no _half/_three sqrtf statics: main.c owns them */
#include "REL/bdresultdll.h"

/* Data (.data) */
char lbl_1_data_C48[] = "PAD:%x\n";

/* Work memory (.bss, reverse address order) */
s16 lbl_1_bss_DFE;
s16 lbl_1_bss_DFC;
s16 lbl_1_bss_DFA;
s16 lbl_1_bss_DF8;

extern BDR_SLOT lbl_1_bss_C30[8];

/* Creates the message window (bss_DFC) and the side window (bss_DFA). */
void fn_1_16BE4(void)
{
    HuWinInit(1);
    lbl_1_bss_DFC = HuWinExCreateFrame(16.0f, 380.0f, 160, 64, -1, 7);
    HuWinAttrSet(lbl_1_bss_DFC, 0x10);
    HuWinAttrSet(lbl_1_bss_DFC, 0x800);
    HuWinMesSpeedSet(lbl_1_bss_DFC, 1);
    fn_1_16D58();
    HuWinAttrSet(lbl_1_bss_DFC, 0x4000);
    HuWinPriSet(lbl_1_bss_DFC, 0x2000);
    lbl_1_bss_DF8 = -1;
    lbl_1_bss_DFA = HuWinExCreateFrame(16.0f, 400.0f, 456, 64, -1, 6);
    HuWinBGTPLvlSet(lbl_1_bss_DFA, 0.0f);
    HuWinMesSpeedSet(lbl_1_bss_DFA, 0);
    HuWinAttrSet(lbl_1_bss_DFA, 0x800);
    HuWinPriSet(lbl_1_bss_DFA, 0x2000);
    HuWinDispOff(lbl_1_bss_DFA);
}


/* Disables window pad input for the COM players among the first four slots. */
void fn_1_16D58(void)
{
    u8 mask = 0;
    s32 i = 0;
    BDR_SLOT *slot = lbl_1_bss_C30;

    while (i < 4) {
        if (GwPlayerConf[slot->playerNo].iscom) {
            mask |= 1 << slot->padBit;
        }
        i++;
        slot++;
    }
    OSReport(lbl_1_data_C48, mask);
    HuWinDisablePlayerReset(lbl_1_bss_DFC, 0xFF);
    HuWinDisablePlayerSet(lbl_1_bss_DFC, mask);
}

/* Copies the 8 player configs. */
void fn_1_16E20(GWPLAYERCONF *dst, GWPLAYERCONF *src)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        *dst++ = *src++;
    }
}

/* Message window helpers: bss_DFC is the message window, bss_DF8 the one currently open. */
void fn_1_16E80(u32 mess)
{
    HuWinMesSet(lbl_1_bss_DFC, mess);
}

void fn_1_16EB4(u32 mess, s16 speed)
{
    HuWinMesSet(lbl_1_bss_DFC, mess);
    HuWinMesSpeedSet(lbl_1_bss_DFC, speed);
}

/* Shows the result window with the message for `kind`, placed at the lower position when `low` is set. */
void fn_1_16F00(s32 kind, s32 low)
{
    HuWinDispOn(lbl_1_bss_DFA);
    switch (kind) {
    case 0:
        HuWinMesSet(lbl_1_bss_DFA, 0x20002);
        break;
    case 1:
        HuWinMesSet(lbl_1_bss_DFA, 0x20006);
        break;
    case 2:
        HuWinMesSet(lbl_1_bss_DFA, 0xB0002);
        break;
    }
    if (low == 0) {
        HuWinPosSet(lbl_1_bss_DFA, 16.0f, 406.0f);
    } else {
        HuWinPosSet(lbl_1_bss_DFA, 16.0f, 346.0f);
    }
}

void fn_1_1700C(void)
{
    HuWinDispOff(lbl_1_bss_DFA);
    HuWinHomeClear(lbl_1_bss_DFA);
}

void fn_1_17048(void)
{
    if (lbl_1_bss_DF8 != lbl_1_bss_DFC) {
        HuWinExOpen(lbl_1_bss_DFC);
        lbl_1_bss_DF8 = lbl_1_bss_DFC;
    }
}

void fn_1_170B0(void)
{
    if (lbl_1_bss_DF8 != -1) {
        HuWinExClose(lbl_1_bss_DF8);
        lbl_1_bss_DF8 = -1;
    }
}

void fn_1_17100(void)
{
    if (lbl_1_bss_DF8 != -1) {
        HuWinMesWait(lbl_1_bss_DF8);
        HuPrcSleep(8);
    }
}

void fn_1_17148(void)
{
    if (lbl_1_bss_DF8 != -1) {
        HuWinMesWait(lbl_1_bss_DF8);
    }
}

s16 fn_1_17188(s16 choiceNo)
{
    return HuWinChoiceGet(lbl_1_bss_DF8, choiceNo);
}

void fn_1_171BC(u32 mess, s16 insertNo)
{
    HuWinInsertMesSet(lbl_1_bss_DFC, mess, insertNo);
}

void fn_1_171F8(void)
{
    HuPrcSleep(120);
}

/* Sine ease-out from start to end. */
f32 fn_1_1721C(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * sin(M_PI * (90.0f / duration * time) / 180.0);
}

/* Cosine ease from start to end. */
f32 fn_1_17304(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (end - start) * (1.0 - cos(M_PI * (90.0f / duration * time) / 180.0));
}

/* Half sine period from start towards peak and back (180 degree sweep). */
f32 fn_1_173FC(f32 start, f32 peak, f32 time, f32 duration)
{
    if (time <= 0.0f || time >= duration) {
        return start;
    }
    return start + (peak - start) * sin(M_PI * (180.0f / duration * time) / 180.0);
}

/* One full sine period from start towards peak and back. */
f32 fn_1_174D0(f32 start, f32 peak, f32 time, f32 duration)
{
    if (time <= 0.0f || time >= duration) {
        return start;
    }
    return start + (peak - start) * sin(M_PI * (360.0f / duration * time) / 180.0);
}

/* Sets an attribute on every member of a sprite group. */
void fn_1_175A4(HUSPR_GROUPID groupId, s32 attr)
{
    s16 memberNo;
    HUSPR_GROUP *group = &HuSprGrpData[groupId];

    for (memberNo = 0; memberNo < group->sprNum; memberNo++) {
        HuSprAttrSet(groupId, memberNo, (u16)attr);
    }
}

/* Clears `attr` on every sprite in the group (counterpart of fn_1_175A4). */
void fn_1_17624(HUSPR_GROUPID groupId, s32 attr)
{
    s16 memberNo;
    HUSPR_GROUP *group = &HuSprGrpData[groupId];

    for (memberNo = 0; memberNo < group->sprNum; memberNo++) {
        HuSprAttrReset(groupId, memberNo, (u16)attr);
    }
}

/* Draws a three digit number using banks 0-9 on consecutive sprites, blanking leading zeros. */
void fn_1_176A4(HUSPR_GROUPID groupId, s32 memberNo, s16 value)
{
    s16 digit;

    digit = value / 100;
    HuSprBankSet(groupId, memberNo, digit);
    if (digit == 0) {
        HuSprBankSet(groupId, memberNo, 10);
    }
    digit = (value - digit * 100) / 10;
    HuSprBankSet(groupId, memberNo + 1, digit);
    if (digit == 0 && value / 100 == 0) {
        HuSprAttrSet(groupId, memberNo + 1, 4);
    }
    digit = value % 10;
    HuSprBankSet(groupId, memberNo + 2, digit);
}

/* Draws a three digit number using banks 0-9 on three consecutive sprites, blanking the leading zeros. */
void fn_1_177F8(s16 groupId, s32 memberNo, s16 value)
{
    s16 digit;

    digit = value / 100;
    HuSprBankSet(groupId, memberNo, digit);
    if (digit == 0) {
        HuSprAttrSet(groupId, memberNo, 4);
    }
    digit = (value - digit * 100) / 10;
    HuSprBankSet(groupId, memberNo + 1, digit);
    if (digit == 0 && value / 100 == 0) {
        HuSprAttrSet(groupId, memberNo + 1, 4);
    }
    digit = value % 10;
    HuSprBankSet(groupId, memberNo + 2, digit);
}

/* Evaluates a quadratic Bezier through three points. */
void fn_1_1794C(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t)
{
    out->x = fn_1_179F4(p0->x, p1->x, p2->x, t);
    out->y = fn_1_179F4(p0->y, p1->y, p2->y, t);
    out->z = fn_1_179F4(p0->z, p1->z, p2->z, t);
}

/* Evaluates a quadratic Bezier on one axis. */
f32 fn_1_179F4(f32 p0, f32 p1, f32 p2, f32 t)
{
    f32 u = 1.0f - t;

    return p2 * (t * t) + (p0 * (u * u) + 2.0f * (p1 * (u * t)));
}

void fn_1_17A50(Vec *vec, f32 x, f32 y, f32 z)
{
    vec->x = x;
    vec->y = y;
    vec->z = z;
}

/* Linear interpolation from start to end over duration, clamped. */
f32 fn_1_17A60(f32 start, f32 end, f32 time, f32 duration)
{
    if (time <= 0.0f) {
        return start;
    }
    if (time >= duration) {
        return end;
    }
    return start + (time / duration) * (end - start);
}

/* Places a model at the 3D position of a screen point offset by up to two vectors. */
void fn_1_17AA4(s16 modelId, Vec *offsetA, Vec *offsetB)
{
    Vec screen = { 0.0f, 0.0f, 0.0f };
    Vec world;

    if (offsetA) {
        screen.x += offsetA->x;
        screen.y += offsetA->y;
        screen.z += offsetA->z;
    }
    if (offsetB) {
        screen.x += offsetB->x;
        screen.y += offsetB->y;
        screen.z += offsetB->z;
    }
    Hu3D2Dto3D(&screen, 1, &world);
    Hu3DModelPosSet(modelId, world.x, world.y, world.z);
}

void fn_1_17B90(s16 modelId)
{
    while (1) {
        if (Hu3DMotionEndCheck(modelId)) {
            break;
        }
        HuPrcVSleep();
    }
}
