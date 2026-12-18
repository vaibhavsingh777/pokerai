"""Local bridge between the browser and the native C++ CLI."""
import json
import subprocess
from http.server import HTTPServer, SimpleHTTPRequestHandler
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

ROOT = Path(__file__).resolve().parents[1]


class Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(ROOT / "web"), **kwargs)

    def do_GET(self):
        url = urlsplit(self.path)
        if url.path != "/evaluate":
            return super().do_GET()
        params = parse_qs(url.query)
        try:
            args = [params[key][0] for key in ("q", "d", "budget")]
            if any(len(arg) > 32 or "\0" in arg for arg in args):
                raise ValueError
            run = subprocess.run([ROOT / "build/pokerai", *args], text=True,
                                 capture_output=True, timeout=3)
            if run.returncode == 2:
                return self.send_error(400, "Invalid inputs")
            run.check_returncode()
            fields = dict(line.split("=", 1) for line in run.stdout.splitlines() if "=" in line)
            data = json.dumps({key: fields[key] for key in ("ev", "loss", "call")}).encode()
        except (KeyError, ValueError):
            return self.send_error(400, "Check inputs and CLI format")
        except (OSError, subprocess.SubprocessError):
            return self.send_error(500, "Check the C++ executable")
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)


if __name__ == "__main__":
    with HTTPServer(("127.0.0.1", 8080), Handler) as server:
        print("Open http://127.0.0.1:8080", flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
