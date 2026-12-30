"""The FTP client, with a server on this PC."""
import os

from console import PC_ADDRESS
from console_test import ConsoleTest, entry
from ftp_server import FtpServer

TRANSFER, _, QUEUE = range(3)  # The browser's menu
DELETE = 2  # While the queue is empty, which can't be chosen then


class FtpBrowserTest(ConsoleTest):
    def setUp(self):
        super().setUp()
        self.shared = self.folder / "server"
        self.shared.mkdir()
        self.server = FtpServer(self.shared)
        self.addCleanup(self.server.stop)

    def open_browser(self, remote_files, local_files):
        """Connects to this PC: its files are on one side and E:\\Files on the other."""
        for name, content in remote_files.items():
            (self.shared / name).parent.mkdir(exist_ok=True)
            (self.shared / name).write_bytes(content)
        server = {"name": "PC", "host": PC_ADDRESS, "port": self.server.port, "user": "me", "password": "secret", "passive": True,
                  "remoteFolder": "/", "localFolder": "E:/Files"}
        self.console.start([entry("FtpClient")], servers=[server])
        self.console.put_files("/E/Files", local_files)
        self.console.choose(0, pause=2)
        self.console.choose(0, pause=3)
        self.console.screenshot("connected")

    def on_server(self):
        return {path.relative_to(self.shared).as_posix(): path.read_bytes() for path in self.shared.rglob("*") if path.is_file()}

    def transfer_queue(self):
        self.console.choose_in_menu(QUEUE)
        self.console.press("A")

    def test_downloading(self):
        files = {"folder/1.bin": os.urandom(500_000), "folder/2.txt": b"two", "a.txt": b"a"}
        self.open_browser(files, {})
        self.console.press("X", "X")
        self.console.choose_in_menu(TRANSFER)
        self.console.wait_for_content("/E/Files/a.txt", b"a")
        self.console.screenshot("downloaded")
        self.assert_same_files(self.console.files("/E/Files"), files)

    def test_uploading(self):
        files = {"folder/1.bin": os.urandom(500_000), "folder/2.txt": b"two", "a.txt": b"a"}
        self.open_browser({}, files)
        self.console.press("LT", "X", "X")
        self.console.choose_in_menu(TRANSFER, pause=6)
        self.console.screenshot("uploaded")
        self.assert_same_files(self.on_server(), files)

    def test_a_stopped_download_leaves_no_half_file_and_can_go_on(self):
        files = {"a.bin": os.urandom(3_000_000), "b.txt": b"b"}
        self.server.pause_per_block = 0.1
        self.open_browser(files, {})
        self.console.press("X", "X")
        self.console.choose_in_menu(TRANSFER, pause=2)
        self.console.press("B", pause=2.5)
        self.console.screenshot("stopped")
        self.assertEqual(self.console.files("/E/Files"), {})

        self.server.pause_per_block = 0
        self.transfer_queue()
        self.console.wait_for_content("/E/Files/a.bin", files["a.bin"])
        self.console.screenshot("finished")
        self.assert_same_files(self.console.files("/E/Files"), files)

    def test_a_download_that_breaks_off_doesnt_stop_the_others(self):
        self.server.cut_off = "a.bin"
        self.open_browser({"a.bin": os.urandom(3_000_000), "b.txt": b"b"}, {})
        self.console.press("X", "X")
        self.console.choose_in_menu(TRANSFER)
        self.console.wait_for_content("/E/Files/b.txt", b"b")
        self.console.screenshot("broken off")
        self.assertEqual(self.console.files("/E/Files"), {"b.txt": b"b"})

    def test_deleting_on_the_server(self):
        self.open_browser({"a/1.txt": b"1", "a/2.txt": b"2", "b.txt": b"b"}, {})
        self.console.press("X")
        self.console.choose_in_menu(DELETE)
        self.console.press("A")  # Cancel
        self.assertEqual(len(self.on_server()), 3)

        self.console.choose_in_menu(DELETE)
        self.console.confirm(pause=2)
        self.console.screenshot("deleted")
        self.assertEqual(self.on_server(), {"b.txt": b"b"})
