"""QEMU display and keyboard controls."""
from contextlib import contextmanager
import json
import socket
import time

GRAPHICS = ["-display", "egl-headless", "-device", "virtio-vga-gl"]


@contextmanager
def monitor(tmp):
    with socket.socket(socket.AF_UNIX) as qmp:
        qmp.settimeout(10)
        qmp.connect(str(tmp / "qmp.sock"))
        with qmp.makefile("rb") as replies:
            def request(command, **arguments):
                qmp.sendall(json.dumps({"execute": command, "arguments": arguments}).encode() + b"\n")
                while True:
                    message = json.loads(replies.readline())
                    if "error" in message:
                        raise RuntimeError(message["error"]["desc"])
                    if "return" in message:
                        return

            request("qmp_capabilities")
            yield request


def keyboard(tmp, *keys):
    with monitor(tmp) as request:
        for chord in keys:
            codes = [{"type": "qcode", "data": key} for key in chord.split("+")]
            request("send-key", keys=codes, **{"hold-time": 35})
            time.sleep(0.08)
