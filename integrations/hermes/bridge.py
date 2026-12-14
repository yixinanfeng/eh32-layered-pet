"""Run beside Hermes. Local datagrams in, browser SSE and optional USB serial out."""
import argparse
import json
import socket
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from eh32_pet import publish
from eh32_pet.emotion import MOODS, choose

WEB = Path(__file__).resolve().parents[2] / "web"
# Clip indices from main/eh.h, Chinese caption, maximum duration in seconds.
STATES = {
    "ready": (9, "等你来聊", 60),
    "listening": (19, "正在转写语音", 30),
    "thinking": (5, "正在思考", 300),
    "searching": (24, "正在查找资料", 300),
    "clarifying": (25, "有点疑惑", 600),
    "question": (25, "有点疑惑", 5),
    "found": (26, "找到答案", 4),
    "coding": (5, "正在处理代码", 300),
    "working": (9, "正在使用工具", 300),
    "waiting": (19, "等你确认", 600),
    "done": (9, "已回复", 4),
    "failed": (12, "这次没完成", 5),
    "stopped": (15, "已停止", 3),
    "idle": (20, "休息一下", None),
    **{"mood_" + key: (clip, label, 5) for key, (clip, label) in MOODS.items()},
}


class Pet:
    def __init__(self, demo=False):
        self.changed = threading.Condition()
        self.demo = demo
        self.version = 0
        self.set("ready")

    def set(self, state):
        if state not in STATES:
            return
        with self.changed:
            self.state = state
            self.start = time.monotonic()
            self.version += 1
            self.changed.notify_all()

    def tick(self):
        with self.changed:
            duration = STATES[self.state][2]
            if duration and time.monotonic() - self.start >= duration:
                self.set("idle" if self.state == "ready" else "ready")

    def snapshot(self, previous=None):
        with self.changed:
            if previous == self.version:
                self.changed.wait(timeout=3)
            clip, label, _ = STATES[self.state]
            return dict(version=self.version, state=self.state, label=label, clip=clip,
                        age=int((time.monotonic() - self.start) * 1000), demo=self.demo)


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.headers.get("Host") not in (f"127.0.0.1:{self.server.server_port}",
                                            f"localhost:{self.server.server_port}"):
            return self.send_error(403)
        if self.path == "/events":
            self.send_response(200)
            self.send_header("Content-Type", "text/event-stream")
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            version = None
            try:
                while True:
                    data = self.server.pet.snapshot(version)
                    version = data["version"]
                    self.wfile.write(f"data: {json.dumps(data)}\n\n".encode())
            except OSError:
                return
        files = {"/": ("hermes.html", "text/html; charset=utf-8"),
                 "/engine.wasm": ("engine.wasm", "application/wasm")}
        if self.path not in files:
            return self.send_error(404)
        filename, mime = files[self.path]
        data = (WEB / filename).read_bytes()
        self.send_response(200)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)


def serial_frame(data):
    # Preserve legacy idle command 24. The three book clips use commands 25–27.
    clip = data["clip"]
    command = 24 if data["state"] == "idle" else clip + 1 if clip >= 24 else clip
    return f"!{command:02d}\n".encode()


def serial_loop(pet, port):
    import serial
    while True:
        try:
            with serial.Serial(port, 115200, write_timeout=1) as device:
                version = None
                while True:
                    data = pet.snapshot(version)
                    version = data["version"]
                    device.write(serial_frame(data))
        except serial.SerialException as exc:
            print(f"Serial unavailable, retrying: {exc}", flush=True)
            time.sleep(3)


def demo_loop():
    while True:
        for state in ("listening", "thinking", "searching", "question", "found", "waiting", "working",
                      "coding", choose("搞定了！"), choose("谢谢你", "你真可爱"),
                      choose("我都流口水了"), choose("真的好感动🥹"),
                      "ready", "thinking", "failed", "idle"):
            publish(state)
            time.sleep(19 if state == "idle" else 3)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--demo", action="store_true")
    parser.add_argument("--serial", metavar="PORT")
    parser.add_argument("--port", type=int, default=18320)
    args = parser.parse_args()
    if args.serial:
        try:
            import serial
        except ImportError:
            parser.error("Install pyserial for --serial")
    host = "127.0.0.1"
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock, ThreadingHTTPServer(
            (host, args.port), Handler) as server:
        sock.bind((host, 18321))
        sock.settimeout(.1)
        server.pet = pet = Pet(args.demo)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        if args.serial:
            threading.Thread(target=serial_loop, args=(pet, args.serial), daemon=True).start()
        if args.demo:
            threading.Thread(target=demo_loop, daemon=True).start()
        print(f"http://{host}:{server.server_port}/", flush=True)
        try:
            while True:
                try:
                    packet = sock.recv(64)
                    pet.set(packet.decode("ascii", errors="replace"))
                except TimeoutError:
                    pass
                pet.tick()
        except KeyboardInterrupt:
            server.shutdown()


if __name__ == "__main__":
    main()
