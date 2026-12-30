"""Nothing keeps memory each time it's used. What it keeps from the first times, to use again, is fine."""
import io
import os
import time

import environment
from console_test import ConsoleTest, entry
from sample_files import make_picture, make_song
from test_menu_actions import make_zip

MEGABYTE = 1 << 20
FIRST_ROUNDS, ROUNDS = 3, 8
ALLOCATED_MAX = 4 * 1024
TAKEN_MAX = 64 * 1024
APPEARANCE, NETWORK, EEPROM = 0, 5, 7  # In the settings


class MemoryTest(ConsoleTest):
    def setUp(self):
        super().setUp()
        self.looked_at = set()

    def test_settings(self):
        self.console.start([entry("Settings")])
        self.console.install()
        self._assert_memory_comes_back(self._open_settings)

    def test_pictures_and_texts(self):
        self.console.start([entry("FileManager", "E:\\Files")])
        self.console.put_files("/E/Files", {"a.png": make_picture(800, 600), "b.txt": b"some text\r\n" * 20_000})
        self._assert_memory_comes_back(self._open_files)

    def test_songs(self):
        self.console.start([entry("MusicPlayer", "E:\\Music")])
        self.console.put_files("/E/Music", {"a.wav": make_song(15), "b.wav": make_song(15)})
        self._assert_memory_comes_back(self._play_songs)

    def test_videos(self):
        video = environment.read_settings().get("video")
        if video is None:
            self.skipTest("There is no video in settings.json.")
        self.console.start([entry("VideoPlayer", "E:\\video.xmv")])
        self.console.put("/E/video.xmv", video.read_bytes())
        self._assert_memory_comes_back(self._play_video)

    def test_unpacking(self):
        self.console.start([entry("Unzip", "E:\\files.zip", "E:\\Unpacked")])
        self.console.put("/E/files.zip", make_zip({f"{number}.bin": os.urandom(MEGABYTE) for number in range(3)}))
        self.console.make_folder("/E/Unpacked")
        self._assert_memory_comes_back(self._unpack)

    def test_ftp_connections(self):
        self.console.start([entry("Settings")])
        self.content = os.urandom(MEGABYTE)
        self._assert_memory_comes_back(self._transfer)

    def _assert_memory_comes_back(self, use):
        for _ in range(FIRST_ROUNDS):
            use()
        self.console.screenshot("after the first rounds")
        free, allocated = self._memory()
        for _ in range(ROUNDS):
            use()
        free_after, allocated_after = self._memory()
        self.assertLess(allocated_after - allocated, ALLOCATED_MAX, f"bytes that {ROUNDS} rounds didn't give back")
        self.assertLess(free - free_after, TAKEN_MAX, f"bytes that {ROUNDS} rounds took from the console")

    def _memory(self):
        """The best of a second: what was just closed can still be on its way out."""
        readings = []
        for _ in range(5):
            readings.append(self.console.memory())
            time.sleep(0.25)
        return max(free for free, _ in readings), min(allocated for _, allocated in readings)

    def _open_settings(self):
        self.console.choose(0, pause=0.4)
        self.console.press("A", "A", "DOWN", "DOWN", "B", "B", pause=0.3)  # Appearance, and two themes
        for steps in (NETWORK - APPEARANCE, EEPROM - NETWORK):
            self.console.choose(steps, pause=0.3)
            self.console.press("A", "B", "B", pause=0.3)
        self._look("settings")
        self.console.press("B", pause=0.5)

    def _open_files(self):
        self.console.choose(0)
        self.console.press("A", pause=1.2)
        self._look("picture")
        self.console.press("B", "DOWN", "A", pause=0.7)
        self._look("text")
        self.console.press("B", "BACK", pause=0.7)

    def _play_songs(self):
        self.console.choose(0)
        self.console.press("A", pause=1)
        self._look("song")
        self.console.press("DOWN", "A", "BACK", pause=0.8)

    def _play_video(self):
        self.console.choose(0, pause=2)
        self._look("video")
        self.console.press("B", pause=1)

    def _unpack(self):
        self.console.choose(0, pause=0)
        self.console.wait_for_name("/E/Unpacked", "2.bin")
        time.sleep(1.5)
        self._look("unpacked")
        for name in self.console.names("/E/Unpacked"):
            self.console.ftp.delete(f"/E/Unpacked/{name}")

    def _transfer(self):
        for _ in range(3):
            connection = self.console.connect()
            connection.storbinary("STOR /E/file.bin", io.BytesIO(self.content))
            connection.retrlines("LIST /C", str)
            received = io.BytesIO()
            connection.retrbinary("RETR /E/file.bin", received.write)
            connection.close()
            self.assertTrue(received.getvalue() == self.content)

    def _look(self, name):
        """A picture of the first round, to see that it does what it should."""
        if name not in self.looked_at:
            self.looked_at.add(name)
            self.console.screenshot(name)
