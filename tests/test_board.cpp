/**
 * ================================================================
 * test_board.cpp — 棋盘模块 PC 自动化测试
 * ================================================================
 * 编译: g++ -std=c++11 -DTESTING -Itests/stubs -I../main
 *        test_board.cpp ../main/board.cpp -o test_board.exe
 *
 * 测试覆盖:
 *   1. board_test_ping() 互操作
 *   2. board_init() 初始化不崩溃
 *   3. Square() 有效坐标返回非空
 *   4. 边界哨兵 z==3
 *   5. board_export() 全零
 *   6. sizeof(Tsquare) 合理性
 * ================================================================
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef TESTING
  /* stub 头文件已通过 -Itests/stubs 搜索 */
#endif

#include "board.h"

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) \
    printf("  [TEST] %s ... ", name)

#define CHECK(cond) \
    do { \
        if (cond) { \
            printf("PASS\n"); \
            tests_passed++; \
        } else { \
            printf("FAIL (%s:%d)\n", __FILE__, __LINE__); \
            tests_failed++; \
        } \
    } while(0)

/* ----------------------------------------------------------------
 * 测试 1: C/C++ 互操作
 * ---------------------------------------------------------------- */
static void test_ping(void)
{
    TEST("board_test_ping() == 42");
    CHECK(board_test_ping() == 42);
}

/* ----------------------------------------------------------------
 * 测试 2: board_init() 不崩溃
 * ---------------------------------------------------------------- */
static void test_init_no_crash(void)
{
    TEST("board_init() 不崩溃");
    board_init();  /* 内部会调用 malloc 分配内存 */
    CHECK(true);   /* 跑到这里说明没崩溃 */
}

/* ----------------------------------------------------------------
 * 测试 3: Square() 返回有效指针
 * ---------------------------------------------------------------- */
static void test_square_valid(void)
{
    TEST("Square(0,0) 和 Square(14,14) 非空");
    Psquare p00 = Square(0, 0);
    Psquare p1414 = Square(14, 14);
    CHECK(p00 != nullptr && p1414 != nullptr);
}

/* ----------------------------------------------------------------
 * 测试 4: 边界哨兵 z==3
 * ---------------------------------------------------------------- */
static void test_boundary_sentinel(void)
{
    TEST("边界格子 z==3 (Square(-1,0))");
    Psquare p = Square(-1, 0);
    CHECK(p != nullptr && p->z == 3);
}

/* ----------------------------------------------------------------
 * 测试 5: 空棋盘全为 0
 * ---------------------------------------------------------------- */
static void test_board_export_empty(void)
{
    TEST("board_export() 空棋盘全 0");
    uint8_t grid[15][15];
    board_export(grid);

    bool all_zero = true;
    for (int y = 0; y < 15 && all_zero; y++) {
        for (int x = 0; x < 15 && all_zero; x++) {
            if (grid[y][x] != 0) all_zero = false;
        }
    }
    CHECK(all_zero);
}

/* ----------------------------------------------------------------
 * 测试 6: 空棋格初始评估 pv==4
 * ---------------------------------------------------------------- */
static void test_empty_square_eval(void)
{
    TEST("空棋格 Square(7,7) 初始 pv==4");
    Psquare p = Square(7, 7);
    CHECK(p->h[0].pv == 4 && p->h[1].pv == 4);
}

/* ----------------------------------------------------------------
 * 测试 7: 方向偏移 diroff
 * ---------------------------------------------------------------- */
static void test_diroff(void)
{
    TEST("diroff[0]==sizeof(Tsquare) 且 diroff[4]==-diroff[0]");
    CHECK(diroff[0] == (int)sizeof(Tsquare) &&
          diroff[4] == -diroff[0]);
}

/* ----------------------------------------------------------------
 * 测试 8: nxtS 方向导航
 * ---------------------------------------------------------------- */
static void test_nxts_navigation(void)
{
    TEST("nxtS(Square(7,7), 0) 指向 Square(7,8)");
    Psquare p = Square(7, 7);
    Psquare q = nxtS(p, 0);  /* dir 0 = 南 (y+1) */
    CHECK(q != nullptr && q->x == 7 && q->y == 8);
}

/* ----------------------------------------------------------------
 * 主函数
 * ---------------------------------------------------------------- */
int main(void)
{
    printf("\n========================================\n");
    printf("test_board — 棋盘模块单元测试\n");
    printf("========================================\n\n");

    test_ping();
    test_init_no_crash();
    test_square_valid();
    test_boundary_sentinel();
    test_board_export_empty();
    test_empty_square_eval();
    test_diroff();
    test_nxts_navigation();

    printf("\n========================================\n");
    printf("结果: 通过 %d / 失败 %d\n", tests_passed, tests_failed);
    printf("========================================\n\n");

    return (tests_failed > 0) ? 1 : 0;
}
