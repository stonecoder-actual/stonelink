import hashlib
import http.server
from pathlib import Path
import tempfile
import threading
import unittest

from tools.halow_sync import sync


class Node(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        if self.headers.get("Authorization") != "Basic c3RvbmU6dGVzdA==":
            self.send_error(401)
            return
        data = self.server.files[self.path]
        self.send_response(200)
        self.send_header("Content-Length", str(len(data) + int(self.path == "/media/short.jpg")))
        self.end_headers()
        self.wfile.write(data)


class SyncTest(unittest.TestCase):
    def test_pull(self):
        data = b"movie" * 20000
        path = "/stonelink/ESP-AABBCCDDEEFF/captures/" + "a"*64 + "/vid_HD_" + hashlib.sha256(data).hexdigest() + ".mp4"
        with http.server.HTTPServer(("127.0.0.1", 0), Node) as node, tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            def pull(password="test"):
                sync("127.0.0.1", password, root, node.server_port)
            node.files = {"/manifest": (path+"\nEND\n").encode(), path: b"corrupt"}
            thread = threading.Thread(target=node.serve_forever)
            thread.start()
            try:
                with self.assertRaises(RuntimeError):
                    pull("wrong")
                with self.assertRaises(ValueError):
                    pull()
                self.assertFalse((root/path[1:]).exists())
                node.files[path] = data
                pull()
                del node.files[path]
                pull()
                self.assertEqual((root/path[1:]).read_bytes(), data)
                for bad in [b"/media/../x.jpg\nEND\n", b"/../x.jpg\nEND\n", b"/.private.jpg\nEND\n", b"/media/x.jpg\n", b"/media/short.jpg\nEND\n"]:
                    node.files = {"/manifest": bad, "/media/short.jpg": b"short"}
                    with self.assertRaises(ValueError):
                        pull()
                self.assertEqual([p for p in root.rglob("*") if p.is_file()], [root/path[1:]])
                node.files = {"/manifest": b"/root.jpg\nEND\n", "/root.jpg": b"root-image"}
                pull()
                self.assertEqual((root/"root.jpg").read_bytes(), b"root-image")
            finally:
                node.shutdown()
                thread.join()
