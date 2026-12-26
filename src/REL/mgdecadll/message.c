/* mgdecadll: the guide's messages. */
#include "REL/mgdecadll.h"

/* Declared here with an int result: the definition returns s16. */
#ifdef TARGET_PC
s16 fn_1_5884(s16 choiceNo);
#else
s32 fn_1_5884(s16 choiceNo);
#endif

/* .data of the messages. */
u32 lbl_1_data_BF8[12] = { /* name message per charNo */
    0x10000, 0x10001, 0x10002, 0x10003, 0x10004, 0x10005, 0x10006, 0x10007, 0x10008, 0x10009, 0x1000A, 0x1000B
};
s32 lbl_1_data_C28[8] = { 0, 1, 2, 3, 4, 5, 6, 7 }; /* insert slot per place of the record text, 0 unused */
u32 lbl_1_data_C48[10] = { /* message per digit */
    DECA_MESS(0x41), DECA_MESS(0x38), DECA_MESS(0x39), DECA_MESS(0x3A), DECA_MESS(0x3B),
    DECA_MESS(0x3C), DECA_MESS(0x3D), DECA_MESS(0x3E), DECA_MESS(0x3F), DECA_MESS(0x40)
};
/* Comment after a round: [situation][stage of the game], see fn_1_7334 and fn_1_7E6C. */
u32 lbl_1_data_C70[8][4] = {
    { DECA_MESS(0x13), DECA_MESS(0x14), DECA_MESS(0x15), DECA_MESS(0x16) },
    { DECA_MESS(0x17), DECA_MESS(0x18), DECA_MESS(0x19), DECA_MESS(0x1A) },
    { DECA_MESS(0x1B), DECA_MESS(0x1C), DECA_MESS(0x1D), DECA_MESS(0x1E) },
    { DECA_MESS(0x1F), DECA_MESS(0x20), DECA_MESS(0x21), DECA_MESS(0x22) },
    { DECA_MESS(0x23), DECA_MESS(0x24), DECA_MESS(0x25), DECA_MESS(0x26) },
    { DECA_MESS(0x27), DECA_MESS(0x28), DECA_MESS(0x29), DECA_MESS(0x2A) },
    { DECA_MESS(0x2B), DECA_MESS(0x2C), DECA_MESS(0x2D), DECA_MESS(0x2E) },
    { DECA_MESS(0x2F), DECA_MESS(0x30), DECA_MESS(0x31), DECA_MESS(0x32) }
};
s32 lbl_1_data_CF0[8][4] = { /* voice of the comment: 1 glad, 2 talk, else sad */
    { 1, 1, 2, 1 }, { 2, 3, 2, 3 }, { 2, 1, 1, 1 }, { 2, 2, 2, 2 }, { 2, 2, 2, 2 }, { 2, 2, 2, 2 }, { 2, 2, 2, 2 }, { 2, 2, 1, 1 }
};

void fn_1_662C(void)
{
    HuAudFXPlay(DECA_SE_GUIDE_GLAD);
    fn_1_5760();
    fn_1_5550(DECA_MESS(0));
    fn_1_5818();
}

/* Asks whether the rules are needed: 0 explains, 1 skips, -1 cancels. */
s32 fn_1_6660(void)
{
    HuAudFXPlay(DECA_SE_GUIDE_TALK);
    fn_1_5760();
    fn_1_5550(DECA_MESS(1));
    fn_1_5818();
    return fn_1_5884(-1);
}

/* Asks whether to quit; 0 is yes. */
s32 fn_1_66A0(void)
{
    HuAudFXPlay(DECA_SE_GUIDE_SAD);
    fn_1_5760();
    fn_1_5550(DECA_MESS(2));
    fn_1_5818();
    return fn_1_5884(-1);
}

void fn_1_66E0(void)
{
    HuAudFXPlay(DECA_SE_GUIDE_TALK);
    fn_1_5760();
    fn_1_5550(DECA_MESS(3));
    fn_1_5818();
}

void fn_1_6718(void)
{
    fn_1_5760();
    fn_1_5550(DECA_MESS(4));
}

void fn_1_6744(void)
{
    fn_1_5760();
    fn_1_5550(DECA_MESS(5));
}

void fn_1_6770(void)
{
    HuAudFXPlay(DECA_SE_GUIDE_GLAD);
    fn_1_5760();
    fn_1_5550(DECA_MESS(6));
    fn_1_5818();
}

