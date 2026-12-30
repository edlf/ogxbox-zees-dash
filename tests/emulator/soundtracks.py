"""Writes and reads ST.DB, the Xbox's list of soundtracks."""
import struct
from dataclasses import dataclass

MUSIC_FOLDER = "/E/TDATA/fffe0000/music"
LIST_FILE = MUSIC_FOLDER + "/ST.DB"

SECTOR = 512
LIST_MARK = 0x21371
GROUP_MARK = 0x31073
SOUNDTRACKS_MAX = 100
SONGS_PER_GROUP = 6
GROUPS_START = SECTOR * SOUNDTRACKS_MAX
NAME_SIZE = 64
SONG_MILLISECONDS = 3000
NEXT_SONG = 500


@dataclass
class Soundtrack:
    number: int
    name: str
    songs: list  # Their names

    def song_path(self, index):
        return f"{self.number:04x}/{self.number:04x}{index + 1:04x}.wma"


def write_list(soundtracks):
    header = bytearray(SECTOR)
    struct.pack_into("<III", header, 0, 1, len(soundtracks), max(soundtrack.number for soundtrack in soundtracks) + 1)
    struct.pack_into(f"<{len(soundtracks)}I", header, 12, *(soundtrack.number for soundtrack in soundtracks))
    struct.pack_into("<I", header, 0x19C, NEXT_SONG)
    records, groups = b"", b""
    for soundtrack in soundtracks:
        records += _record(soundtrack, len(groups) // SECTOR)
        groups += _groups(soundtrack)
    return bytes(header) + records.ljust(GROUPS_START, b"\0") + groups


def read_list(content):
    count = struct.unpack_from("<I", content, 4)[0]
    return [_read_soundtrack(content, SECTOR * (index + 1)) for index in range(count)]


def _name(text):
    return text.encode("utf-16-le")[:NAME_SIZE].ljust(NAME_SIZE, b"\0")


def _read_name(content, position):
    return content[position:position + NAME_SIZE].decode("utf-16-le").split("\0")[0]


def _record(soundtrack, first_group):
    record = bytearray(SECTOR)
    struct.pack_into("<III", record, 0, LIST_MARK, soundtrack.number, len(soundtrack.songs))
    for index in range(0, len(soundtrack.songs), SONGS_PER_GROUP):
        group = index // SONGS_PER_GROUP
        struct.pack_into("<I", record, 12 + 4 * group, first_group + group)
    struct.pack_into("<I", record, 0x15C, SONG_MILLISECONDS * len(soundtrack.songs))
    record[0x160:0x160 + NAME_SIZE] = _name(soundtrack.name)
    return bytes(record)


def _groups(soundtrack):
    groups = b""
    for first in range(0, len(soundtrack.songs), SONGS_PER_GROUP):
        group = bytearray(SECTOR)
        struct.pack_into("<IIII", group, 0, GROUP_MARK, soundtrack.number, first // SONGS_PER_GROUP, 1)
        for index, name in enumerate(soundtrack.songs[first:first + SONGS_PER_GROUP]):
            struct.pack_into("<I", group, 0x10 + 4 * index, soundtrack.number << 16 | first + index + 1)
            struct.pack_into("<I", group, 0x28 + 4 * index, SONG_MILLISECONDS)
            group[0x40 + NAME_SIZE * index:0x40 + NAME_SIZE * (index + 1)] = _name(name)
        groups += group
    return groups


def _read_soundtrack(content, record):
    _, number, song_count = struct.unpack_from("<III", content, record)
    songs = []
    for index in range(song_count):
        group = struct.unpack_from("<I", content, record + 12 + 4 * (index // SONGS_PER_GROUP))[0]
        start = SECTOR + GROUPS_START + SECTOR * group
        songs.append(_read_name(content, start + 0x40 + NAME_SIZE * (index % SONGS_PER_GROUP)))
    return Soundtrack(number, _read_name(content, record + 0x160), songs)
