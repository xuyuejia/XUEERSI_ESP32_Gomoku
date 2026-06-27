/**
 * ================================================================
 * alfabeta.cpp — Alpha-Beta 搜索引擎（Pela 移植）
 * ================================================================
 * 源文件:
 *   pela_source/alfabeta.cpp — alfabeta(), try4(), defend()
 *   pela_source/piskcomp.cpp — computer1(), firstMove(), databaseMove()
 *   (GPLv3, (C) Petr Lastovicka)
 *
 * 实现 Pela AI 的完整搜索流水线:
 *   firstMove → try4(0) → try4(1) → getBestEval
 *   → 迭代加深(computer1: attack→test→defend)
 * ================================================================
 */

#include <string.h>
#include <stdlib.h>   /* abs */
#include <stdint.h>

/* 平台适配 */
#ifdef TESTING
#else
  #include "esp_timer.h"
  #include "esp_log.h"
#endif

#include "alfabeta.h"
#include "evaluate.h"

/* ================================================================
 * 日志标签
 * ================================================================ */
#ifndef TESTING
  static const char *TAG __attribute__((unused)) = "ALFA";
#else
  #define TAG "ALFA"
#endif

/* ================================================================
 * 搜索常量
 * ================================================================ */
#define MOVE_NUM1  -3   /* 低分候选格基础数 */
#define MOVE_NUM2   2   /* 低分候选格深度系数 */

/* ================================================================
 * 搜索状态（static，跨函数共享）
 * ================================================================ */
static bool careful;    /* 精细搜索标志 */

/* ================================================================
 * distance — 棋盘距离（切比雪夫距离）
 * ================================================================ */
int distance(Psquare p1, Psquare p2)
{
    int dx = abs(p1->x - p2->x);
    int dy = abs(p1->y - p2->y);
    return (dx > dy) ? dx : dy;
}

/* ================================================================
 * notInWinMove — 检查格子是否在 winMoves 缓冲区中
 * ================================================================ */
bool notInWinMove(Psquare p)
{
    return !p || p->inWinMoves >= UwinMoves || *p->inWinMoves != p;
}

/* ================================================================
 * addWinMove — 将格子加入 winMoves 缓冲区（去重）
 * ================================================================ */
void addWinMove(Psquare p)
{
    if (p->inWinMoves >= UwinMoves || *p->inWinMoves != p) {
        if (UwinMoves >= winMoves1 + MWINMOVES) { return; }
        p->inWinMoves = UwinMoves;
        *UwinMoves++ = p;
    }
}

/* ================================================================
 * checkForbid — 禁手检查
 *
 * 五子棋规则不需要禁手检查，始终返回 false。
 * 若需支持 Renju 规则，从 piskcomp.cpp:294 移植完整实现。
 * ================================================================ */
bool checkForbid(Psquare p, int player)
{
    (void)p;
    (void)player;
    return false; /* 无禁手规则 */
}

/* ================================================================
 * alfabeta — Alpha-Beta 递归搜索核心
 *
 * 参数:
 *   player1   — 当前要落子的玩家 (0=AI, 1=对手)
 *   UcurMoves — 候选着法缓冲区（curMoves 中当前可用位置）
 *   logWin    — 1=记录 win 组合到 winMoves1
 *   last1     — 上一手己方棋
 *   last2     — 上一手对方棋
 *   strike    — 0=防守模式, 1=攻击模式
 *
 * 返回:
 *   >0 = 当前玩家必胜
 *    0 = 局势不明（达到深度限制）
 *   <0 = 当前玩家必败
 * ================================================================ */
