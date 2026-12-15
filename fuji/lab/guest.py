"""Disposable KVM boot and serial shell shared by the Arch and ISO checks."""
from contextlib import contextmanager
import os
from pathlib import Path
import select
import shutil
import subprocess
import time


class Console:
    prompt = b"FujiReady>"

    def __init__(self, vm, password):
        self.vm = vm
        self.password = password

    def expect(self, marker, timeout=90):
        deadline = time.monotonic() + timeout
        buf = bytearray()
        while marker not in buf:
            if not select.select([self.vm.stdout], [], [], max(0, deadline - time.monotonic()))[0]:
                raise TimeoutError(f"Waiting for {marker!r}: {buf.replace(self.password, b'***')[-800:]!r}")
            data = os.read(self.vm.stdout.fileno(), 4096)
            if not data:
                raise RuntimeError(f"Guest exited before {marker!r}: {buf.replace(self.password, b'***')[-800:]!r}")
            buf.extend(data)
        return bytes(buf)

    def send(self, line):
        self.vm.stdin.write(line + b"\r")
        self.vm.stdin.flush()

    def shell(self):
        self.send(b"stty -echo cols 180; unset PROMPT_COMMAND; set +H; PS1='Fuji'\"Ready>\"")
        self.expect(self.prompt)

    def authenticate(self):
        self.send(b"sudo -k; sudo -p 'verify-%u:' -v")
        self.expect(b"verify-lab:")
        self.send(self.password)
        self.expect(self.prompt)

    def run(self, script, timeout=90):
        self.send(f"""(set -eo pipefail; {script}); printf 'result:%s\\n' "$?" """.encode())
        result = self.expect(self.prompt, timeout)
        if b"result:0\r\n" not in result:
            raise RuntimeError(result.replace(self.password, b"***")[-1400:])
        return result


@contextmanager
def boot(tmp, password, devices, memory=6144):
    firmware = Path(os.environ.get("OVMF_DIR", "/usr/share/edk2/x64"))
    shutil.copyfile(firmware / "OVMF_VARS.4m.fd", tmp / "vars.fd")
    vm = subprocess.Popen([
        "qemu-system-x86_64", "-machine", "q35,accel=kvm", "-cpu", "host", "-smp", "4",
        "-m", str(memory), "-no-reboot", "-serial", "stdio",
        "-drive", f"if=pflash,format=raw,readonly=on,file={firmware}/OVMF_CODE.4m.fd",
        "-drive", "if=pflash,format=raw,file=vars.fd",
        "-drive", "if=none,id=root,format=qcow2,file=test.qcow2",
        "-device", "virtio-blk-pci,drive=root,serial=fuji-lab-root",
        "-nic", "user,model=virtio-net-pci", "-qmp", "unix:qmp.sock,server=on,wait=off", *devices,
    ], cwd=tmp, stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    try:
        yield Console(vm, password)
        vm.communicate(timeout=60)
        if vm.returncode:
            raise RuntimeError(f"QEMU exited with status {vm.returncode}")
    finally:
        if vm.poll() is None:
            vm.kill()
            vm.wait()
