/* mgdecadll: result board, ranks and scores. */
#include "REL/mgdecadll.h"

/* .bss, declared last address first. */
s16 lbl_1_bss_14E; /* esprite: board with the totals */
s16 lbl_1_bss_14C; /* esprite: plate behind the points of the last event */
s16 lbl_1_bss_144[DECA_PLAYER_MAX]; /* 1 once the player's pad has rumbled for the row change */
OMOBJ *lbl_1_bss_140; /* result board, data is DECA_BOARD[4] */
HuVec2f lbl_1_bss_138; /* board position; y slides in and out */
s16 lbl_1_bss_134; /* DECA_BOARD_* */
s32 lbl_1_bss_130; /* only cleared */

/* .data of the result board. Positions are offsets on the board, one entry per row. */
HuVec2f lbl_1_data_F20 = { 232.0f, 128.0f };
HuVec2f lbl_1_data_F28[DECA_PLAYER_MAX] = { { 0.0f, 0.0f }, { 0.0f, 40.0f }, { 0.0f, 80.0f }, { 0.0f, 120.0f } }; /* rank label */
HuVec2f lbl_1_data_F48[DECA_PLAYER_MAX] = { { 52.0f, 0.0f }, { 52.0f, 40.0f }, { 52.0f, 80.0f }, { 52.0f, 120.0f } }; /* face */
HuVec2f lbl_1_data_F68[DECA_PLAYER_MAX] = { { 168.0f, 160.0f }, { 168.0f, 200.0f }, { 168.0f, 240.0f }, { 168.0f, 280.0f } }; /* face on the screen, for the row change */
HuVec2f lbl_1_data_F88[DECA_PLAYER_MAX] = { { 88.0f, 0.0f }, { 88.0f, 40.0f }, { 88.0f, 80.0f }, { 88.0f, 120.0f } }; /* first digit of the total */
HuVec2f lbl_1_data_FA8 = { 232.0f, 60.0f };
HuVec2f lbl_1_data_FB0[DECA_PLAYER_MAX] = { { 280.0f, 0.0f }, { 280.0f, 40.0f }, { 280.0f, 80.0f }, { 280.0f, 120.0f } }; /* first digit of the award */
u32 lbl_1_data_FD0[4] = { DECA_DATA(0x26), DECA_DATA(0x27), DECA_DATA(0x28), DECA_DATA(0x29) }; /* rank labels */
u32 lbl_1_data_FE0[12] = { /* face per charNo */
    DECA_DATA(0x2A), DECA_DATA(0x2B), DECA_DATA(0x2C), DECA_DATA(0x2D), DECA_DATA(0x2E), DECA_DATA(0x2F),
    DECA_DATA(0x30), DECA_DATA(0x31), DECA_DATA(0x32), DECA_DATA(0x33), DECA_DATA(0x34), DECA_DATA(0x35)
};

/* Creates the result board object and all its sprites. */
void fn_1_7F2C(void)
{
    OMOBJ *obj;
    DECA_BOARD *board;
    s16 i;
    s16 j;

    obj = omAddObjEx(lbl_1_bss_114, 102, 0, 0, -1, fn_1_8270);
    lbl_1_bss_140 = obj;
    obj->stat |= 0x100;
    obj->work[0] = obj->work[1] = obj->work[2] = obj->work[3] = 0;
    obj->data = HuMemDirectMallocNum(HEAP_HEAP, DECA_PLAYER_MAX * sizeof(DECA_BOARD), HU_MEMNUM_OVL);
    memset(obj->data, 0, DECA_PLAYER_MAX * sizeof(DECA_BOARD));
    board = obj->data;
    lbl_1_bss_138.x = 56.0f;
    lbl_1_bss_138.y = 0.0f;
    lbl_1_bss_14E = espEntry(DECA_DATA(0x23), 0x180, 0);
    lbl_1_bss_14C = espEntry(DECA_DATA(0x24), 0x100, 0);
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        for (j = 0; j < 4; j++) {
            board[i].rankSpr[j] = espEntry(lbl_1_data_FD0[j], 0x100, 0);
            espPriSet(board[i].rankSpr[j], 0x100);
        }
        board[i].faceSpr = espEntry(lbl_1_data_FE0[lbl_1_bss_100[i]], 0x100, 0);
        for (j = 0; j < 5; j++) {
            board[i].scoreSpr[j] = espEntry(DECA_DATA(0x25), 0x100, 0);
            espPriSet(board[i].scoreSpr[j], 0x100);
        }
        for (j = 0; j < 4; j++) {
            board[i].awardSpr[j] = espEntry(DECA_DATA(0x25), 0x100, 0);
            espPriSet(board[i].awardSpr[j], 0x100);
        }
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        fn_1_AE18(i, i);
        fn_1_90F4(i);
        fn_1_9440(i);
    }
    fn_1_95B0(0);
    fn_1_9614();
    lbl_1_bss_134 = DECA_BOARD_IDLE;
    lbl_1_bss_130 = 0;
}