static int alfabeta(int player1, Psquare *UcurMoves, int logWin,
                    Psquare last1, Psquare last2, int strike)
{
    Psquare p, *q, *t, pDefend, *defendMoves1,
            *defendMoves2, *UwinMoves0, *badMoves;
    int y, m;
    int i, j, s, n;
    int pr, hr;
    int mustDefend, mustAttack, mayAttack;
    static int cnt;

    /* 超时检查：每 1000 节点检查一次 */
    if (--cnt < 0) {
        cnt = 1000;
        if (esp_timer_get_time() / 1000 > (uint64_t)terminateAI) {
            terminateAI = 2;
        }
    }
    benchmark++;

    /* 己方已有活四 → 必胜 */
    p = goodMoves[3][player1];
    if (p) {
        do {
            if (!(false && checkForbid(p, player1))) {
                if (logWin && strike) addWinMove(p);
                return 1000 - dpth; /* 必胜 */
            }
            p = p->h[player1].nxt;
        } while (p);
    }

    int player2 = 1 - player1;

    /* 对方有活四 → 必须应对 */
    p = goodMoves[3][player2];
    if (p) {
        do {
            if (!(false && checkForbid(p, player2))) {
                /* 对方已有活四，尝试防守 */
                p->z = player1 + 1;
                evaluate(p);
                y = -alfabeta(player2, UcurMoves, logWin,
                              last2, last1, strike ^ 1);
                p->z = 0;
                evaluate(p);
                if (logWin && y && ((y > 0) == strike))
                    addWinMove(p);
                return y;
            }
            p = p->h[player2].nxt;
        } while (p);
    }

    /* ----------------------------------------------------------------
     * 收集候选着法 → 排序插入 curMoves 缓冲区
     * ---------------------------------------------------------------- */
    Psquare *Utahy0 = UcurMoves;
    if (strike) hr = player1; else hr = player2;
    mustDefend = mustAttack = mayAttack = 0;
    pDefend = nullptr;

    /* 己方高分格 → 候选（攻击候选） */
    p = goodMoves[2][player1];
    if (p) {
        mustAttack++;
        do {
            /* 三连 + 双开放 → 必胜 */
            if (!logWin && p->h[player1].pv >= H31) {
                if (!dpth) bestMove = p;
                return 999 - dpth;
            }
            if (UcurMoves == curMoves + MCURMOVES) break;
            /* 按评分降序插入 */
            pr = p->h[hr].pv;
            for (q = UcurMoves++; q > Utahy0 &&
                 (*(q - 1))->h[hr].pv < pr; q--) {
                *q = *(q - 1);
            }
            *q = p;
            p = p->h[player1].nxt;
        } while (p);
    }
    defendMoves1 = UcurMoves;

    /* 对方高分格 → 候选（防守候选） */
    for (p = goodMoves[2][player2]; p; p = p->h[player2].nxt) {
        if (p->h[player2].pv >= H30 + H21) {
            if (!mustDefend) mustDefend = 1;
            if (p->h[player2].pv >= H31) mustDefend = 2;
        } else {
            if (mustAttack) continue;
        }
        pDefend = p;
        if (UcurMoves == curMoves + MCURMOVES) break;
        pr = p->h[hr].pv;
        for (q = UcurMoves++; q > defendMoves1 &&
             (*(q - 1))->h[hr].pv < pr; q--) {
            *q = *(q - 1);
        }
        *q = p;
    }
    defendMoves2 = UcurMoves;

    /* 达到深度限制 → 返回平局 */
    if (dpth >= depth) {
        depthReached = true;
        if (!mustAttack && !mustDefend) return 0;
    } else if (!terminateAI) {
        /* 扩展防守候选 */
        if (pDefend) {
            for (i = 0; i < 8; i++) {
                s = diroff[i];
                p = pDefend; nxtP(p, 1);
                for (j = 0; j < 4 && (p->z != 3); j++, nxtP(p, 1)) {
                    if (p->h[player2].i == 1) {
                        if (UcurMoves == curMoves + MCURMOVES) break;
                        pr = p->h[hr].pv;
                        for (q = UcurMoves++; q > defendMoves2 &&
                             (*(q - 1))->h[hr].pv < pr; q--) {
                            *q = *(q - 1);
                        }
                        *q = p;
                    }
                }
            }
        } else if (!strike) {
            for (p = goodMoves[1][player2]; p; p = p->h[player2].nxt) {
                if ((!last2 || distance(p, last2) < 7) &&
                    (!mustAttack || p->h[player2].pv >= H30)) {
                    if (UcurMoves == curMoves + MCURMOVES) break;
                    pr = p->h[hr].pv;
                    for (q = UcurMoves++; q > defendMoves2 &&
                         (*(q - 1))->h[hr].pv < pr; q--) {
                        *q = *(q - 1);
                    }
                    *q = p;
                }
            }
        }
        defendMoves2 = UcurMoves;

        /* 扩展攻击候选 */
        if (strike || careful || !pDefend) {
            if (last1 && !mustDefend) {
                for (i = 0; i < 8; i++) {
                    s = diroff[i];
                    p = last1; nxtP(p, 1);
                    for (j = 0; j < 4 && (p->z != 3); j++, nxtP(p, 1)) {
                        if (p->h[player1].i == 1) {
                            mayAttack = 1;
                            if (!mustDefend || p->h[player1].pv >= H30) {
                                if (UcurMoves == curMoves + MCURMOVES) break;
                                pr = p->h[hr].pv;
                                for (q = UcurMoves++; q > defendMoves2 &&
                                     (*(q - 1))->h[hr].pv < pr; q--) {
                                    *q = *(q - 1);
                                }
                                *q = p;
                            }
                        }
                    }
                }
            } else {
                for (p = goodMoves[1][player1]; p; p = p->h[player1].nxt) {
                    if (UcurMoves == curMoves + MCURMOVES) break;
                    mayAttack = 1;
                    if (!mustDefend || p->h[player1].pv >= H30) {
                        if (UcurMoves == curMoves + MCURMOVES) break;
                        pr = p->h[hr].pv;
                        for (q = UcurMoves++; q > defendMoves2 &&
                             (*(q - 1))->h[hr].pv < pr; q--) {
                            *q = *(q - 1);
                        }
                        *q = p;
                    }
                }
            }
        }

        /* 低分候选格补充 */
        badMoves = UcurMoves;
        if (!last1 && !last2 && !pDefend &&
            (UwinMoves == winMoves1 || !strike || player1)) {
            n = MOVE_NUM1 + depth * MOVE_NUM2 -
                (int)(UcurMoves - Utahy0);
            if (n > 0) {
                for (p = boardb; p < boardk; p++) {
                    pr = p->h[hr].pv;
                    if (pr > H11 && pr < H21) {
                        for (q = UcurMoves; q > badMoves &&
                             (*(q - 1))->h[hr].pv < pr; q--) {
                            *q = *(q - 1);
                        }
                        *q = p;
                        if (n > 0) { UcurMoves++; n--; }
                    }
                }
            }
        }
    }

    if (Utahy0 == UcurMoves) return 0;
    if (strike && !mayAttack && pDefend && !mustAttack) return 0;

    /* ----------------------------------------------------------------
     * 遍历候选着法 → 递归评估
     * ---------------------------------------------------------------- */
    UwinMoves0 = UwinMoves;
    m = -0x7ffe;
    for (t = Utahy0; t < UcurMoves; t++) {
        p = *t;
        if (!dpth && loss4 && strike && notInWinMove(p)) continue;
        if (false && checkForbid(p, player1)) continue;

        /* 模拟落子 */
        p->z = player1 + 1;
        evaluate(p);
        dpth++;

        /* 递归搜索 */
        y = -alfabeta(player2, UcurMoves, logWin, last2,
                       (t >= defendMoves1 && t < defendMoves2)
                           ? last1 : p,
                       strike ^ 1);

        /* 撤销落子 */
        p->z = 0;
        evaluate(p);
        dpth--;

        if (y > 0) {
            /* 当前玩家必胜 */
            if (!dpth) bestMove = p;
            if (!strike) UwinMoves = UwinMoves0;
            else if (logWin) addWinMove(p);
            return y;
        }
        if (y == 0) {
            if (!strike) {
                UwinMoves = UwinMoves0;
                if (!dpth) bestMove = p;
                return y;
            }
            m = y;
        } else {
            if (y >= m) {
                if (logWin && !strike) addWinMove(p);
                if (!dpth) {
                    if (y > m || p->h[player2].pv >
                        bestMove->h[player2].pv)
                        bestMove = p;
                }
                m = y;
            }
        }
    }

    return m;
}

