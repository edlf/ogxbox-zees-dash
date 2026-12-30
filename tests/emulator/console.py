"""An emulated Xbox that runs the dashboard, driven over its FTP server."""
import ftplib
import io
import json
import shutil
import socket
import subprocess
import time

import environment
from emulator import GUEST_PASSIVE_PORTS, Emulator

HOME = "/E/Apps/ZeesDash"
CONFIG_FILE = HOME + "/Config.json"
PC_ADDRESS = "10.0.2.2"  # This PC, as the emulated Xbox sees it
START_SECONDS = 60
WAIT_SECONDS = 40
POLL_SECONDS = 0.1
SCREENSHOT = "shot.bmp"


class Console:
    def __init__(self, folder, slot):
        self._folder = folder
        self._emulator = Emulator(folder, slot)
        self._config = environment.default_config()
        self._config["ftp"].update(firstPassivePort=GUEST_PASSIVE_PORTS[0], lastPassivePort=GUEST_PASSIVE_PORTS[-1])
        self._shots = 0
        self.ftp = None

    def start(self, menu, memory_unit=None, **config):
        """Starts the dashboard from a disc, with these menu entries and settings."""
        self._config.update(config, menu=menu)
        self._emulator.start(self._make_disc(), memory_unit)
        self._connect()

    def install(self):
        """Puts the dashboard on the hard disk and starts it from there, so it can keep settings."""
        for folder in ("/E/Apps", HOME):
            self.make_folder(folder)
        self.put(HOME + "/default.xbe", environment.DASHBOARD.read_bytes())
        self.write_config(self._config)
        self.restart()

    def restart(self):
        self.ftp.sendcmd(f"SITE EXEC {HOME}/default.xbe")
        self.wait_for_restart()

    def wait_for_restart(self):
        self.ftp.close()
        time.sleep(5)  # Until the old one stops answering
        self._connect()

    def stop(self):
        if self.ftp is not None:
            self.ftp.close()
        self._emulator.stop()

    def connect(self, user="xbox", password="xbox"):
        """Another connection to the FTP server."""
        connection = ForwardedFtp(self._emulator)
        connection.encoding = "latin-1"
        connection.connect("127.0.0.1", self._emulator.ftp_port, timeout=30)
        connection.login(user, password)
        return connection

    def press(self, *buttons, pause=0.4):
        for button in buttons:
            self._retry_when_busy(f"SITE PRESS {button}")
            time.sleep(pause)

    def choose(self, position, pause=0.8):
        """Chooses an item of an open list, 0 for the first."""
        self.press(*["DOWN"] * position, pause=0.25)
        self.press("A", pause=pause)

    def choose_in_menu(self, position, pause=0.8):
        """Opens the screen's menu with Start and chooses an item."""
        self.press("START", pause=0.8)
        self.choose(position, pause)

    def confirm(self, pause=0.8):
        """Answers a question whose selected button is Cancel."""
        self.press("LEFT", "A", pause=pause)

    def stop_work(self):
        """Presses B in the progress window, which opens half a second after the work starts."""
        time.sleep(1)
        self.press("B", pause=2)

    def screenshot(self, name):
        """Keeps a picture of the screen in the test's folder, to look at when it fails."""
        self._retry_when_busy(f"SITE SCREENSHOT E:\\{SCREENSHOT}")
        time.sleep(0.5)
        (self._folder / f"{self._shots:02} {name}.bmp").write_bytes(self.get(f"/E/{SCREENSHOT}"))
        self._shots += 1

    def memory(self):
        """Bytes the console has free, and bytes the dashboard has allocated. What is given back stays with the
        dashboard for a while, so the first can go down without the second going up."""
        _, free, _, allocated, _ = self.ftp.sendcmd("SITE MEMORY").split()
        return int(free), int(allocated)

    def put(self, path, content):
        self.ftp.storbinary(f"STOR {path}", io.BytesIO(content))

    def get(self, path):
        content = io.BytesIO()
        self.ftp.retrbinary(f"RETR {path}", content.write)
        return content.getvalue()

    def make_folder(self, path):
        try:
            self.ftp.mkd(path)
        except ftplib.error_perm:
            self.ftp.cwd(path)  # Fails if it isn't there either
            self.ftp.cwd("/")

    def names(self, folder):
        return sorted(name for name, _ in self._entries(folder))

    def drives(self):
        return self.names("/")

    def files(self, folder):
        """Every file below a folder and its content, by its path from there."""
        found = {}
        for name, is_folder in self._entries(folder):
            path = f"{folder}/{name}"
            if is_folder:
                found.update({f"{name}/{below}": content for below, content in self.files(path).items()})
            else:
                found[name] = self.get(path)
        return found

    def put_files(self, folder, files):
        self.make_folder(folder)
        for path, content in files.items():
            parent = f"{folder}/{path}".rpartition("/")[0]
            if parent != folder:
                self.make_folder(parent)
            self.put(f"{folder}/{path}", content)

    def config(self):
        return json.loads(self.get(CONFIG_FILE))

    def write_config(self, config):
        self.put(CONFIG_FILE, json.dumps(config).encode())

    def eeprom(self):
        return self._emulator.eeprom()

    def wait_for_name(self, folder, name):
        self._wait_for_listing(folder, name, True)

    def wait_until_gone(self, folder, name):
        self._wait_for_listing(folder, name, False)

    def plug(self, name, image):
        self._emulator.plug(name, image)

    def unplug(self, name):
        self._emulator.unplug(name)

    def wait_for_content(self, path, content):
        """Until the file is there and written to its end."""
        end = time.time() + WAIT_SECONDS
        while not self._has_content(path, content):
            if time.time() > end:
                raise TimeoutError(f"{path} isn't there with the right content")
            time.sleep(POLL_SECONDS)

    def _has_content(self, path, content):
        try:
            # Reading a file that is being replaced would make that fail
            return self.ftp.size(path) == len(content) and self.get(path) == content
        except ftplib.error_perm:  # Not there yet, or being written
            return False

    def _wait_for_listing(self, folder, name, is_expected):
        end = time.time() + WAIT_SECONDS
        while (name in self.names(folder)) != is_expected:
            if time.time() > end:
                raise TimeoutError(f"{name} is {'not ' if is_expected else 'still '}in {folder}: {self.names(folder)}")
            time.sleep(POLL_SECONDS)

    def _entries(self, folder):
        lines = []
        self.ftp.cwd(folder)
        self.ftp.dir(lines.append)
        self.ftp.cwd("/")
        return [(line.split(None, 8)[8], line.startswith("d")) for line in lines]

    def _make_disc(self):
        content = self._folder / "disc"
        content.mkdir()
        shutil.copy(environment.DASHBOARD, content / "default.xbe")
        (content / "Config.json").write_text(json.dumps(self._config), "utf-8")
        image = self._folder / "disc.iso"
        subprocess.run([environment.DISC_TOOL, "pack", content, image], check=True, stdout=subprocess.DEVNULL)
        return image

    def _connect(self):
        end = time.time() + START_SECONDS
        while True:
            try:
                self.ftp = self.connect()
                time.sleep(1.5)  # The menu opens after the FTP server
                return
            except ftplib.all_errors as error:
                if time.time() > end:
                    raise TimeoutError(f"The dashboard doesn't answer: {error}") from error
                time.sleep(1)

    def _retry_when_busy(self, command):
        end = time.time() + START_SECONDS
        while True:
            try:
                self.ftp.sendcmd(command)
                return
            except ftplib.error_temp:
                if time.time() > end:
                    raise
                time.sleep(POLL_SECONDS)


class ForwardedFtp(ftplib.FTP):
    """Goes through the ports the emulator forwards to the Xbox."""

    def __init__(self, emulator):
        super().__init__()
        self._emulator = emulator

    def makepasv(self):
        _, port = super().makepasv()
        return self.host, self._emulator.host_port(port)

    def makeport(self):
        """For when the passive ports in Config.json don't count: the Xbox connects to this PC."""
        listener = socket.create_server(("127.0.0.1", 0))
        listener.settimeout(self.timeout)
        self.sendport(PC_ADDRESS, listener.getsockname()[1])
        return listener