/* Object function of the result board: counts the award into the total and plays the row change. */
void fn_1_8270(OMOBJ *obj)
{
    s16 num;
    DECA_BOARD *board;
    HuVec2f pos;
    s16 i;
    s16 changeNum;

    board = obj->data;
    switch (lbl_1_bss_134) {
    case DECA_BOARD_COUNT_START:
        lbl_1_bss_134 = DECA_BOARD_COUNT;
        /* one sound for all, kept by the first player with points */
        for (i = 0; i < DECA_PLAYER_MAX; i++) {
            if (MgModeInt[i] > 0) {
                lbl_1_data_AEC[i] = HuAudFXPlay(0x3D7);
                return;
            }
        }
        break;
    case DECA_BOARD_COUNT:
        for (i = 0; i < DECA_PLAYER_MAX; i++) {
            if (MgModeInt[i] > 10) {
                MgModeScore[i] += 10;
                MgModeInt[i] -= 10;
            } else {
                MgModeScore[i] += MgModeInt[i];
                MgModeInt[i] = 0;
            }
            fn_1_90F4(i);
        }
        num = 1;
        for (i = 0; i < DECA_PLAYER_MAX; i++) {
            if (MgModeInt[i] > 0) {
                num = 0;
            }
        }
        if (num != 0) {
            lbl_1_bss_134 = DECA_BOARD_COUNT_END;
            if (lbl_1_data_AEC[0] >= 0) {
                HuAudFXStop(lbl_1_data_AEC[0]);
                lbl_1_data_AEC[0] = -1;
            }
            if (lbl_1_data_AEC[1] >= 0) {
                HuAudFXStop(lbl_1_data_AEC[1]);
                lbl_1_data_AEC[1] = -1;
            }
            if (lbl_1_data_AEC[2] >= 0) {
                HuAudFXStop(lbl_1_data_AEC[2]);
                lbl_1_data_AEC[2] = -1;
            }
            if (lbl_1_data_AEC[3] >= 0) {
                HuAudFXStop(lbl_1_data_AEC[3]);
                lbl_1_data_AEC[3] = -1;
            }
        }
        break;
    case DECA_BOARD_COUNT_END:
        for (i = 0; i < DECA_PLAYER_MAX; i++) {
            fn_1_90F4(i);
        }
        lbl_1_bss_134 = DECA_BOARD_IDLE;
        break;
    case DECA_BOARD_RANK_HIDE:
        fn_1_99A4();
        i = 0;
        num = 0;
        for (; i < DECA_PLAYER_MAX; i++) {
            if (board[i].rowNext != board[i].row) {
                num++;
            }
        }
        if (obj->work[0] < 80 && num != 0) {
            for (i = 0; i < DECA_PLAYER_MAX; i++) {
                fn_1_9440(i);
            }
            if (obj->work[0] % 20 == 0) {
                num = obj->work[0] / 20;
                num = 3 - num;
                for (i = 0; i < DECA_PLAYER_MAX; i++) {
                    if (num == board[i].row && board[i].row != board[i].rowNext) {
                        fn_1_94B0(i);
                    }
                }
            }
            obj->work[0]++;
        } else {
            lbl_1_bss_134 = DECA_BOARD_RANK_MOVE;
            if (num == 0) {
                lbl_1_bss_134 = DECA_BOARD_RANK_SHOW;
            }
            obj->work[0] = obj->work[1] = obj->work[2] = obj->work[3] = 0;
            lbl_1_bss_144[0] = lbl_1_bss_144[1] = lbl_1_bss_144[2] = lbl_1_bss_144[3] = 0;
        }
        break;
    case DECA_BOARD_RANK_MOVE:
        /* work[i]: 0 = aside (right when falling, left when rising), 1 = to the new row, 2 = back */
        num = 0;
        for (i = 0; i < DECA_PLAYER_MAX; i++) {
            if (board[i].rowNext != board[i].row) {
                if (lbl_1_bss_144[i] == 0) {
                    omVibrate(i, 30, 7, 3);
                    lbl_1_bss_144[i] = 1;
                }
                num++;
                espPosGet(board[i].faceSpr, &pos.x, &pos.y);
                if (board[i].rowNext > board[i].row) {
                    if (obj->work[i] == 0) {
                        if (30.0f + lbl_1_data_F68[board[i].row].x > pos.x) {
                            pos.x += 5.0f;
                        }
                        if (30.0f + lbl_1_data_F68[board[i].row].x <= pos.x) {
                            pos.x = 30.0f + lbl_1_data_F68[board[i].row].x;
                            obj->work[i]++;
                        }
                    } else if (obj->work[i] == 1) {
                        if (lbl_1_data_F68[board[i].rowNext].y > pos.y) {
                            pos.y += 5.0f;
                        }
                        if (lbl_1_data_F68[board[i].rowNext].y <= pos.y) {
                            pos.y = lbl_1_data_F68[board[i].rowNext].y;
                            obj->work[i]++;
                        }
                    } else if (obj->work[i] == 2) {
                        if (lbl_1_data_F68[board[i].rowNext].x < pos.x) {
                            pos.x -= 5.0f;
                        }
                        if (lbl_1_data_F68[board[i].rowNext].x >= pos.x) {
                            pos.x = lbl_1_data_F68[board[i].rowNext].x;
                            obj->work[i] = 0;
                            board[i].rowPrev = board[i].row;
                            board[i].row = board[i].rowNext;
                        }
                    }
                }
                if (board[i].rowNext < board[i].row) {
                    if (obj->work[i] == 0) {
                        if (lbl_1_data_F68[board[i].row].x - 30.0f < pos.x) {
                            pos.x -= 5.0f;
                        }
                        if (lbl_1_data_F68[board[i].row].x - 30.0f >= pos.x) {
                            pos.x = lbl_1_data_F68[board[i].row].x - 30.0f;
                            obj->work[i]++;
                        }
                    } else if (obj->work[i] == 1) {
                        if (lbl_1_data_F68[board[i].rowNext].y < pos.y) {
                            pos.y -= 5.0f;
                        }
                        if (lbl_1_data_F68[board[i].rowNext].y >= pos.y) {
                            pos.y = lbl_1_data_F68[board[i].rowNext].y;
                            obj->work[i]++;
                        }
                    } else if (obj->work[i] == 2) {
                        if (lbl_1_data_F68[board[i].rowNext].x > pos.x) {
                            pos.x += 5.0f;
                        }
                        if (lbl_1_data_F68[board[i].rowNext].x <= pos.x) {
                            pos.x = lbl_1_data_F68[board[i].rowNext].x;
                            obj->work[i] = 0;
                            board[i].rowPrev = board[i].row;
                            board[i].row = board[i].rowNext;
                        }
                    }
                }
                espPosSet(board[i].faceSpr, pos.x, pos.y);
            }
        }
        if (num == 0) {
            lbl_1_bss_134 = DECA_BOARD_RANK_SHOW;
            obj->work[0] = obj->work[1] = obj->work[2] = obj->work[3] = 0;
        }
        break;
    case DECA_BOARD_RANK_SHOW:
        i = 0;
        changeNum = 0;
        for (; i < DECA_PLAYER_MAX; i++) {
            if (board[i].rowNext != board[i].row) {
                changeNum++;
            }
            if (board[i].rankNext != board[i].rank) {
                changeNum++;
            }
        }
        if (obj->work[0] < 60 && changeNum != 0) {
            if (obj->work[0] % 15 == 0) {
                num = obj->work[0] / 15;
                num = 3 - num;
                for (i = 0; i < DECA_PLAYER_MAX; i++) {
                    if (num == board[i].row) {
                        fn_1_90F4(i);
                        fn_1_9440(i);
                        fn_1_9880(i);
                        if (board[i].rankNext != board[i].rank) {
                            HuAudFXPlay(0x3D8);
                            OSReport("RANK CHG\n");
                        }
                    }
                }
            }
            obj->work[0]++;
        } else {
            fn_1_9780();
            lbl_1_bss_134 = DECA_BOARD_IDLE;
            obj->work[0] = obj->work[1] = obj->work[2] = obj->work[3] = 0;
        }
        break;
    default:
        lbl_1_bss_134 = DECA_BOARD_IDLE;
        break;
    case DECA_BOARD_IDLE:
        break;
    }
}

