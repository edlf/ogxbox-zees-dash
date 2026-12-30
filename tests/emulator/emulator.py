"""Runs xemu with its own hard disk, so several can run at once and the real one never changes."""
import shutil
import socket
import subprocess
import sys

import environment

GUEST_FTP_PORT = 21
GUEST_PASSIVE_PORTS = range(4000, 4004)
FIRST_PORT = 22100
PORTS_PER_SLOT = 10
MONITOR_ANSWER_SECONDS = 0.7
CONTROLLER_SLOT = "1.3.2"  # For memory units; 1.3.1 is the controller itself

CONFIG = """[general]
show_welcome = false
[general.updates]
check = false
[perf]
cache_shaders = false
[audio]
volume_limit = 0
[input]
auto_bind = false
[input.bindings]
port1_driver = 'usb-xbox-gamepad'
port1 = 'keyboard'
[net]
enable = true
backend = 'nat'
[net.nat]
forward_ports = [
{forwards}
]
[sys]
mem_limit = '64'
[sys.files]
bootrom_path = '{boot_rom}'
flashrom_path = '{bios}'
eeprom_path = '{eeprom}'
hdd_path = '{hard_disk}'
dvd_path = '{disc}'
"""

MEMORY_UNIT = """[input.peripherals.port1]
peripheral_type_0 = 1
peripheral_param_0 = '{unit}'
"""


class Emulator:
    def __init__(self, folder, slot):
        self._folder = folder
        self._settings = environment.read_settings()
        self._ftp_port = FIRST_PORT + slot * PORTS_PER_SLOT
        self._monitor_port = self._ftp_port + len(GUEST_PASSIVE_PORTS) + 1
        self._process = None
        self._eeprom = folder / "eeprom.bin"
        self._make_hard_disk()
        shutil.copy(self._settings["eeprom"], self._eeprom)

    @property
    def ftp_port(self):
        return self._ftp_port

    def host_port(self, passive_port):
        return self._ftp_port + 1 + passive_port - GUEST_PASSIVE_PORTS.start

    def start(self, disc, memory_unit=None):
        config = self._folder / "xemu.toml"
        config.write_text(self._config(disc, memory_unit), "utf-8")
        monitor = f"tcp:127.0.0.1:{self._monitor_port},server,nowait"
        with open(self._folder / "xemu.log", "w", encoding="utf-8") as log:
            self._process = subprocess.Popen([self._settings["emulator"], "-config_path", config, "-monitor", monitor], stdout=log,
                                             stderr=subprocess.STDOUT, cwd=self._folder, startupinfo=minimized_window())

    def stop(self):
        if self._process is None:
            return
        self._process.terminate()
        self._process.wait()
        self._process = None

    def eeprom(self):
        return self._eeprom.read_bytes()

    def plug(self, name, image):
        """Plugs a raw disk image in as a USB drive."""
        self.command(f"drive_add 0 if=none,id={name},format=raw,file={image.as_posix()}")
        self.command(f"device_add usb-storage,bus=usb-bus.1,port={CONTROLLER_SLOT},drive={name},id=usb-{name}")

    def unplug(self, name):
        self.command(f"device_del usb-{name}")

    def command(self, text):
        """Sends a command to the emulator's monitor."""
        with socket.create_connection(("127.0.0.1", self._monitor_port)) as monitor:
            monitor.settimeout(MONITOR_ANSWER_SECONDS)
            read_all(monitor)
            monitor.sendall((text + "\n").encode())
            answer = read_all(monitor).decode(errors="replace")
        if "Error: " in answer:
            raise RuntimeError(f"{text}: {answer.partition('Error: ')[2].splitlines()[0]}")

    def _make_hard_disk(self):
        """A disk that keeps only what changes: the one from the settings is never written to."""
        self._hard_disk = self._folder / "hard disk.qcow2"
        subprocess.run([self._settings["qemuImg"], "create", "-f", "qcow2", "-F", "qcow2", "-b", self._settings["hardDisk"].resolve(),
                        self._hard_disk], check=True, stdout=subprocess.DEVNULL)

    def _config(self, disc, memory_unit):
        ports = {self._ftp_port: GUEST_FTP_PORT, **{self.host_port(port): port for port in GUEST_PASSIVE_PORTS}}
        forwards = "\n".join(f"{{ host = {host}, guest = {guest}, protocol = 'tcp' }}," for host, guest in ports.items())
        config = CONFIG.format(forwards=forwards, boot_rom=self._settings["bootRom"], bios=self._settings["bios"], eeprom=self._eeprom,
                               hard_disk=self._hard_disk, disc=disc)
        return config if memory_unit is None else config + MEMORY_UNIT.format(unit=memory_unit)


def minimized_window():
    if sys.platform != "win32":
        return None
    startup = subprocess.STARTUPINFO()
    startup.dwFlags = subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = 7  # Minimized, without taking the keyboard
    return startup


def read_all(connection):
    answer = b""
    try:
        while True:
            received = connection.recv(65536)
            if not received:
                return answer
            answer += received
    except socket.timeout:
        return answer
