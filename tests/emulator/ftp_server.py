"""A small FTP server on this PC for the dashboard's FTP client."""
import os
import socket
import socketserver
import threading
import time

BLOCK_SIZE = 65536
DATA_SECONDS = 10
CUT_OFF_AFTER = 200_000


class FtpServer:
    """Serves a folder to the user "me" with the password "secret"."""

    def __init__(self, root):
        self._server = socketserver.ThreadingTCPServer(("127.0.0.1", 0), FtpSession)
        self._server.daemon_threads = True
        self._server.ftp = self
        self.root = root
        self.commands = []
        self.pause_per_block = 0  # Seconds, to make downloads slow
        self.cut_off = None  # The name of a download that breaks off
        threading.Thread(target=self._server.serve_forever, daemon=True).start()

    @property
    def port(self):
        return self._server.server_address[1]

    def stop(self):
        self._server.shutdown()
        self._server.server_close()


class FtpSession(socketserver.StreamRequestHandler):
    def setup(self):
        super().setup()
        self._folder = "/"
        self._passive = None
        self._renamed = None
        self._is_open = True

    def handle(self):
        try:
            self._answer_commands()
        except ConnectionError:
            pass  # The client is gone, like after a stopped transfer

    def _answer_commands(self):
        self._reply("220 Ready")
        while self._is_open:
            line = self.rfile.readline().decode("utf-8", "replace").strip("\r\n")
            if not line:
                return
            self.server.ftp.commands.append(line)
            command, _, argument = line.partition(" ")
            self._run(command.upper(), argument)

    def _run(self, command, argument):
        action = getattr(self, f"_do_{command.lower()}", None)
        if action is None:
            self._reply("502 Unknown command")
            return
        try:
            action(argument)
        except ConnectionError:
            raise
        except OSError as error:
            self._reply(f"550 {type(error).__name__}")

    def _reply(self, text):
        self.wfile.write(f"{text}\r\n".encode())

    def _path(self, name):
        path = name if name.startswith("/") else f"{self._folder.rstrip('/')}/{name}"
        found = (self.server.ftp.root / path.strip("/")).resolve()
        if not found.is_relative_to(self.server.ftp.root.resolve()):
            raise PermissionError(path)
        return found

    def _open_data(self):
        connection, _ = self._passive.accept()
        self._passive.close()
        return connection

    def _do_user(self, _):
        self._reply("331 Password?")

    def _do_pass(self, password):
        self._reply("230 Welcome" if password == "secret" else "530 Wrong password")

    def _do_feat(self, _):
        self._reply("211-Features:\r\n UTF8\r\n SIZE\r\n211 End")

    def _do_type(self, _):
        self._reply("200 OK")

    _do_opts = _do_noop = _do_type

    def _do_pwd(self, _):
        self._reply(f'257 "{self._folder}"')

    def _do_cwd(self, name):
        path = self._path(name)
        os.listdir(path)  # Fails if it isn't a folder
        parts = path.relative_to(self.server.ftp.root.resolve()).parts
        self._folder = "/" + "/".join(parts)
        self._reply("250 OK")

    def _do_pasv(self, _):
        self._passive = socket.create_server(("127.0.0.1", 0))
        self._passive.settimeout(DATA_SECONDS)
        port = self._passive.getsockname()[1]
        self._reply(f"227 Entering Passive Mode (127,0,0,1,{port >> 8},{port & 255})")

    def _do_list(self, name):
        lines = [list_line(path) for path in sorted(self._path(name or ".").iterdir())]
        self._reply("150 Here it is")
        with self._open_data() as data:
            data.sendall("".join(f"{line}\r\n" for line in lines).encode())
        self._reply("226 Done")

    def _do_size(self, name):
        self._reply(f"213 {self._path(name).stat().st_size}")

    def _do_retr(self, name):
        ftp = self.server.ftp
        is_cut_off = self._path(name).name == ftp.cut_off
        with open(self._path(name), "rb") as file:
            self._reply("150 Here it is")
            with self._open_data() as data:
                while block := file.read(BLOCK_SIZE):
                    if is_cut_off and file.tell() > CUT_OFF_AFTER:
                        break
                    data.sendall(block)
                    time.sleep(ftp.pause_per_block)
        self._reply("426 Broken off" if is_cut_off else "226 Done")

    def _do_stor(self, name):
        with open(self._path(name), "wb") as file:
            self._reply("150 Go on")
            with self._open_data() as data:
                while block := data.recv(BLOCK_SIZE):
                    file.write(block)
        self._reply("226 Stored")

    def _do_mkd(self, name):
        self._path(name).mkdir()
        self._reply(f'257 "{name}"')

    def _do_rmd(self, name):
        self._path(name).rmdir()
        self._reply("250 OK")

    def _do_dele(self, name):
        self._path(name).unlink()
        self._reply("250 OK")

    def _do_rnfr(self, name):
        self._renamed = self._path(name)
        self._renamed.stat()  # Fails if it isn't there
        self._reply("350 New name?")

    def _do_rnto(self, name):
        self._renamed.rename(self._path(name))
        self._reply("250 OK")

    def _do_quit(self, _):
        self._reply("221 Bye")
        self._is_open = False


def list_line(path):
    details = path.stat()
    kind = "drwxr-xr-x" if path.is_dir() else "-rw-r--r--"
    return f"{kind} 1 me us {details.st_size} {time.strftime('%b %d %H:%M', time.localtime(details.st_mtime))} {path.name}"