/* Rumbles the pads of the players whose rank changed. Unused. */
void fn_1_9028(void)
{
    DECA_BOARD *board = lbl_1_bss_140->data;
    s16 i;

    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (board[i].rank < board[i].rankPrev) {
            omVibrate(i, 20, 7, 3);
        }
        if (board[i].rank > board[i].rankPrev) {
            omVibrate(i, 20, 7, 3);
        }
    }
}

/* Shows the digits of a player's total and of the points still to count, without leading zeros. */
void fn_1_90F4(s16 playerNo)
{
    DECA_BOARD *board = lbl_1_bss_140->data;
    s16 digit[5];
    s16 score;
    s32 i;

    score = MgModeScore[playerNo];
    for (i = 0; i < 5; i++) {
        digit[4 - i] = score % 10;
        if (score <= 0) {
            digit[4 - i] = -1;
        } else {
            score -= digit[4 - i];
            score /= 10;
        }
    }
    if (digit[4] < 0) {
        digit[4] = 0;
    }
    for (i = 0; i < 5; i++) {
        if (digit[i] == -1) {
            espDispOff(board[playerNo].scoreSpr[i]);
        } else {
            espDispOn(board[playerNo].scoreSpr[i]);
            espBankSet(board[playerNo].scoreSpr[i], digit[i]);
        }
    }
    score = MgModeInt[playerNo];
    for (i = 0; i < 4; i++) {
        digit[3 - i] = score % 10;
        if (score <= 0) {
            digit[3 - i] = -1;
        } else {
            score -= digit[3 - i];
            score /= 10;
        }
    }
    if (digit[3] < 0) {
        digit[3] = 0;
    }
    for (i = 0; i < 4; i++) {
        if (digit[i] == -1) {
            espDispOff(board[playerNo].awardSpr[i]);
        } else {
            espDispOn(board[playerNo].awardSpr[i]);
            espBankSet(board[playerNo].awardSpr[i], digit[i]);
        }
    }
}

