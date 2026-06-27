@echo off
REM ================================================================
REM XRS Gomoku — PC 端自动化测试一键运行
REM 用法: 在 tests/ 目录下运行 build.bat
REM 依赖: g++ (MinGW 或 ESP-IDF 自带)
REM ================================================================

setlocal enabledelayedexpansion

REM 查找 g++（优先用 ESP-IDF 自带的，其次 PATH 中的）
set "GXX=g++"
where g++ >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [FAIL] 找不到 g++，请安装 MinGW 或确保 ESP-IDF 环境已配置
    exit /b 1
)

set "STUBS=-Itests/stubs"
set "MAIN=-I../main"
set "CXXFLAGS=-std=c++11 -Wall -Wextra -DTESTING %STUBS% %MAIN%"

set "PASS=0"
set "FAIL=0"

echo ================================================================
echo XRS Gomoku — PC 自动化测试套件
echo ================================================================
echo.

REM ------------------------------------------------------------------
REM test_board — 棋盘模块测试
REM ------------------------------------------------------------------
echo [TEST] test_board.cpp ...
g++ %CXXFLAGS% test_board.cpp ../main/board.cpp -o test_board.exe 2>test_board.err
if %ERRORLEVEL% NEQ 0 (
    echo   [FAIL] 编译失败
    type test_board.err
    del test_board.err 2>nul
    set /a FAIL+=1
) else (
    test_board.exe
    if %ERRORLEVEL% EQU 0 (
        echo   [PASS] test_board
        set /a PASS+=1
    ) else (
        echo   [FAIL] test_board — 测试未通过
        set /a FAIL+=1
    )
    del test_board.exe 2>nul
    del test_board.err 2>nul
)

REM ------------------------------------------------------------------
REM test_evaluate — 评估引擎测试
REM ------------------------------------------------------------------
echo [TEST] test_evaluate.cpp ...
g++ %CXXFLAGS% test_evaluate.cpp ../main/evaluate.cpp ../main/board.cpp -o test_evaluate.exe 2>test_evaluate.err
if %ERRORLEVEL% NEQ 0 (
    echo   [FAIL] 编译失败
    type test_evaluate.err
    del test_evaluate.err 2>nul
    set /a FAIL+=1
) else (
    test_evaluate.exe
    if %ERRORLEVEL% EQU 0 (
        echo   [PASS] test_evaluate
        set /a PASS+=1
    ) else (
        echo   [FAIL] test_evaluate — 测试未通过
        set /a FAIL+=1
    )
    del test_evaluate.exe 2>nul
    del test_evaluate.err 2>nul
)

REM ------------------------------------------------------------------
REM test_alfabeta — 搜索引擎测试
REM ------------------------------------------------------------------
echo [TEST] test_alfabeta.cpp ...
g++ %CXXFLAGS% test_alfabeta.cpp ../main/alfabeta.cpp ../main/evaluate.cpp ../main/board.cpp -o test_alfabeta.exe 2>test_alfabeta.err
if %ERRORLEVEL% NEQ 0 (
    echo   [FAIL] 编译失败
    type test_alfabeta.err
    del test_alfabeta.err 2>nul
    set /a FAIL+=1
) else (
    test_alfabeta.exe
    if %ERRORLEVEL% EQU 0 (
        echo   [PASS] test_alfabeta
        set /a PASS+=1
    ) else (
        echo   [FAIL] test_alfabeta — 测试未通过
        set /a FAIL+=1
    )
    del test_alfabeta.exe 2>nul
    del test_alfabeta.err 2>nul
)

REM ------------------------------------------------------------------
REM test_game — 游戏逻辑测试
REM ------------------------------------------------------------------
echo [TEST] test_game.cpp ...
g++ %CXXFLAGS% test_game.cpp ../main/game.cpp ../main/board.cpp ../main/evaluate.cpp -o test_game.exe 2>test_game.err
if %ERRORLEVEL% NEQ 0 (
    echo   [FAIL] 编译失败
    type test_game.err
    del test_game.err 2>nul
    set /a FAIL+=1
) else (
    test_game.exe
    if %ERRORLEVEL% EQU 0 (
        echo   [PASS] test_game
        set /a PASS+=1
    ) else (
        echo   [FAIL] test_game — 测试未通过
        set /a FAIL+=1
    )
    del test_game.exe 2>nul
    del test_game.err 2>nul
)

REM ------------------------------------------------------------------
REM test_ai_bridge — AI 桥接 + 难度测试
REM ------------------------------------------------------------------
echo [TEST] test_ai_bridge.cpp ...
g++ %CXXFLAGS% test_ai_bridge.cpp ../main/ai_bridge.cpp ../main/board.cpp ../main/evaluate.cpp ../main/alfabeta.cpp ../main/game.cpp -o test_ai_bridge.exe 2>test_ai_bridge.err
if %ERRORLEVEL% NEQ 0 (
    echo   [FAIL] 编译失败
    type test_ai_bridge.err
    del test_ai_bridge.err 2>nul
    set /a FAIL+=1
) else (
    test_ai_bridge.exe
    if %ERRORLEVEL% EQU 0 (
        echo   [PASS] test_ai_bridge
        set /a PASS+=1
    ) else (
        echo   [FAIL] test_ai_bridge — 测试未通过
        set /a FAIL+=1
    )
    del test_ai_bridge.exe 2>nul
    del test_ai_bridge.err 2>nul
)

REM ------------------------------------------------------------------
REM 汇总
REM ------------------------------------------------------------------
echo.
echo ================================================================
echo 测试完成: 通过 !PASS! / 失败 !FAIL!
echo ================================================================

if !FAIL! GTR 0 exit /b 1
exit /b 0
