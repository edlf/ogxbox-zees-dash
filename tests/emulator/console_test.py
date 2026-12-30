"""What the emulator checks have in common: each test gets its own freshly started console."""
import ftplib
import os
import shutil
import unittest

import environment
from console import Console


def entry(action, *arguments, text="Do it"):
    """A menu entry of Config.json."""
    return {"text": text, "action": action, **{f"arg{number}": argument for number, argument in enumerate(arguments, 1)}}


class ConsoleTest(unittest.TestCase):
    def setUp(self):
        self.folder = environment.RESULTS_FOLDER / self.id().partition(".")[2]
        shutil.rmtree(self.folder, ignore_errors=True)
        self.folder.mkdir(parents=True)
        self.addCleanup(self._remove_large_files)
        self.console = Console(self.folder, int(os.environ.get("DASH_TEST_SLOT", "0")))
        self.addCleanup(self.console.stop)
        self.addCleanup(self._keep_last_picture)

    def assert_same_files(self, found, expected):
        """Like assertEqual, without printing what is in the files."""
        self.assertEqual(sorted(found), sorted(expected))
        self.assertEqual([name for name in found if found[name] != expected[name]], [], "these files have other content")

    def assert_whole(self, found, expected):
        """Some files may be missing, but none is cut off or has other content."""
        self.assertEqual([name for name in found if found[name] != expected.get(name)], [], "these files aren't whole")

    def _keep_last_picture(self):
        if self.console.ftp is None:
            return
        try:
            self.console.screenshot("at the end")
        except ftplib.all_errors:
            pass  # It doesn't answer any more

    def _remove_large_files(self):
        for path in self.folder.iterdir():
            if path.suffix in (".qcow2", ".iso", ".img"):
                path.unlink()
        shutil.rmtree(self.folder / "disc", ignore_errors=True)