/* Refreshes the digits of every player. */
void fn_1_9400(void)
{
    s32 i;

    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        fn_1_90F4(i);
    }
}


/* Hides the award digits of a player. */
void fn_1_9440(s16 playerNo)
{
    DECA_BOARD *board = lbl_1_bss_140->data;
    s32 i;

    for (i = 0; i < 4; i++) {
        espDispOff(board[playerNo].awardSpr[i]);
    }
}

/* Hides a player's rank label and digits, and the plate behind the award digits. */
void fn_1_94B0(s16 playerNo)
{
    s16 i;
    DECA_BOARD *board = lbl_1_bss_140->data;

    for (i = 0; i < 4; i++) {
        espDispOff(board[playerNo].rankSpr[i]);
    }
    for (i = 0; i < 5; i++) {
        espDispOff(board[playerNo].scoreSpr[i]);
    }
    espDispOff(lbl_1_bss_14C);
    for (i = 0; i < 4; i++) {
        espDispOff(board[playerNo].awardSpr[i]);
    }
}

/* Shows or hides the plate behind the award digits. */
void fn_1_95B0(s16 dispF)
{
    DECA_BOARD *board = lbl_1_bss_140->data;

    if (dispF) {
        espDispOn(lbl_1_bss_14C);
    } else {
        espDispOff(lbl_1_bss_14C);
    }
}

/* Sorts the rows by the totals at once and sets the rank labels. The original picks the label sprites
 * by row i, not by playerNo[i]. */
