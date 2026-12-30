"""USB drives from a PC."""
import os
import time

import fat32
from console_test import ConsoleTest, entry

DISK_SIZE = 512 << 20


class UsbDriveTest(ConsoleTest):
    def plug_in(self, *files):
        self.disk = self.folder / "usb.img"
        fat32.make_disk(self.disk, DISK_SIZE, files)
        self.console.plug("usb", self.disk)
        self.console.wait_for_name("/", "usb0")

    def pull_out(self):
        self.console.unplug("usb")
        self.console.wait_until_gone("/", "usb0")
        volume = fat32.Fat32Volume(self.disk)
        self.assertEqual(volume.problems, [])
        return volume.files

    def test_copied_files_are_right_on_a_pc(self):
        files = {"large.bin": os.urandom(1_000_000), "sub/Ünï.txt": b"text", "sub/a name that is longer than 42 characters would allow.txt": b"long"}
        self.console.start([entry("Copy", "usb0:\\From PC.txt", "E:\\")])
        self.plug_in(fat32.NewFile("From PC.txt", b"Written on a PC"))
        self.console.choose(0)
        self.console.wait_for_content("/E/From PC.txt", b"Written on a PC")

        self.console.put_files("/usb0/Files", files)
        on_pc = self.pull_out()
        self.assertEqual(on_pc.pop("/From PC.txt"), b"Written on a PC")
        self.assert_same_files({path.removeprefix("/Files/"): content for path, content in on_pc.items()}, files)

    def test_read_only_files_can_be_replaced_and_deleted(self):
        self.console.start([entry("Copy", "E:\\old.txt", "usb0:\\"), entry("Delete", "usb0:\\gone.txt")])
        self.plug_in(fat32.NewFile("old.txt", b"old", is_read_only=True), fat32.NewFile("gone.txt", b"gone", is_read_only=True))
        self.console.put("/E/old.txt", b"new text")
        self.console.choose(0)
        self.console.wait_for_content("/usb0/old.txt", b"new text")
        time.sleep(1)  # The progress closes
        self.console.choose(1)
        self.console.confirm()
        self.console.wait_until_gone("/usb0", "gone.txt")
        self.console.screenshot("deleted")
        self.assertEqual(self.pull_out(), {"/old.txt": b"new text"})

    def test_japanese_names_can_be_used(self):
        self.console.start([entry("FileManager")])
        self.plug_in(fat32.NewFile("日本語.txt", b"Japanese"))
        name = self.console.names("/usb0")[0]
        self.assertEqual(self.console.get(f"/usb0/{name}"), b"Japanese")
        self.console.ftp.delete(f"/usb0/{name}")
        self.assertEqual(self.pull_out(), {})

    def test_formatting_makes_an_empty_fat32_drive(self):
        self.console.start([entry("Format", "usb0")])
        self.plug_in(fat32.NewFile("old.txt", b"old"))
        self.console.choose(0)
        self.console.press("A", pause=1)  # FAT32 is selected, as it was before
        self.console.screenshot("question")
        self.console.confirm(pause=0.3)
        self.console.wait_for_restart()  # FTP users are disconnected while it's formatted
        self.console.wait_for_name("/", "usb0")
        self.assertEqual(self.console.names("/usb0"), [])
        self.console.put("/usb0/new.txt", b"new")
        self.assertEqual(self.pull_out(), {"/new.txt": b"new"})