/* ================================================================
 * alfabeta — 对外接口（包装静态递归函数）
 * ================================================================ */
int alfabeta(bool _careful, int strike, int player1,
             int logWin, Psquare last)
{
    careful = _careful;
    return alfabeta(player1, curMoves, logWin, last, nullptr, strike);
}

/* ================================================================
 * try4 — 强制攻防搜索（活四/冲四，无深度限制）
 *
 * 当一方形成活四或冲四时，胜负迫在眉睫。
 * try4 不限制搜索深度，专用于:
 *   - try4(0): AI 能否立即取胜？
 *   - try4(1): 对手能否立即取胜？如何防守？
 * ================================================================ */
static Psquare try4(int player1, Psquare last)
{
    int i, j, s;
    Psquare p, p2 = nullptr, y = nullptr, result = nullptr;

    /* 模拟落子 */
    last->z = player1 + 1;
    evaluate(last);

    if (!goodMoves[3][1 - player1]) {
        p2 = goodMoves[3][player1];
        if (p2) {
            /* 对方只有一种防守 → 模拟防守 */
            p2->z = 2 - player1;
            evaluate(p2);

            p = goodMoves[3][player1];
            if (p) {
                addWinMove(p);
                result = p;
            } else {
                p = goodMoves[3][1 - player1];
                if (p) {
                    if (p->h[player1].pv >= H30) {
                        y = try4(player1, p);
                        if (y) result = p;
                    }
                } else {
                    /* 搜索 last 周围的活三 */
                    for (i = 0; i < 8; i++) {
                        s = diroff[i];
                        p = last; nxtP(p, 1);
                        for (j = 0; j < 4 && (p->z != 3);
                             j++, nxtP(p, 1)) {
                            if (p->h[player1].pv >= H30) {
                                y = try4(player1, p);
                                if (y) { result = p; goto e; }
                            }
                        }
                    }
                }
            }
        e:
            p2->z = 0;
            evaluate(p2);
        }
    }

    last->z = 0;
    evaluate(last);
    if (result) {
        addWinMove(p2);
        addWinMove(last);
    }
    return result;
}

