"""Build + Flash + Monitor for XRS Gomoku (五子棋)"""
import os
import sys
import subprocess

os.environ['IDF_PATH'] = r'C:\Users\ThinkPad\esp-idf-v5.4'

project_dir = os.path.dirname(os.path.abspath(__file__))
idf_py = os.path.join(os.environ['IDF_PATH'], 'tools', 'idf.py')

os.chdir(project_dir)

def run(args):
    cmd = [sys.executable, idf_py] + args
    print(f"\n=== {' '.join(cmd)} ===")
    r = subprocess.run(cmd)
    if r.returncode != 0:
        print(f"FAILED: {args}")
        sys.exit(r.returncode)

run(['set-target', 'esp32'])
run(['build'])
run(['-p', 'COM14', 'flash', 'monitor'])
