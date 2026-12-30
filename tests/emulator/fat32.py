"""Makes FAT32 disk images like a PC does, and checks them without the dashboard's own code."""
import array
import struct
from dataclasses import dataclass

SECTOR = 512
PARTITION_START = 2048
RESERVED_SECTORS = 32
SECTORS_PER_CLUSTER = 8
CLUSTER = SECTOR * SECTORS_PER_CLUSTER
ROOT_CLUSTER = 2
END_OF_CHAIN = 0x0FFFFFFF
CHAIN_MASK = 0x0FFFFFFF
LAST_CLUSTER_MARK = 0x0FFFFFF8
ENTRY_SIZE = 32
LONG_NAME_PART = 13

READ_ONLY = 0x01
VOLUME_LABEL = 0x08
LONG_NAME = 0x0F
FOLDER = 0x10
ARCHIVE = 0x20

LOWERCASE_NAME = 0x08
LOWERCASE_EXTENSION = 0x10


@dataclass
class NewFile:
    name: str
    content: bytes
    is_read_only: bool = False


def make_disk(path, size, files=()):
    """A disk with one partition and these files in its root, each at most a cluster long."""
    sectors = size // SECTOR - PARTITION_START
    table_sectors = (sectors // SECTORS_PER_CLUSTER * 4 + SECTOR - 1) // SECTOR
    table = [0x0FFFFFF8, END_OF_CHAIN, END_OF_CHAIN] + [END_OF_CHAIN] * len(files)
    table_bytes = struct.pack(f"<{len(table)}I", *table)
    first_table = PARTITION_START + RESERVED_SECTORS
    data_start = first_table + 2 * table_sectors
    first_cluster = ROOT_CLUSTER + 1
    root = b"".join(_entries(file, number) for number, file in enumerate(files, first_cluster))
    with open(path, "wb") as disk:
        disk.truncate(size)
        _write_sector(disk, 0, _partition_table(sectors))
        _write_sector(disk, PARTITION_START, _boot_sector(sectors, table_sectors))
        _write_sector(disk, PARTITION_START + 1, _free_space_sector())
        _write_sector(disk, first_table, table_bytes)
        _write_sector(disk, first_table + table_sectors, table_bytes)
        _write_sector(disk, data_start, root)
        for number, file in enumerate(files, 1):
            _write_sector(disk, data_start + number * SECTORS_PER_CLUSTER, file.content)


def _write_sector(disk, number, content):
    disk.seek(number * SECTOR)
    disk.write(content)


def _partition_table(sectors):
    table = bytearray(SECTOR)
    struct.pack_into("<BBBBBBBBII", table, 446, 0, 0, 0, 0, 0x0C, 0, 0, 0, PARTITION_START, sectors)
    table[510:] = b"\x55\xaa"
    return table


def _boot_sector(sectors, table_sectors):
    boot = bytearray(SECTOR)
    boot[0:11] = b"\xeb\x58\x90MSDOS5.0"
    struct.pack_into("<HBHBHHBHHHII", boot, 11, SECTOR, SECTORS_PER_CLUSTER, RESERVED_SECTORS, 2, 0, 0, 0xF8, 0, 63, 255, PARTITION_START, sectors)
    struct.pack_into("<IHHIHH", boot, 36, table_sectors, 0, 0, ROOT_CLUSTER, 1, 0)
    boot[64], boot[66] = 0x80, 0x29
    boot[71:90] = b"TEST       FAT32   "
    boot[510:] = b"\x55\xaa"
    return boot


def _free_space_sector():
    """It says that the number of free clusters isn't known."""
    sector = bytearray(SECTOR)
    sector[0:4], sector[484:488] = b"RRaA", b"rrAa"
    struct.pack_into("<II", sector, 488, 0xFFFFFFFF, 0xFFFFFFFF)
    sector[510:] = b"\x55\xaa"
    return sector


def _entries(file, cluster):
    """A file's long name, backwards in pieces, and then its short entry."""
    short_name = f"FILE{cluster:04}TXT".encode()
    characters = file.name.encode("utf-16-le")
    count = (len(file.name) + LONG_NAME_PART - 1) // LONG_NAME_PART
    if len(file.name) % LONG_NAME_PART != 0:
        characters += b"\0\0"
    characters = characters.ljust(count * LONG_NAME_PART * 2, b"\xff")
    entries = b""
    for number in range(count, 0, -1):
        part = characters[(number - 1) * LONG_NAME_PART * 2:number * LONG_NAME_PART * 2]
        mark = number | (0x40 if number == count else 0)
        entries += bytes([mark]) + part[:10] + bytes([LONG_NAME, 0, _checksum(short_name)]) + part[10:22] + b"\0\0" + part[22:]
    attributes = ARCHIVE | (READ_ONLY if file.is_read_only else 0)
    date = (2024 - 1980) << 9 | 5 << 5 | 6
    return entries + short_name + struct.pack("<BBBHHHHHHHI", attributes, 0, 0, 0, date, date, cluster >> 16, 0, date, cluster & 0xFFFF, len(file.content))


def _checksum(short_name):
    checksum = 0
    for character in short_name:
        checksum = ((checksum >> 1 | (checksum & 1) << 7) + character) & 0xFF
    return checksum


class Fat32Volume:
    """Reads the whole volume of an image. What is wrong with it is in problems."""

    def __init__(self, path):
        self.problems = []
        self.files = {}  # The content of each file, by its path
        self._used = {}
        with open(path, "rb") as self._disk:
            self._read_layout()
            self._read_folder(ROOT_CLUSTER, "")
        lost = sum(1 for cluster in range(ROOT_CLUSTER, self._cluster_count + 2) if self._next(cluster) != 0 and cluster not in self._used)
        if lost > 0:
            self.problems.append(f"{lost} clusters belong to no file")

    def _read(self, sector, count):
        self._disk.seek(sector * SECTOR)
        return self._disk.read(count * SECTOR)

    def _read_layout(self):
        start = struct.unpack_from("<I", self._read(0, 1), 454)[0]
        boot = self._read(start, 1)
        self._cluster_sectors = boot[13]
        reserved = struct.unpack_from("<H", boot, 14)[0]
        sectors, table_sectors = struct.unpack_from("<II", boot, 32)
        first = self._read(start + reserved, table_sectors)
        if first != self._read(start + reserved + table_sectors, table_sectors):
            self.problems.append("the two file tables differ")
        self._table = array.array("I", first)
        self._data_start = start + reserved + 2 * table_sectors
        self._cluster_count = (sectors - reserved - 2 * table_sectors) // self._cluster_sectors

    def _next(self, cluster):
        return self._table[cluster] & CHAIN_MASK

    def _read_chain(self, cluster, path):
        content = b""
        while ROOT_CLUSTER <= cluster < LAST_CLUSTER_MARK:
            if cluster in self._used:
                self.problems.append(f"{path} and {self._used[cluster]} share cluster {cluster}")
                break
            self._used[cluster] = path
            content += self._read(self._data_start + (cluster - ROOT_CLUSTER) * self._cluster_sectors, self._cluster_sectors)
            cluster = self._next(cluster)
        return content

    def _read_folder(self, cluster, folder):
        content = self._read_chain(cluster, folder or "/")
        long_name = {}
        for position in range(0, len(content), ENTRY_SIZE):
            entry = content[position:position + ENTRY_SIZE]
            if entry[0] == 0:
                return
            if entry[0] == 0xE5:
                long_name = {}
            elif entry[11] == LONG_NAME:
                long_name[entry[0] & 0x3F] = entry[1:11] + entry[14:26] + entry[28:32]
            else:
                self._read_entry(entry, long_name, folder)
                long_name = {}

    def _read_entry(self, entry, long_name, folder):
        if entry[11] & VOLUME_LABEL or entry[0:1] == b".":
            return
        characters = b"".join(long_name[number] for number in sorted(long_name))
        name = characters.decode("utf-16-le").split("\0")[0] or short_name_of(entry)
        path = f"{folder}/{name}"
        cluster = struct.unpack_from("<H", entry, 20)[0] << 16 | struct.unpack_from("<H", entry, 26)[0]
        if entry[11] & FOLDER:
            self._read_folder(cluster, path)
            return
        size = struct.unpack_from("<I", entry, 28)[0]
        content = self._read_chain(cluster, path)
        cluster_size = self._cluster_sectors * SECTOR
        if len(content) != (size + cluster_size - 1) // cluster_size * cluster_size:
            self.problems.append(f"{path} has {size} bytes and {len(content) // cluster_size} clusters")
        self.files[path] = content[:size]


def short_name_of(entry):
    """With the case Windows NT keeps in the entry."""
    name, extension = entry[0:8].decode("cp437").rstrip(), entry[8:11].decode("cp437").rstrip()
    name = name.lower() if entry[12] & LOWERCASE_NAME else name
    extension = extension.lower() if entry[12] & LOWERCASE_EXTENSION else extension
    return f"{name}.{extension}" if extension else name
