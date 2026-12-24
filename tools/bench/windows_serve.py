"""The built site for windows_start.mjs: python windows_serve.py DIR PORT. As http.server, but with room for the hundred requests a landing makes at once:
its own queue holds five, and Windows refuses the sixth."""
import functools, http.server, sys


class Server(http.server.ThreadingHTTPServer):
    request_queue_size = 512
    daemon_threads = True


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass


Server(("", int(sys.argv[2])), functools.partial(Quiet, directory=sys.argv[1])).serve_forever()
