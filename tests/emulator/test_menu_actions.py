"""Menu entries that work on files."""
import io
import os
import zipfile

from console_test import ConsoleTest, entry

MEGABYTE = 1 << 20


def make_zip(files):
    content = io.BytesIO()
    with zipfile.ZipFile(content, "w", zipfile.ZIP_DEFLATED) as archive:
        for name, data in files.items():
            archive.writestr(name, data)
    return content.getvalue()


def read_zip(content):
    with zipfile.ZipFile(io.BytesIO(content)) as archive:
        return {name: archive.read(name) for name in archive.namelist() if not name.endswith("/")}


class MenuActionTest(ConsoleTest):
    def test_moving_to_another_drive_keeps_what_arrives_meanwhile(self):
        files = {"a.bin": os.urandom(12 * MEGABYTE), "b.bin": os.urandom(12 * MEGABYTE), "sub/c.txt": b"c"}
        self.console.start([entry("Move", "E:\\Source", "X:\\Moved")])
        self.console.put_files("/E/Source", files)
        self.console.choose(0, pause=0.3)
        self.console.put("/E/Source/late.txt", b"late")
        self.console.wait_until_gone("/E/Source", "sub")
        self.console.screenshot("moved")
        self.assert_same_files(self.console.files("/X/Moved"), files)
        self.assertEqual(self.console.files("/E/Source"), {"late.txt": b"late"})

    def test_a_batch_with_nothing_typed_deletes_nothing(self):
        batch = {"text": "Batch", "batch": True,
                 "items": [entry("InputBox", "Name", text=""), entry("Delete", "E:\\Backups\\$KBResult$"), entry("Copy", "E:\\Backups\\a.txt", "E:\\Next")]}
        self.console.start([batch])
        self.console.put_files("/E/Backups", {"a.txt": b"a", "sub/b.txt": b"b"})
        self.console.choose(0, pause=1)
        self.console.press("START", pause=1.5)
        self.console.screenshot("nothing typed")
        self.assertEqual(self.console.files("/E/Backups"), {"a.txt": b"a", "sub/b.txt": b"b"})
        self.assertNotIn("Next", self.console.names("/E"))

    def test_zipping_and_unpacking_gives_the_same_files(self):
        files = {"a.bin": os.urandom(300_000), "text.txt": b"some text " * 5000, "sub/empty.txt": b"", "sub/1.bin": os.urandom(5000)}
        self.console.start([entry("Zip", "E:\\Files", "E:\\made.zip"), entry("Unzip", "E:\\made.zip", "E:\\Unpacked")])
        self.console.put_files("/E/Files", files)
        self.console.choose(0, pause=5)
        zipped = read_zip(self.console.get("/E/made.zip"))
        self.assert_same_files({name.removeprefix("Files/"): content for name, content in zipped.items()}, files)

        self.console.choose(1, pause=3)
        self.console.screenshot("unpacked")
        unpacked = self.console.files("/E/Unpacked")
        self.assert_same_files({name.removeprefix("Files/"): content for name, content in unpacked.items()}, files)

    def test_a_stopped_unpack_leaves_only_whole_files(self):
        files = {f"{number}.bin": os.urandom(6 * MEGABYTE) for number in range(5)}
        self.console.start([entry("Unzip", "E:\\big.zip", "E:\\Unpacked")])
        self.console.put("/E/big.zip", make_zip(files))
        self.console.make_folder("/E/Unpacked")
        self.console.choose(0, pause=0)
        self.console.wait_for_name("/E/Unpacked", "2.bin")
        self.console.press("B", pause=2)
        self.console.screenshot("stopped")
        unpacked = self.console.files("/E/Unpacked")
        self.assertLess(len(unpacked), len(files))
        self.assert_whole(unpacked, files)

    def test_a_zip_with_a_damaged_file_still_gives_the_others(self):
        files = {name: os.urandom(200_000) for name in ("a.bin", "b.bin", "c.bin")}
        damaged = bytearray(make_zip(files))
        damaged[len(damaged) // 2] ^= 0xFF  # In b.bin
        self.console.start([entry("Unzip", "E:\\bad.zip", "E:\\Unpacked")])
        self.console.put("/E/bad.zip", damaged)
        self.console.choose(0, pause=3)
        self.console.screenshot("asked")
        self.console.confirm(pause=2)
        self.console.screenshot("told")
        del files["b.bin"]
        self.assert_same_files(self.console.files("/E/Unpacked"), files)