/* Announces the round, 1 to 10. */
void fn_1_67A8(s8 roundNo)
{
    char text[4];

    HuAudFXPlay(DECA_SE_GUIDE_GLAD);
    fn_1_5760();
    sprintf(text, "%d", roundNo);
    fn_1_58B8((u32)text, 0);
    fn_1_5550(DECA_MESS(7));
    fn_1_5818();
}

/* Names the event and its record. */
void fn_1_680C(s8 eventNo)
{
    fn_1_5760();
    fn_1_6DA4(eventNo);
    fn_1_58B8(lbl_1_data_104[eventNo].data->nameMes, 0);
    fn_1_5550(DECA_MESS(8));
    fn_1_5818();
}

/* Asks how to go on: 0 play. */
s32 fn_1_6874(void)
{
    HuAudFXPlay(DECA_SE_GUIDE_TALK);
    fn_1_5760();
    fn_1_5550(DECA_MESS(9));
    fn_1_5818();
    return fn_1_5884(-1);
}

void fn_1_68B4(void)
{
    HuAudFXPlay(DECA_SE_GUIDE_TALK);
    fn_1_5760();
    fn_1_5550(DECA_MESS(0xA));
    fn_1_5818();
}

void fn_1_68EC(void)
{
    HuAudFXPlay(DECA_SE_GUIDE_TALK);
    fn_1_5760();
    fn_1_5550(DECA_MESS(0xB));
    fn_1_5818();
}

/* Announces the winning score. */
void fn_1_6924(s32 score)
{
    char text[8];

    HuAudFXPlay(DECA_SE_GUIDE_TALK);
    fn_1_5760();
    sprintf(text, "%d", score);
    fn_1_58B8((u32)text, 0);
    fn_1_5550(DECA_MESS(0xC));
    fn_1_5818();
}

/* Names the winner; 69E0, 6A60 and 6B04 are for two, three and four winners. */
void fn_1_6984(s32 charNo)
{
    HuAudFXPlay(DECA_SE_GUIDE_GLAD);
    fn_1_5760();
    fn_1_58B8(lbl_1_data_BF8[charNo], 0);
    fn_1_5550(DECA_MESS(0xD));
    fn_1_5818();
}

void fn_1_69E0(s32 charNo1, s32 charNo2)
{
    HuAudFXPlay(DECA_SE_GUIDE_GLAD);
    fn_1_5760();
    fn_1_58B8(lbl_1_data_BF8[charNo1], 0);
    fn_1_58B8(lbl_1_data_BF8[charNo2], 1);
    fn_1_5550(DECA_MESS(0xE));
    fn_1_5818();
}

void fn_1_6A60(s32 charNo1, s32 charNo2, s32 charNo3)
{
    HuAudFXPlay(DECA_SE_GUIDE_GLAD);
    fn_1_5760();
    fn_1_58B8(lbl_1_data_BF8[charNo1], 0);
    fn_1_58B8(lbl_1_data_BF8[charNo2], 1);
    fn_1_58B8(lbl_1_data_BF8[charNo3], 2);
    fn_1_5550(DECA_MESS(0xF));
    fn_1_5818();
}

void fn_1_6B04(void)
{
    HuAudFXPlay(DECA_SE_GUIDE_GLAD);
    fn_1_5760();
    fn_1_5550(DECA_MESS(0x10));
    fn_1_5818();
}

/* Same as fn_1_6984 in the second window. Unused. */
void fn_1_6B3C(s32 charNo)
{
    HuAudFXPlay(DECA_SE_GUIDE_GLAD);
    fn_1_58F4(lbl_1_data_BF8[charNo], 0);
    fn_1_5584(DECA_MESS(0xD));
    fn_1_5610();
    fn_1_55E4();
    fn_1_5858();
}

/* Same as fn_1_69E0 in the second window. Unused. */
void fn_1_6B9C(s32 charNo1, s32 charNo2)
{
    HuAudFXPlay(DECA_SE_GUIDE_GLAD);
    fn_1_58F4(lbl_1_data_BF8[charNo1], 0);
    fn_1_58F4(lbl_1_data_BF8[charNo2], 1);
    fn_1_5584(DECA_MESS(0xE));
    fn_1_5610();
    fn_1_55E4();
    fn_1_5858();
}

/* Same as fn_1_6A60 in the second window. Unused. */
void fn_1_6C20(s32 charNo1, s32 charNo2, s32 charNo3)
{
    HuAudFXPlay(DECA_SE_GUIDE_GLAD);
    fn_1_58F4(lbl_1_data_BF8[charNo1], 0);
    fn_1_58F4(lbl_1_data_BF8[charNo2], 1);
    fn_1_58F4(lbl_1_data_BF8[charNo3], 2);
    fn_1_5584(DECA_MESS(0xF));
    fn_1_5610();
    fn_1_55E4();
    fn_1_5858();
}

