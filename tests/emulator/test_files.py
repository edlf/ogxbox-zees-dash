"""Copying, moving and deleting in the file manager, also when it's stopped halfway."""
import os

from console_test import ConsoleTest, entry

MEGABYTE = 1 << 20
X_IN_THE_DRIVE_LIST = 3
COPY, COPY_MISSING, MOVE, _, _, DELETE = range(6)  # The file manager's menu


class FileManagerTest(ConsoleTest):
    def open_with_marked(self, files):
        """Shows E:\\Files on the left with everything but keep.txt marked, and X: on the right."""
        self.console.start([entry("FileManager", "E:\\Files")])
        self.console.put_files("/E/Files", {**files, "zz keep.txt": b"keep"})
        self.before = self.console.names("/X")
        self.console.choose(0, pause=2)
        self.console.press("RT")
        self.console.choose(X_IN_THE_DRIVE_LIST, pause=1)
        self.console.press("LT", *["X"] * len({name.partition("/")[0] for name in files}))
        self.console.screenshot("marked")

    def arrived(self):
        """What came to X:, without what was there before."""
        found = {}
        for name in set(self.console.names("/X")) - set(self.before):
            is_folder = name == "sub"
            below = self.console.files(f"/X/{name}") if is_folder else {"": self.console.get(f"/X/{name}")}
            found.update({f"{name}/{path}".rstrip("/"): content for path, content in below.items()})
        return found

    def stop_halfway(self):
        self.console.wait_for_name("/X", "a.bin")
        self.console.stop_work()
        self.console.screenshot("stopped")

    def test_a_stopped_copy_leaves_only_whole_files_and_can_go_on(self):
        files = {name: os.urandom(12 * MEGABYTE) for name in ("sub/1.bin", "a.bin", "b.bin", "c.bin", "d.bin")}
        self.open_with_marked(files)
        self.console.choose_in_menu(COPY, pause=0)
        self.stop_halfway()
        halfway = self.arrived()
        self.assertLess(len(halfway), len(files))
        self.assert_whole(halfway, files)

        self.console.choose_in_menu(COPY_MISSING, pause=1.5)
        self.console.confirm(pause=5)
        self.console.screenshot("finished")
        self.assert_same_files(self.arrived(), files)
        self.assert_same_files(self.console.files("/E/Files"), {**files, "zz keep.txt": b"keep"})

    def test_a_stopped_move_loses_nothing(self):
        files = {name: os.urandom(12 * MEGABYTE) for name in ("sub/1.bin", "a.bin", "b.bin", "c.bin", "d.bin")}
        self.open_with_marked(files)
        self.console.choose_in_menu(MOVE, pause=0)
        self.stop_halfway()
        arrived, left = self.arrived(), self.console.files("/E/Files")
        self.assertEqual(left.pop("zz keep.txt"), b"keep")
        self.assert_whole(arrived, files)
        self.assert_same_files({**arrived, **left}, files)

    def test_deleting_takes_only_what_is_marked(self):
        self.open_with_marked({f"{folder}/{number}.txt": b"x" for folder in "abc" for number in range(5)})
        self.console.choose_in_menu(DELETE, pause=1)
        self.console.press("A", pause=1)  # Cancel
        self.assertEqual(self.console.names("/E/Files"), ["a", "b", "c", "zz keep.txt"])

        self.console.choose_in_menu(DELETE, pause=1)
        self.console.confirm(pause=2)
        self.assertEqual(self.console.names("/E/Files"), ["zz keep.txt"])
