#!/usr/bin/env python3
"""shared_folder.py -- one web build at a time in Build/web-shared (docs/project/17_BUILD_SPEED.md §4).

The single-threaded and the multithreaded web build pack the same models and pictures, so both keep them in one folder and
the second finds everything made. When both are built at the same time, the second waits here until the first has packed.

    with shared_folder.cOnlyOne(folder):
        ...   # make the folder's files

The lock is the system's, on <folder>.lock: it goes by itself when a build is stopped, so nothing is ever left locked.
"""
import os
import time


class cOnlyOne:
    def __init__(self, folder):
        self.path = os.path.abspath(folder) + '.lock'
        self.file = None

    def try_lock(self):
        try:
            if os.name == 'nt':
                import msvcrt
                self.file.seek(0)
                msvcrt.locking(self.file.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock(self.file, fcntl.LOCK_EX | fcntl.LOCK_NB)
            return True
        except OSError:
            return False

    def __enter__(self):
        os.makedirs(os.path.dirname(self.path), exist_ok=True)
        self.file = open(self.path, 'a+b')
        if not self.try_lock():
            print('[web] the other web build is packing %s: waiting for it' % os.path.basename(self.path)[:-5], flush=True)
            while not self.try_lock():
                time.sleep(0.2)
        return self

    def __exit__(self, *_):
        self.file.close()   # (closing it also unlocks it)
        return False
