"""
run_test.py — 自动化测试运行器（健壮版）
========================================
用法: python run_test.py [--timeout 30]

特性:
  - 所有子进程均设有超时，防止挂起
  - 烧录前自动清理占用 COM 口的残留进程
  - 串口监控限时捕获，检测到完成/崩溃自动关闭
  - 完整日志保存到 test_output.txt
  - 无需人工 Ctrl+] 中断
"""
import os
import sys
import subprocess
import serial
import time
import re
import signal
import argparse
from datetime import datetime

# ---- 配置 ----
IDF_PATH = r'C:\Users\ThinkPad\esp-idf-v5.4'
PYTHON_ENV = r'C:\Users\ThinkPad\.espressif\python_env\idf5.4_py3.12_env'
PROJECT_DIR = os.path.dirname(os.path.abspath(__file__))
PORT = 'COM14'
BAUD = 115200
DEFAULT_TIMEOUT = 30
OUTPUT_FILE = os.path.join(PROJECT_DIR, 'test_output.txt')

BUILD_TIMEOUT = 300   # 构建超时（秒）
FLASH_TIMEOUT = 60    # 烧录超时（秒）

os.environ['IDF_PATH'] = IDF_PATH
os.environ['IDF_PYTHON_ENV_PATH'] = PYTHON_ENV
IDF_PY = os.path.join(IDF_PATH, 'tools', 'idf.py')
PYTHON = os.path.join(PYTHON_ENV, 'Scripts', 'python.exe')


def kill_python():
    """强制终止所有 Python 进程以释放 COM 口"""
    try:
        subprocess.run(['taskkill', '/F', '/IM', 'python.exe'],
                      capture_output=True, timeout=5)
        time.sleep(1)
    except:
        pass


def run_idf(args, timeout=300):
    """运行 idf.py，带超时保护"""
    cmd = [PYTHON, IDF_PY] + args
    print(f"\n--- idf.py {' '.join(args)} (超时 {timeout}s) ---")
    try:
        result = subprocess.run(cmd, cwd=PROJECT_DIR,
                              capture_output=False, timeout=timeout)
        return result.returncode
    except subprocess.TimeoutExpired:
        print(f"!!! idf.py {' '.join(args)} 超时 ({timeout}s)，强制终止 !!!")
        kill_python()
        return -1
    except KeyboardInterrupt:
        print("!!! 用户中断 !!!")
        return -1


def monitor_serial(timeout_sec):
    """限时监控串口，自动检测完成/崩溃"""
    print(f"\n--- 串口监控 ({PORT}, {timeout_sec}s 超时) ---")
    lines = []

    try:
        ser = serial.Serial(PORT, BAUD, timeout=1)
        ser.reset_input_buffer()
        start = time.time()

        while time.time() - start < timeout_sec:
            try:
                line = ser.readline().decode('utf-8', errors='replace').strip()
                if line:
                    ts = datetime.now().strftime('%H:%M:%S')
                    lines.append(f"[{ts}] {line}")
                    print(line)

                    if '测试完成' in line or '空闲循环' in line:
                        print("\n>>> 测试完成，自动关闭 <<<")
                        time.sleep(0.3)
                        break
                    if 'Guru Meditation' in line:
                        print("\n!!! 崩溃检测，捕获 backtrace !!!")
                        for _ in range(25):
                            try:
                                bl = ser.readline().decode('utf-8', errors='replace').strip()
                                if bl:
                                    lines.append(f"[{ts}] {bl}")
                                    print(bl)
                            except:
                                break
                        break
            except (serial.SerialTimeoutException, UnicodeDecodeError):
                continue

        ser.close()
    except serial.SerialException as e:
        print(f"串口错误: {e}")
        return lines, {'crash': False, 'all_pass': False,
                       'passed': [], 'failed': [],
                       'output_file': OUTPUT_FILE}

    # 保存日志
    full = '\n'.join(lines)
    with open(OUTPUT_FILE, 'w', encoding='utf-8') as f:
        f.write(full)

    # 解析
    passed = [int(x) for x in re.findall(r'通过\s*(\d+)', full)]
    failed = [int(x) for x in re.findall(r'失败\s*(\d+)', full)]
    return lines, {
        'passed': passed, 'failed': failed,
        'all_pass': '全部通过' in full,
        'crash': 'Guru Meditation' in full,
        'output_file': OUTPUT_FILE
    }


def print_summary(s):
    print("\n" + "=" * 60)
    print("测试摘要")
    print("=" * 60)
    if s['crash']:
        print("❌ 固件崩溃！详见 test_output.txt")
    elif s['all_pass']:
        print("✅ 全部通过！")
    else:
        print(f"  通过: {sum(s['passed'])}, 失败: {sum(s['failed'])}")
    print(f"  日志: {s['output_file']}")
    print("=" * 60)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--timeout', type=int, default=DEFAULT_TIMEOUT)
    parser.add_argument('--skip-build', action='store_true')
    parser.add_argument('--monitor-only', action='store_true')
    args = parser.parse_args()
    os.chdir(PROJECT_DIR)

    if not args.monitor_only:
        # 1. 构建（超时保护）
        if not args.skip_build:
            print("\n" + "=" * 60)
            print("步骤 1/3: 构建")
            print("=" * 60)
            rc = run_idf(['build'], timeout=BUILD_TIMEOUT)
            if rc != 0:
                print(f"❌ 构建失败 (exit={rc})")
                sys.exit(1)

        # 2. 烧录（先清理 COM 口）
        print("\n" + "=" * 60)
        print("步骤 2/3: 烧录")
        print("=" * 60)
        kill_python()
        time.sleep(1)
        rc = run_idf(['-p', PORT, 'flash'], timeout=FLASH_TIMEOUT)
        if rc != 0:
            print(f"❌ 烧录失败 (exit={rc})")
            sys.exit(1)
        time.sleep(2)

    # 3. 监控
    print("\n" + "=" * 60)
    print("步骤 3/3: 串口监控")
    print("=" * 60)
    _, summary = monitor_serial(args.timeout)
    if summary:
        print_summary(summary)
    sys.exit(0 if (summary and summary['all_pass'] and not summary['crash']) else 1)


if __name__ == '__main__':
    main()
