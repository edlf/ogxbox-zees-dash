"""The Xbox's own soundtracks."""
import os
import time

from console import WAIT_SECONDS
from console_test import ConsoleTest, entry
from soundtracks import LIST_FILE, MUSIC_FOLDER, NEXT_SONG, Soundtrack, read_list, write_list

COPY_SONGS, DELETE = 1, 3  # The menus of a soundtrack's songs and of the soundtracks


class SoundtrackTest(ConsoleTest):
    def open_soundtracks(self, song_size):
        """Two soundtracks, whose songs are in self.files. They don't play: only copies are made of them."""
        self.soundtracks = [Soundtrack(0, "Road trip", ["One", "Two", "Three"]), Soundtrack(1, "Old one", ["Mine"])]
        self.files = {soundtrack.song_path(index): os.urandom(song_size) for soundtrack in self.soundtracks for index in range(len(soundtrack.songs))}
        self.files["ST.DB"] = write_list(self.soundtracks)
        self.console.start([entry("Soundtracks")])
        for folder in ("/E/TDATA", "/E/TDATA/fffe0000"):
            self.console.make_folder(folder)
        self.console.put_files(MUSIC_FOLDER, self.files)
        self.console.choose(0, pause=1)

    def copy_into_a_new_one(self):
        self.console.choose_in_menu(COPY_SONGS)
        self.console.press("A", pause=0.8)  # New soundtrack
        self.console.screenshot("name")
        self.console.press("START", pause=0)

    def wait_until_listed(self, count):
        end = time.time() + WAIT_SECONDS
        while len(read_list(self.console.get(LIST_FILE))) != count:
            self.assertLess(time.time(), end, f"there aren't {count} soundtracks")
            time.sleep(0.5)

    def test_copying_songs_into_a_new_soundtrack_can_be_stopped_and_started_again(self):
        self.open_soundtracks(song_size=24_000_000)
        self.console.press("A", "X", "X", "X", pause=0.6)
        self.copy_into_a_new_one()
        self.console.wait_for_name(MUSIC_FOLDER, "0002")
        self.console.wait_for_name(f"{MUSIC_FOLDER}/0002", f"0002{NEXT_SONG:04x}.wma")
        self.console.stop_work()
        self.console.screenshot("stopped")
        self.assert_same_files(self.console.files(MUSIC_FOLDER), self.files)

        self.copy_into_a_new_one()
        self.wait_until_listed(3)
        copied = read_list(self.console.get(LIST_FILE))[2]
        self.assertEqual(copied.songs, ["One", "Two", "Three"])
        originals = [self.files[self.soundtracks[0].song_path(index)] for index in range(3)]
        copies = self.console.files(f"{MUSIC_FOLDER}/0002")
        self.assertTrue([copies[name] for name in sorted(copies)] == originals, "the copies have other content")

    def test_deleting_a_soundtrack_takes_its_songs_and_no_others(self):
        self.open_soundtracks(song_size=1000)
        self.console.choose_in_menu(DELETE)
        self.console.screenshot("question")
        self.console.confirm()
        self.wait_until_listed(1)
        self.assertEqual(read_list(self.console.get(LIST_FILE)), [self.soundtracks[1]])
        self.assertNotIn("0000", self.console.names(MUSIC_FOLDER))
        other_song = self.soundtracks[1].song_path(0)
        self.assertEqual(self.console.get(f"{MUSIC_FOLDER}/{other_song}"), self.files[other_song])
