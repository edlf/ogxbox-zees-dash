"""Pictures and videos of games from a web server."""
import struct

import environment
from console import PC_ADDRESS
from console_test import ConsoleTest
from web_server import WebServer

DOWNLOAD = 4  # In the menu of a game without saved games
IMAGE_BASE, CERTIFICATE, TITLE_ID_IN_CERTIFICATE = 0x104, 0x118, 8


def title_id_of(xbe):
    base, certificate = (struct.unpack_from("<I", xbe, offset)[0] for offset in (IMAGE_BASE, CERTIFICATE))
    return struct.unpack_from("<I", xbe, certificate - base + TITLE_ID_IN_CERTIFICATE)[0]


class GameMediaTest(ConsoleTest):
    def test_a_downloaded_picture_replaces_the_old_one(self):
        program = environment.DASHBOARD.read_bytes()
        name = f"/{title_id_of(program):08X}"
        server = WebServer({name + ".png": b"new picture", name + ".xmv": b"new video"})
        self.addCleanup(server.stop)
        self.console.start([{"text": "Games", "paths": ["E:/Games"]}],
                           menuOptions={"mediaServer": f"http://{PC_ADDRESS}:{server.port}"})
        self.console.put_files("/E/Games", {"A/default.xbe": program, "A/icon.png": b"old picture"})
        self.console.choose(0)
        self.console.choose_in_menu(DOWNLOAD, pause=2)
        self.console.screenshot("downloaded")
        self.assertEqual(self.console.files("/E/Games/A"), {
            "default.xbe": program, "icon.png": b"new picture", "icon.bak": b"old picture", "preview.xmv": b"new video"})