/* Same as fn_1_6B04 in the second window. Unused. */
void fn_1_6CC8(void)
{
    HuAudFXPlay(DECA_SE_GUIDE_GLAD);
    fn_1_5584(DECA_MESS(0x10));
    fn_1_5610();
    fn_1_55E4();
    fn_1_5858();
}

/* Asks whether to play again; 0 is yes. */
s32 fn_1_6D04(void)
{
    fn_1_5760();
    fn_1_5550(DECA_MESS(0x11));
    fn_1_5818();
    return fn_1_5884(-1);
}

/* Explains the rules. */
void fn_1_6D3C(void)
{
    HuAudFXPlay(DECA_SE_GUIDE_TALK);
    fn_1_5760();
    fn_1_5550(DECA_MESS(0x12));
    fn_1_5818();
}

/* Ceremony of the five event mode: says that nothing is saved (guess). */
void fn_1_6D74(void)
{
    fn_1_5760();
    fn_1_5550(DECA_MESS(0x49));
    fn_1_5818();
}

/* Inserts the record of an event into the message, digit by digit. */
void fn_1_6DA4(s16 eventNo)
{
    s32 record;
    s16 i;
    s32 digit;

    if (eventNo == 0 || eventNo == 1 || eventNo == 2 || eventNo == 4 || eventNo == 5 || eventNo == 7 || eventNo == 9) {
        /* Time: seconds, then hundredths. */
        record = GwCommon.decaMgRecord[eventNo];
        if (record > DECA_RECORD_TIME_MAX) {
            record = DECA_RECORD_TIME_MAX;
        }
        if (record < 0) {
            record = 0;
        }
        record = (record - record % 60) / 60;
        fn_1_58B8(lbl_1_data_C48[0], lbl_1_data_C28[1]);
        fn_1_58B8(lbl_1_data_C48[0], lbl_1_data_C28[2]);
        i = 0;
        while (i < 2 && record > 0) {
            digit = record % 10;
            record = (record - digit) / 10;
            fn_1_58B8(lbl_1_data_C48[digit], lbl_1_data_C28[2 - i]);
            i++;
        }
        fn_1_58B8(DECA_MESS(0x33), lbl_1_data_C28[3]);
        record = GwCommon.decaMgRecord[eventNo];
        if (record > DECA_RECORD_TIME_MAX) {
            record = DECA_RECORD_TIME_MAX;
        }
        if (record < 0) {
            record = 0;
        }
        record = record % 60;
        record = 100.0f * (0.016666668f * record);
        fn_1_58B8(lbl_1_data_C48[0], lbl_1_data_C28[4]);
        fn_1_58B8(lbl_1_data_C48[0], lbl_1_data_C28[5]);
        i = 0;
        while (i < 2 && record > 0) {
            digit = record % 10;
            record = (record - digit) / 10;
            fn_1_58B8(lbl_1_data_C48[digit], lbl_1_data_C28[5 - i]);
            i++;
        }
    } else if (eventNo == 3 || eventNo == 6) {
        record = GwCommon.decaMgRecord[eventNo];
        if (record > DECA_RECORD_NUM_MAX) {
            record = DECA_RECORD_NUM_MAX;
        }
        if (record < 0) {
            record = 0;
        }
        fn_1_58B8(lbl_1_data_C48[0], lbl_1_data_C28[3]);
        i = 0;
        while (i < 4 && record > 0) {
            digit = record % 10;
            record = (record - digit) / 10;
            fn_1_58B8(lbl_1_data_C48[digit], lbl_1_data_C28[3 - i]);
            i++;
        }
        fn_1_58B8(DECA_MESS(0x35), lbl_1_data_C28[4]);
    } else {
        record = GwCommon.decaMgRecord[eventNo];
        if (record > DECA_RECORD_NUM_MAX) {
            record = DECA_RECORD_NUM_MAX;
        }
        if (record < 0) {
            record = 0;
        }
        fn_1_58B8(lbl_1_data_C48[0], lbl_1_data_C28[3]);
        i = 0;
        while (i < 4 && record > 0) {
            digit = record % 10;
            record = (record - digit) / 10;
            fn_1_58B8(lbl_1_data_C48[digit], lbl_1_data_C28[3 - i]);
            i++;
        }
        fn_1_58B8(DECA_MESS(0x34), lbl_1_data_C28[4]);
    }
}