void fn_1_9614(void)
{
    s16 playerNo[DECA_PLAYER_MAX];
    s16 rank[DECA_PLAYER_MAX];
    s16 i;
    DECA_BOARD *board = lbl_1_bss_140->data;
    s16 j;

    fn_1_9A4C(playerNo, rank);
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        for (j = 0; j < 4; j++) {
            espDispOff(board[i].rankSpr[j]);
        }
        espDispOn(board[i].rankSpr[rank[i]]);
        board[playerNo[i]].rankPrev = board[playerNo[i]].rank;
        board[playerNo[i]].rank = rank[i];
        board[playerNo[i]].rankNext = rank[i];
        fn_1_AE18(playerNo[i], i);
    }
}

/* Ends the rank change: like fn_1_9614, but leaves the labels alone. */
void fn_1_9780(void)
{
    s16 playerNo[DECA_PLAYER_MAX];
    s16 rank[DECA_PLAYER_MAX];
    s16 i;
    DECA_BOARD *board = lbl_1_bss_140->data;

    fn_1_9A4C(playerNo, rank);
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        board[playerNo[i]].rankPrev = board[playerNo[i]].rank;
        board[playerNo[i]].rank = rank[i];
        board[playerNo[i]].rankNext = rank[i];
        fn_1_AE18(playerNo[i], i);
    }
}


/* Puts one player on the new row with the new rank label. */
void fn_1_9880(s16 playerNo)
{
    s16 order[DECA_PLAYER_MAX];
    s16 rank[DECA_PLAYER_MAX];
    s16 i;
    s16 row;
    DECA_BOARD *board = lbl_1_bss_140->data;

    fn_1_9A4C(order, rank);
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        if (playerNo == order[i]) {
            row = i;
        }
    }
    for (i = 0; i < 4; i++) {
        espDispOff(board[order[row]].rankSpr[i]);
    }
    espDispOn(board[order[row]].rankSpr[rank[row]]);
    fn_1_AE18(order[row], row);
}

/* Sets the rank and row every player moves to. */
void fn_1_99A4(void)
{
    s16 playerNo[DECA_PLAYER_MAX];
    s16 rank[DECA_PLAYER_MAX];
    s16 i;
    DECA_BOARD *board = lbl_1_bss_140->data;

    fn_1_9A4C(playerNo, rank);
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        board[playerNo[i]].rankNext = rank[i];
        board[playerNo[i]].rowNext = i;
    }
}

/* Sorts the players by their totals, best first; rank[i] is the rank of playerNo[i], ties share one. */
void fn_1_9A4C(s16 *playerNo, s16 *rank)
{
    s16 rankTemp[DECA_PLAYER_MAX];
    s16 i;
    s16 j;
    s16 temp;

    /* rank holds the scores until the end. */
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        playerNo[i] = i;
        rank[i] = MgModeScore[i];
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        for (j = i + 1; j < DECA_PLAYER_MAX; j++) {
            if (rank[i] < rank[j]) {
                temp = rank[i];
                rank[i] = rank[j];
                rank[j] = temp;
                temp = playerNo[i];
                playerNo[i] = playerNo[j];
                playerNo[j] = temp;
            }
        }
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        rankTemp[i] = i;
    }
    for (i = 1; i < DECA_PLAYER_MAX; i++) {
        if (rank[i] == rank[i - 1]) {
            rankTemp[i] = rankTemp[i - 1];
        }
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        rank[i] = rankTemp[i];
    }
}

/* Same as fn_1_9A4C by the points of the last event. */
void fn_1_9C30(s16 *playerNo, s16 *rank)
{
    s16 rankTemp[DECA_PLAYER_MAX];
    s16 i;
    s16 j;
    s16 temp;

    /* rank holds the scores until the end. */
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        playerNo[i] = i;
        rank[i] = MgModeInt[i];
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        for (j = i + 1; j < DECA_PLAYER_MAX; j++) {
            if (rank[i] < rank[j]) {
                temp = rank[i];
                rank[i] = rank[j];
                rank[j] = temp;
                temp = playerNo[i];
                playerNo[i] = playerNo[j];
                playerNo[j] = temp;
            }
        }
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        rankTemp[i] = i;
    }
    for (i = 1; i < DECA_PLAYER_MAX; i++) {
        if (rank[i] == rank[i - 1]) {
            rankTemp[i] = rankTemp[i - 1];
        }
    }
    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        rank[i] = rankTemp[i];
    }
}

