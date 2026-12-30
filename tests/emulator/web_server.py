"""A web server on this PC for the emulated Xbox."""
import http.server
import threading


class WebServer:
    def __init__(self, pages):
        """pages: the content for each path, like {"/picture.png": b"..."}."""
        self._server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), PageHandler)
        self._server.pages = pages
        threading.Thread(target=self._server.serve_forever, daemon=True).start()

    @property
    def port(self):
        return self._server.server_port

    def stop(self):
        self._server.shutdown()
        self._server.server_close()


class PageHandler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        content = self.server.pages.get(self.path)
        self.send_response(404 if content is None else 200)
        self.send_header("Content-Length", str(len(content or b"")))
        self.end_headers()
        self.wfile.write(content or b"")

    def log_message(self, *arguments):
        pass