/* Comment of the guide after a round: the first of eight situations that fits. */
void fn_1_7334(void)
{
    s32 roundNum;
    s32 voice;
    u32 mess;
    s32 average;
    s32 i;
    s32 sum;
    s16 playerNo[DECA_PLAYER_MAX];
    s16 rank[DECA_PLAYER_MAX];
    s16 top[3];
    DECA_BOARD *board = lbl_1_bss_140->data;

    sum = 0;
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        sum += MgModeScore[i];
    }
    average = sum / 4;
    fn_1_9A4C(playerNo, rank);
    roundNum = MgModePlayNum + 1;
    OSReport("ave:%d\n", average);
    OSReport("gnum:%d\n", roundNum);
    fn_1_5760();
    if (average >= roundNum * 700) {
        OSReport("MES01 全員の総合平均がステージｘ700以上\n");
        mess = lbl_1_data_C70[0][fn_1_7E6C()];
        voice = lbl_1_data_CF0[0][fn_1_7E6C()];
    } else if (average <= roundNum * 200) {
        OSReport("MES02 全員の総合平均がステージｘ２００以下\n");
        mess = lbl_1_data_C70[1][fn_1_7E6C()];
        voice = lbl_1_data_CF0[1][fn_1_7E6C()];
    } else if (fn_1_7DD8(average, MgModeScore[0], roundNum * 80) && fn_1_7DD8(average, MgModeScore[1], roundNum * 80)
        && fn_1_7DD8(average, MgModeScore[2], roundNum * 80) && fn_1_7DD8(average, MgModeScore[3], roundNum * 80)) {
        OSReport("MES03 総合の平均格差がステージｘ80以内\n");
        mess = lbl_1_data_C70[2][fn_1_7E6C()];
        voice = lbl_1_data_CF0[2][fn_1_7E6C()];
    } else if (fn_1_7AA8(roundNum) != -1) {
        OSReport("MES04 総合一位と二位の差がステージｘ250以上\n");
        fn_1_58B8(lbl_1_data_BF8[lbl_1_bss_100[fn_1_7AA8(roundNum)]], 0);
        mess = lbl_1_data_C70[3][fn_1_7E6C()];
        voice = lbl_1_data_CF0[3][fn_1_7E6C()];
    } else if (fn_1_7BEC(roundNum, top) != -1) {
        OSReport("MES05 総合二位と三位の差がステージｘ250以上\n");
        fn_1_7BEC(roundNum, top);
        fn_1_58B8(lbl_1_data_BF8[lbl_1_bss_100[top[0]]], 0);
        fn_1_58B8(lbl_1_data_BF8[lbl_1_bss_100[top[1]]], 1);
        mess = lbl_1_data_C70[4][fn_1_7E6C()];
        voice = lbl_1_data_CF0[4][fn_1_7E6C()];
    } else if (fn_1_7848(top) != -1) {
        OSReport("MES06 ミニゲームが一位だったのに順位が上がらず（総合一位は除く）\n");
        fn_1_58B8(lbl_1_data_BF8[lbl_1_bss_100[top[0]]], 0);
        mess = lbl_1_data_C70[5][fn_1_7E6C()];
        voice = lbl_1_data_CF0[5][fn_1_7E6C()];
    } else if (fn_1_7E00() != -1) {
        OSReport("MES07 順位が上昇した\n");
        fn_1_58B8(lbl_1_data_BF8[lbl_1_bss_100[fn_1_7E00()]], 0);
        mess = lbl_1_data_C70[6][fn_1_7E6C()];
        voice = lbl_1_data_CF0[6][fn_1_7E6C()];
    } else {
        OSReport("MES08 それ以外\n");
        mess = lbl_1_data_C70[7][fn_1_7E6C()];
        voice = lbl_1_data_CF0[7][fn_1_7E6C()];
    }
    if (voice == 1) {
        HuAudFXPlay(DECA_SE_GUIDE_GLAD);
    } else if (voice == 2) {
        HuAudFXPlay(DECA_SE_GUIDE_TALK);
    } else {
        HuAudFXPlay(DECA_SE_GUIDE_SAD);
    }
    fn_1_5550(mess);
    fn_1_5818();
}

/* Looks for a winner of the last event whose rank did not change, the leader of the game left
 * out. Returns -1 when there is none. The original has no return statement for the case that
 * there is one. */