/* ================================================================
 * try4 — 对外接口：遍历所有活三候选格
 * ================================================================ */
Psquare try4(int player1)
{
    Psquare p, y = nullptr, *t;
    int j;

    /* 查找 player1 的活三候选 */
    t = curMoves;
    for (j = 1; j <= 2; j++) {
        for (p = goodMoves[j][player1]; p; p = p->h[player1].nxt) {
            if (p->h[player1].pv >= H30) {
                if (t == curMoves + MCURMOVES) break;
                *t++ = p;
            }
        }
    }
    for (t--; t >= curMoves; t--) {
        p = *t;
        y = try4(player1, p);
        if (y) {
            evalWinMoves();
            return p;
        }
    }
    return nullptr;
}

/* ================================================================
 * defend — 防守搜索
 *
 * 在 winMoves1 候选列表中逐一尝试防守，
 * 找到最能限制对手攻击的着法。
 * ================================================================ */
int defend(void)
{
    Psquare p;
    int m, mv, mh, y, yh, Nwins, i, j, jm = 0, e, mi;
    const int player1 = 0;
    const int player2 = 1;
    static int winIndex[MWINMOVES];

    dpth++;
    Nwins = (int)(UwinMoves - winMoves1);

    for (i = 0; i < Nwins; i++) {
        winIndex[i] = i;
    }

    mh = m = -0x7ffe;
    for (i = 0; Nwins > 0 && i < DEFEND_MAX; i++) {
        /* 找评分最高的候选 */
        mv = -0x7ffe;
        for (j = Nwins - 1; j >= 0; j--) {
            e = winEval[winIndex[j]];
            if (e > mv) { mv = e; jm = j; }
        }
        if (mv < H12) break;

        /* 从列表中移除该候选 */
        mi = winIndex[jm];
        p = winMoves1[mi];
        Nwins--;
        winIndex[jm] = winIndex[Nwins];

        /* 模拟落子并搜索对手攻击 */
        p->z = player1 + 1;
        evaluate(p);
        y = -alfabeta(carefulDefend, 1, player2, 0);
        p->z = 0;
        evaluate(p);

        /* 综合评分 */
        yh = mv + y * 20;
        if (yh > mh) {
            m = y;
            mh = yh;
            bestMove = p;
            if (y > 0 || (y == 0 && !winMove[player1])) {
                holdMove = p;
                break; /* 防住了 */
            }
        } else if (y < 0) {
            winEval[mi] -= LOST_DECR;
        }
    }
    if (m < 0 && holdMove) bestMove = holdMove;
    dpth--;
    return m;
}

