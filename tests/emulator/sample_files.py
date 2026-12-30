"""Files for the dashboard to show and play."""
import io
import struct
import wave
import zlib

SAMPLE_RATE = 44100


def make_picture(width, height):
    """A .png."""
    def part(name, content):
        return struct.pack(">I", len(content)) + name + content + struct.pack(">I", zlib.crc32(name + content))

    rows = b"".join(b"\0" + bytes((x ^ y) & 0xFF for x in range(width) for _ in range(3)) for y in range(height))
    about = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + part(b"IHDR", about) + part(b"IDAT", zlib.compress(rows)) + part(b"IEND", b"")


def make_song(seconds):
    """A silent .wav."""
    content = io.BytesIO()
    with wave.open(content, "wb") as song:
        song.setparams((2, 2, SAMPLE_RATE, 0, "NONE", ""))
        song.writeframes(bytes(SAMPLE_RATE * 4 * seconds))
    return content.getvalue()
