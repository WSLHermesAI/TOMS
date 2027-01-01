#!/usr/bin/env python3
"""shared_folder_test.py -- two processes in cOnlyOne never overlap, and a stopped one leaves nothing locked."""
import os
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import shared_folder  # noqa: E402

CHILD = '''import sys, time
sys.path.insert(0, %r)
import shared_folder
with shared_folder.cOnlyOne(sys.argv[1]):
    print("in", flush=True)
    time.sleep(float(sys.argv[2]))
''' % HERE


def child(folder, seconds):
    p = subprocess.Popen([sys.executable, '-c', CHILD, folder, str(seconds)], stdout=subprocess.PIPE, text=True)
    assert p.stdout.readline().strip() == 'in'
    return p


def main():
    tmp = os.path.join(ROOT, 'Build', 'tmp')
    os.makedirs(tmp, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=tmp) as d:
        folder = os.path.join(d, 'models')
        p = child(folder, 1.0)
        t = time.time()
        with shared_folder.cOnlyOne(folder):
            waited = time.time() - t
        p.wait()
        assert waited > 0.5, 'went in while the other was in (%.2f s)' % waited
        p = child(folder, 60)   # stopped while it is in
        p.kill()
        p.wait()
        t = time.time()
        with shared_folder.cOnlyOne(folder):
            pass
        assert time.time() - t < 5, 'a stopped build left the folder locked'
    print('shared_folder: ok')
    return 0


if __name__ == '__main__':
    sys.exit(main())