/* Score curve per event: up to 11 points, ascending minigame scores. */
DECA_BAND lbl_1_data_1038[DECA_MG_MAX][DECA_BAND_MAX] = {
    { { 1, 0, 0 }, { 1, 900, 500 }, { 1, 1800, 700 }, { 1, 2700, 800 }, { 1, 3000, 900 }, { 1, 3300, 950 }, { 1, 3600, 1000 } },
    { { 1, 2400, 1000 }, { 1, 2700, 700 }, { 1, 3000, 450 }, { 1, 3300, 250 }, { 1, 3600, 120 }, { 1, 3900, 50 }, { 1, 5400, 0 } },
    { { 1, 1500, 1000 }, { 1, 1800, 750 }, { 1, 2100, 500 }, { 1, 2400, 300 }, { 1, 2700, 150 }, { 1, 3000, 50 }, { 1, 5400, 0 } },
    { { 1, 0, 0 }, { 1, 50, 340 }, { 1, 100, 520 }, { 1, 150, 700 }, { 1, 200, 850 }, { 1, 250, 950 }, { 1, 300, 1000 } },
    { { 1, 240, 1000 }, { 1, 420, 700 }, { 1, 600, 450 }, { 1, 1200, 200 }, { 1, 1800, 100 }, { 1, 3600, 50 }, { 1, 5400, 0 } },
    { { 1, 0, 0 }, { 1, 600, 50 }, { 1, 1200, 100 }, { 1, 1800, 200 }, { 1, 2400, 400 }, { 1, 3000, 650 }, { 1, 3600, 1000 } },
    { { 1, 1500, 1000 }, { 1, 1800, 700 }, { 1, 2100, 400 }, { 1, 2400, 250 }, { 1, 2700, 150 }, { 1, 3000, 50 }, { 1, 5400, 0 } },
    { { 1, 0, 0 }, { 1, 5, 250 }, { 1, 10, 500 }, { 1, 15, 700 }, { 1, 20, 900 }, { 1, 25, 1000 } },
    { { 1, 0, 0 }, { 1, 300, 250 }, { 1, 600, 500 }, { 1, 900, 700 }, { 1, 1200, 850 }, { 1, 1500, 950 }, { 1, 1800, 1000 } },
    { { 1, 0, 0 }, { 1, 2000, 250 }, { 1, 5000, 500 }, { 1, 6000, 700 }, { 1, 7000, 850 }, { 1, 8000, 950 }, { 1, 10000, 1000 } }
};

/* Points of a player for an event: GwPlayer[].mgScore put on the event's score curve. */
s32 fn_1_9E18(s16 eventNo, s16 playerNo)
{
    f32 range;
    f32 ratio;
    f32 delta;
    s32 score;
    s32 mgScore;
    s32 award;
    s16 i;

    if (eventNo >= DECA_MG_MAX) {
        return 0;
    }
    mgScore = GwPlayer[playerNo].mgScore;
    score = mgScore;
    OSReport("MGNUN:%d PL:%d REC:%d\n", eventNo, playerNo, score);
    i = award = 0;
    for (i = 0; i < DECA_BAND_MAX && lbl_1_data_1038[eventNo][i].validF != 0; i++) {
        if (score <= 0) {
            award = 0;
        } else if (lbl_1_data_1038[eventNo][i].score >= score && i == 0) {
            award = lbl_1_data_1038[eventNo][i].award;
        } else if (lbl_1_data_1038[eventNo][i].score <= score && lbl_1_data_1038[eventNo][i + 1].validF == 0) {
            award = lbl_1_data_1038[eventNo][i].award;
        } else if (lbl_1_data_1038[eventNo][i].score <= score && score <= lbl_1_data_1038[eventNo][i + 1].score
            && lbl_1_data_1038[eventNo][i + 1].validF != 0) {
            range = lbl_1_data_1038[eventNo][i + 1].score - lbl_1_data_1038[eventNo][i].score;
            delta = score - lbl_1_data_1038[eventNo][i].score;
            ratio = 0.0f;
            if (0.0f != range) {
                ratio = delta / range;
            }
            range = lbl_1_data_1038[eventNo][i + 1].award - lbl_1_data_1038[eventNo][i].award;
            range *= ratio;
            award = range + lbl_1_data_1038[eventNo][i].award;
        }
    }
    return award;
}

