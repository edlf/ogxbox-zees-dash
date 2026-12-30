"""Runs the emulator checks, several at once.

    python run.py                   all of them
    python run.py ftp_browser       those with this in their name
    python run.py --at-once 1       one after the other
"""
import argparse
import os
import queue
import subprocess
import sys
import threading
import time
import unittest

import environment


def test_names(suite):
    for test in suite:
        if isinstance(test, unittest.TestSuite):
            yield from test_names(test)
        else:
            yield test.id()


class TestRunner:
    def __init__(self, names):
        self._waiting = queue.SimpleQueue()
        for name in names:
            self._waiting.put(name)
        self._printing = threading.Lock()
        self.failed = []

    def run(self, at_once):
        workers = [threading.Thread(target=self._work, args=(slot,)) for slot in range(at_once)]
        for worker in workers:
            worker.start()
        for worker in workers:
            worker.join()

    def _work(self, slot):
        while True:
            try:
                name = self._waiting.get_nowait()
            except queue.Empty:
                return
            self._run_test(name, slot)

    def _run_test(self, name, slot):
        started = time.time()
        result = subprocess.run([sys.executable, "-m", "unittest", name], cwd=environment.TESTS_FOLDER, capture_output=True, text=True,
                                env={**os.environ, "DASH_TEST_SLOT": str(slot)})
        with self._printing:
            outcome = "FAILED" if result.returncode != 0 else "skipped" if "skipped=" in result.stderr else "ok"
            print(f"{outcome:7} {time.time() - started:4.0f} s  {name}", flush=True)
            if result.returncode != 0:
                self.failed.append(name)
                print(result.stderr, flush=True)


def main():
    parser = argparse.ArgumentParser(description="Runs the emulator checks.")
    parser.add_argument("filter", nargs="?", default="", help="only tests with this in their name")
    parser.add_argument("--at-once", type=int, default=2, help="how many emulators run at the same time (2)")
    arguments = parser.parse_args()
    try:
        environment.read_settings()
    except environment.SetupError as error:
        sys.exit(str(error))

    found = unittest.defaultTestLoader.discover(environment.TESTS_FOLDER)
    names = [name for name in test_names(found) if arguments.filter in name]
    if not names:
        sys.exit("No test has that in its name.")
    runner = TestRunner(names)
    runner.run(arguments.at_once)
    print(f"{len(names) - len(runner.failed)} of {len(names)} passed. Pictures of the screens are in {environment.RESULTS_FOLDER}")
    sys.exit(1 if runner.failed else 0)


if __name__ == "__main__":
    main()