/* ================================================================
 * computer1 — 单深度迭代搜索步骤
 *
 * 每步包含三个阶段:
 *   1. ATTACK  — 搜索己方必胜序列
 *   2. TEST    — 搜索对方必胜威胁（生成 winMoves1）
 *   3. DEFEND  — 防守对方威胁
 * ================================================================ */
void computer1(void)
{
    int y = 0;
    const int player1 = 0, player2 = 1;

    if (loss4) {
        winMove[player2] = loss4;
        winMoveDepth[player2] = 10;
        y = -1;
    }
    bestMove = nullptr;

    /* === 阶段 1: 攻击搜索 === */
    if (!attackDone && (!loss4 || winMove[player1])) {
        depthReached = false;

        if (winMove[player1]) {
            y = alfabeta(carefulAttack, 1, player1, 0, winMove[player1]);
            if (y <= 0) {
                if (winMoveDepth[player1] <= depth)
                    winMove[player1] = nullptr;
            }
        }
        if (!bestMove) {
            y = alfabeta(carefulAttack, 1, player1, 0);
        }
        if (y > 0 && bestMove) {
            doMove(bestMove);
            winMove[player1] = bestMove;
            winMoveDepth[player1] = depth;
            if (!carefulAttack)
                carefulAttack = true;
            else
                terminateAI = 3; /* 找到必胜 */
            return;
        }
        if (!depthReached) attackDone = true;
    }

    /* === 阶段 2: 测试搜索（分析对手威胁） === */
    if (UwinMoves == winMoves1 && !testDone) {
        depthReached = false;
        y = 0;
        if (winMove[player2]) {
            y = alfabeta(false, 1, player2, 1, winMove[player2]);
            if (y <= 0) {
                if (winMoveDepth[player2] <= depth)
                    winMove[player2] = nullptr;
                UwinMoves = winMoves1;
            }
        }
        if (y <= 0) {
            y = alfabeta(false, 1, player2, 1);
            if (y > 0) {
                winMove[player2] = bestMove;
                winMoveDepth[player2] = depth;
            } else {
                UwinMoves = winMoves1;
            }
        }
        if (y > 0) evalWinMoves();
        if (!depthReached) testDone = true;
    }

    /* === 阶段 3: 防守搜索 === */
    if (UwinMoves > winMoves1 && !defendDone &&
        (!defendDone1 || carefulDefend)) {
        depthReached = false;
        bestMove = nullptr;
        y = defend();
        if (!bestMove) {
            y = alfabeta(true, 0, player1, 0);
        }
        if (!depthReached) {
            if (!carefulDefend) defendDone1 = true;
            else defendDone = true;
        }
        if (y < 0) carefulDefend = true;
        doMove(bestMove);
    }
}