s16 fn_1_7848(s16 *playerNo)
{
    s16 i;
    s16 winner;
    DECA_BOARD *board = lbl_1_bss_140->data;

    if (MgModePlayNum + 1 == 1) {
        OSReport("１戦目は全員１位なので除外\n");
        return -1;
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (lbl_1_bss_18[i] == 0) {
            winner = lbl_1_bss_20[i];
            break;
        }
    }
    if (i == DECA_PLAYER_MAX) {
        return -1;
    }
    if (fn_1_79A8(winner) == -1) {
        OSReport("総合１位だったので除外:%d\n", i);
        return -1;
    }
    if (board[winner].rankPrev == board[winner].rank) {
        *playerNo = winner;
    } else {
        OSReport("ランクが変わったので除外\n");
        return -1;
    }
#ifdef TARGET_PC
    return 0;
#endif
}

/* -1 when the player leads the game (ties included), else 0. */
s16 fn_1_79A8(s32 playerNo)
{
    s16 order[DECA_PLAYER_MAX];
    s16 rank[DECA_PLAYER_MAX];
    s16 leader[DECA_PLAYER_MAX]; /* -1 ends the list */
    s16 i;
    s16 num;

    fn_1_9A4C(order, rank);
    num = 0;
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        leader[i] = -1;
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (rank[i] == 0) {
            leader[num] = order[i];
            num++;
        }
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (playerNo == leader[i]) {
            return -1;
        }
    }
    return 0;
}

/* The leading player when the lead over the second is at least 250 per round, else -1. */
s16 fn_1_7AA8(s32 roundNum)
{
    s16 playerNo[DECA_PLAYER_MAX];
    s16 rank[DECA_PLAYER_MAX];
    s16 i;
    s16 first;
    s16 second;

    fn_1_9A4C(playerNo, rank);
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (rank[i] == 0) {
            first = playerNo[i];
            break;
        }
    }
    if (i == DECA_PLAYER_MAX) {
        return -1;
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (rank[i] == 1) {
            second = playerNo[i];
            break;
        }
    }
    if (i == DECA_PLAYER_MAX) {
        return -1;
    }
    if (MgModeScore[first] - MgModeScore[second] >= roundNum * 250) {
        return first;
    }
    return -1;
}

/* 0 when the second player leads the third by at least 250 per round, else -1.
 * top gets the players at rank 0, 1 and 2. */
s16 fn_1_7BEC(s32 roundNum, s16 *top)
{
    s16 playerNo[DECA_PLAYER_MAX];
    s16 rank[DECA_PLAYER_MAX];
    s16 i;

    fn_1_9A4C(playerNo, rank);
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (rank[i] == 0) {
            top[0] = playerNo[i];
            break;
        }
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (rank[i] == 1) {
            top[1] = playerNo[i];
            break;
        }
    }
    if (i == DECA_PLAYER_MAX) {
        return -1;
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (rank[i] == 2) {
            top[2] = playerNo[i];
            break;
        }
    }
    if (i == DECA_PLAYER_MAX) {
        return -1;
    }
    if (MgModeScore[top[1]] - MgModeScore[top[2]] >= roundNum * 250) {
        return 0;
    }
    return -1;
}

/* Index of value in a list of four, or -1. Unused. */
s16 fn_1_7D7C(s16 *list, s16 value)
{
    s16 no = -1;
    s16 i;

    for (i = 0; i < 4; i++) {
        if (value == list[i]) {
            no = i;
            break;
        }
    }
    return no;
}

/* 1 when the score is within range of the average. */
s32 fn_1_7DD8(s32 average, s32 score, s32 range)
{
    if (score >= average - range && score <= average + range) {
        return 1;
    }
    return 0;
}

/* First player whose rank went up, or -1. */
s32 fn_1_7E00(void)
{
    DECA_BOARD *board = lbl_1_bss_140->data;
    s32 i;

    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (board[i].rankPrev > board[i].rank) {
            return i;
        }
    }
    return -1;
}

/* Stage of the game: the column of lbl_1_data_C70 and lbl_1_data_CF0. */
s32 fn_1_7E6C(void)
{
    DECA_WORK *work = (DECA_WORK *)MgModeWork;
    s32 stage;

    if (work->mode == DECA_MODE_FULL) {
        switch (MgModePlayNum) {
            case 0:
            case 1:
                stage = 0;
                break;
            case 2:
            case 3:
            case 4:
                stage = 1;
                break;
            case 5:
            case 6:
            case 7:
                stage = 2;
                break;
            case 8:
                stage = 3;
                break;
        }
    } else {
        stage = MgModePlayNum;
    }
    OSReport("Now Grp:%d", stage);
    return stage;
}