/* Stores a player's award, and a human's score when it is the best of this game. Events 3, 7 and 9
 * keep the highest score, the others the lowest. */
void fn_1_A24C(s16 eventNo, s16 playerNo)
{
    s32 score;
    s32 mgScore;

    GwMgDecaScore[playerNo].mgScore[eventNo] = MgModeInt[playerNo];
    mgScore = GwPlayer[playerNo].mgScore;
    score = mgScore;
    if (GwPlayerConf[playerNo].iscom == 0) {
        if (eventNo != 3 && eventNo != 7 && eventNo != 9 && MgModeInt[eventNo + 4] > score && score > 0) {
            MgModeInt[eventNo + 4] = score;
        }
        if ((eventNo == 3 || eventNo == 7 || eventNo == 9) && MgModeInt[eventNo + 4] < score && score > 0) {
            MgModeInt[eventNo + 4] = score;
        }
    }
}

/* End of a full game: stores the totals and enters the humans into the saved ranking. */
void fn_1_A3BC(void)
{
    s16 i;

    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        GwMgDecaScore[i].charNo = GwPlayerConf[i].charNo;
        GwMgDecaScore[i].finalScore = MgModeScore[i];
        if (GwPlayerConf[i].iscom == 0) {
            fn_1_A488(i);
        }
    }
}

/* Inserts a player's total into the saved ranking and lowers the saved record of each event.
 * Both conditions on the event number are wrong in the original; the intent was that events 3, 7
 * and 9 keep the highest score. The first loop never does anything, the second one leaves out
 * only event 9. */
void fn_1_A488(s16 playerNo)
{
    GW_DECA_SCORE score;
    GW_DECA_SCORE temp;
    s16 i;

    score = GwMgDecaScore[playerNo];
    for (i = 0; i < 10; i++) {
        if (score.charNo < 0) {
            break;
        }
        if (GwCommon.decaScore[i].charNo < 0 || GwCommon.decaScore[i].finalScore <= score.finalScore) {
            temp = GwCommon.decaScore[i];
            GwCommon.decaScore[i] = score;
            score = temp;
        }
    }
    for (i = 0; i < DECA_MG_MAX; i++) {
        if (i == 3 && i == 7 && i == 9 && GwCommon.decaMgRecord[i] < MgModeInt[i + 4]) {
            GwCommon.decaMgRecord[i] = MgModeInt[i + 4];
        }
    }
    for (i = 0; i < DECA_MG_MAX; i++) {
        if ((i != 3 || i != 7) && i != 9 && GwCommon.decaMgRecord[i] > MgModeInt[i + 4] && MgModeInt[i + 4] > 0) {
            GwCommon.decaMgRecord[i] = MgModeInt[i + 4];
        }
    }
}


/* Slides the board in from below the screen. */
void fn_1_A850(void)
{
    f32 angle = 0.0f;
    f32 y;
    s32 i;

    while (TRUE) {
        y = 120.0 + 256.0 * sin(M_PI * angle / 180.0);
        angle += 2.0f;
        if (angle >= 90.0f) {
            break;
        }
        lbl_1_bss_138.y = y;
        for (i = 0; i < DECA_PLAYER_MAX; i++) {
            fn_1_9880(i);
        }
        HuPrcVSleep();
    }
}

/* Same as fn_1_A850 but stops 40 higher, for the ceremony. */
void fn_1_AA38(void)
{
    f32 angle = 0.0f;
    f32 y;
    s32 i;

    while (TRUE) {
        y = 120.0 + 256.0 * sin(M_PI * angle / 180.0) - 40.0;
        angle += 2.0f;
        if (angle >= 90.0f) {
            break;
        }
        lbl_1_bss_138.y = y;
        for (i = 0; i < DECA_PLAYER_MAX; i++) {
            fn_1_9880(i);
        }
        HuPrcVSleep();
    }
}