/* ================================================================
 * databaseMove — 开局库查表
 *
 * 从 data[] 数组中匹配当前局面，支持 8 种对称变换。
 * 匹配成功后随机选择后续着法。
 * ================================================================ */
void databaseMove(void)
{
    extern const signed char data[]; /* 来自 evaluate.cpp */
    const signed char *s, *sn;
    Psquare p, k;
    int i, x, y, x1, y1, flip, len1, len2;
    int left, top, right, bottom;

    if (moves == blockCount) return;

    /* 计算已占区域边界 */
    for (p = boardb; p->z != 1 && p->z != 2; p++);
    left = p->x;
    for (k = boardk - 1; k->z != 1 && k->z != 2; k--);
    right = k->x;
    top = bottom = k->y;
    for (; p < k; p++) {
        if (p->z == 1 || p->z == 2) {
            amax(top, p->y);
            amin(bottom, p->y);
        }
    }

    /* 在 data[] 中搜索匹配的开局 */
    for (s = data; ; s = sn) {
        len1 = *s++;
        len2 = *s++;
        sn = s + 2 * (len1 + len2);
        if (len1 != moves) {
            if (len1 < moves) return;
            continue;
        }

        /* 尝试所有对称变换 */
        for (flip = 0; flip < 8; flip++) {
            for (i = 0; ; i++) {
                x1 = s[2 * i];
                y1 = s[2 * i + 1];
                if (i == len1) {
                    /* 开局匹配成功 → 随机选后继 */
                    s += 2 * (len1 + rnd(len2));
                    x1 = *s++;
                    y1 = *s;
                }
                switch (flip) {
                    case 0: x = left + x1;   y = top + y1;    break;
                    case 1: x = right - x1;  y = top + y1;    break;
                    case 2: x = left + x1;   y = bottom - y1; break;
                    case 3: x = right - x1;  y = bottom - y1; break;
                    case 4: x = left + y1;   y = top + x1;    break;
                    case 5: x = right - y1;  y = top + x1;    break;
                    case 6: x = left + y1;   y = bottom - x1; break;
                    default:x = right - y1;  y = bottom - x1; break;
                }
                p = Square(x, y);
                if (i == len1) {
                    const int B = 4;
                    if (x >= B && y >= B && x < width - B &&
                        y < height - B)
                        doMove(p);
                    return;
                }
                if (p->z != 2 - (i & 1)) break;
            }
        }
    }
}

/* ================================================================
 * firstMove — 开局策略
 *
 * 处理前几手棋:
 *   moves==0 → 天元附近随机开局
 *   moves==2 → 响应对方第 2 手
 *   其他     → 开局库查表 + 四子判胜/防
 * ================================================================ */
void firstMove(void)
{
    if (moves == 0) {
        /* 首手：天元附近随机 */
        doMove(Square(width / 2 + rnd(5) - 2,
                       height / 2 + rnd(5) - 2));
        return;
    }

    if (moves == 2) {
        /* 第 3 手（响应对方第 2 手） */
        Psquare p, p1 = nullptr, p2 = nullptr;
        int i, y1, y2;

        for (p = boardb; p < boardk; p++) {
            if (p->z == 1) p1 = p;  /* 己方 */
            if (p->z == 2) p2 = p;  /* 对方 */
        }

        y1 = 5; y2 = 0;
        for (i = 0; i < 8; i++) {
            y1 += nxtS(p1, i)->h[0].pv;
            y2 += nxtS(p2, i)->h[1].pv;
        }
        /* 在受威胁更大的棋子旁落子 */
        doMove(nxtS(y1 > y2 ? p1 : p2, rnd(8)));
    }

    /* 开局库查表 */
    databaseMove();

    /* 己方有活四 → 直接取胜 */
    if (goodMoves[3][0]) {
        doMove(goodMoves[3][0]);
        return;
    }

    /* 对方有活四 → 防守 */
    doMove(goodMoves[3][1]);
}
