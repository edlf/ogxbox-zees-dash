"""Saved games, on the hard disk and on a memory unit."""
import os
import struct

from console_test import ConsoleTest, entry

UNIT_SIZE = 8 << 20
GAME = "aabbccdd"
SAVE = "0A1B2C3D4E5F"
ON_HARD_DISK = f"/E/UDATA/{GAME}"
COPY, MOVE = range(2)  # A save's menu


def make_memory_unit(path):
    """An empty FATX unit: a header, its table with only the root folder, and that folder."""
    block, cluster = 0x1000, 0x4000
    unit = bytearray(UNIT_SIZE)
    unit[0:block] = b"\xff" * block
    struct.pack_into("<4sIIIH", unit, 0, b"FATX", 0x12345678, cluster // 0x1000, 1, 0)
    struct.pack_into("<HH", unit, block, 0xFFF8, 0xFFFF)
    table_size = (UNIT_SIZE // cluster * 2 + block - 1) // block * block
    root = block + table_size
    unit[root:root + cluster] = b"\xff" * cluster
    path.write_bytes(unit)


def xbox_text(text):
    return b"\xff\xfe" + text.encode("utf-16-le")


class SavedGameTest(ConsoleTest):
    def open_game(self, file_size=700_000):
        """Shows the game's only save. Its files are in self.files, and its name comes before those already on the disk."""
        unit = self.folder / "memory unit.img"
        make_memory_unit(unit)
        self.console.start([entry("SavesManager")], memory_unit=unit)
        self.unit = "/" + next(drive for drive in self.console.drives() if drive in "HIJKLMNO")
        self.files = {f"{SAVE}/{name}.bin": os.urandom(file_size) for name in "abcd"}
        self.files[f"{SAVE}/SaveMeta.xbx"] = xbox_text("Name=My save\r\n")
        self.files["TitleMeta.xbx"] = xbox_text("[default]\r\nTitleName=!Test game\r\n")
        self.console.put_files(ON_HARD_DISK, self.files)
        self.console.choose(0, pause=2)
        self.console.press("A", pause=0.8)
        self.console.screenshot("save")

    def start(self, action):
        """Copies or moves the save to the memory unit, the only place to choose."""
        self.console.press("A", pause=0.8)
        self.console.choose(action, pause=0.8)
        self.console.press("A", pause=0)

    def on_unit(self):
        return self.console.files(f"{self.unit}/{GAME}") if GAME in self.console.names(self.unit) else {}

    def stop_halfway(self):
        self.console.wait_for_name(self.unit, GAME)
        self.console.wait_for_name(f"{self.unit}/{GAME}", SAVE)
        self.console.wait_for_name(f"{self.unit}/{GAME}/{SAVE}", "b.bin")
        self.console.press("B", pause=2.5)
        self.console.screenshot("stopped")

    def wait_until_whole(self):
        for name, content in self.files.items():
            self.console.wait_for_content(f"{self.unit}/{GAME}/{name}", content)

    def test_a_stopped_copy_leaves_nothing_on_the_unit(self):
        self.open_game()
        self.start(COPY)
        self.stop_halfway()
        self.assertEqual(self.console.names(self.unit), [])

        self.start(COPY)
        self.wait_until_whole()
        self.assert_same_files(self.console.files(ON_HARD_DISK), self.files)

    def test_a_stopped_move_keeps_the_save_where_it_was(self):
        self.open_game()
        self.start(MOVE)
        self.stop_halfway()
        self.assertEqual(self.console.names(self.unit), [])
        self.assert_same_files(self.console.files(ON_HARD_DISK), self.files)

        self.start(MOVE)
        self.console.wait_until_gone(ON_HARD_DISK, SAVE)
        self.assert_same_files(self.on_unit(), self.files)