/* Slides the board out. */
void fn_1_AC30(void)
{
    f32 angle = 0.0f;
    f32 y;
    s32 i;

    while (TRUE) {
        y = 376.0 - 376.0 * sin(M_PI * angle / 180.0);
        angle += 2.0f;
        if (angle >= 90.0f) {
            break;
        }
        lbl_1_bss_138.y = y;
        for (i = 0; i < DECA_PLAYER_MAX; i++) {
            fn_1_9880(i);
        }
        HuPrcVSleep();
    }
}

/* Puts all sprites of a player on a row of the board. */
void fn_1_AE18(s16 playerNo, s16 row)
{
    DECA_BOARD *board = lbl_1_bss_140->data;
    s16 i;

    board[playerNo].rowPrev = board[playerNo].row;
    board[playerNo].row = row;
    board[playerNo].rowNext = row;
    espPosSet(lbl_1_bss_14E, lbl_1_data_F20.x + lbl_1_bss_138.x, -296.0f + (lbl_1_data_F20.y + lbl_1_bss_138.y));
    for (i = 0; i < 4; i++) {
        espPosSet(board[playerNo].rankSpr[i], lbl_1_bss_138.x + (60.0f + lbl_1_data_F28[row].x),
            -296.0f + (lbl_1_bss_138.y + (80.0f + lbl_1_data_F28[row].y)));
    }
    espPosSet(board[playerNo].faceSpr, lbl_1_bss_138.x + (60.0f + lbl_1_data_F48[row].x),
        -296.0f + (lbl_1_bss_138.y + (80.0f + lbl_1_data_F48[row].y)));
    board[playerNo].facePos.x = lbl_1_bss_138.x + (60.0f + lbl_1_data_F48[row].x);
    board[playerNo].facePos.y = -296.0f + (376.0f + (80.0f + lbl_1_data_F48[row].y));
    for (i = 0; i < 5; i++) {
        espPosSet(board[playerNo].scoreSpr[i], lbl_1_bss_138.x + (60.0f + (lbl_1_data_F88[row].x + i * 24)),
            -296.0f + (lbl_1_bss_138.y + (80.0f + lbl_1_data_F88[row].y)));
    }
    espPosSet(lbl_1_bss_14C, 60.0f + lbl_1_data_FA8.x + lbl_1_bss_138.x, -296.0f + (80.0f + lbl_1_data_FA8.y + lbl_1_bss_138.y));
    for (i = 0; i < 4; i++) {
        espPosSet(board[playerNo].awardSpr[i], lbl_1_bss_138.x + (60.0f + (lbl_1_data_FB0[row].x + i * 24)),
            -296.0f + (lbl_1_bss_138.y + (80.0f + lbl_1_data_FB0[row].y)));
    }
}

/* 1 when nobody got points in the last event. */
s32 fn_1_B338(void)
{
    if (MgModeInt[0] == 0 && MgModeInt[1] == 0 && MgModeInt[2] == 0 && MgModeInt[3] == 0) {
        return 1;
    }
    return 0;
}

/* Starts adding the awards to the totals. */
void fn_1_B398(void)
{
    lbl_1_bss_134 = DECA_BOARD_COUNT_START;
    lbl_1_bss_140->work[0] = lbl_1_bss_140->work[1] = lbl_1_bss_140->work[2] = lbl_1_bss_140->work[3] = 0;
}

/* 1 when the board is idle. */
s16 fn_1_B3F0(void)
{
    if (lbl_1_bss_134 == DECA_BOARD_IDLE) {
        return 1;
    }
    return 0;
}

/* Starts sorting the rows by the new totals. */
void fn_1_B414(void)
{
    lbl_1_bss_134 = DECA_BOARD_RANK_HIDE;
    lbl_1_bss_140->work[0] = lbl_1_bss_140->work[1] = lbl_1_bss_140->work[2] = lbl_1_bss_140->work[3] = 0;
}


/* Hides the award digits of every player. */
void fn_1_B46C(void)
{
    s16 i;

    for (i = 0; i < DECA_PLAYER_MAX; i++) {
        fn_1_9440(i);
    }
}
