#!/usr/bin/env python3
"""Boot private diagnostic kernels for critical-section stack fault boundaries."""
from qemu_boot import bootstrap_args
from kernel_probe_build import build_kernel_probe
import argparse
import os
from pathlib import Path
import selectors
import shutil
import subprocess
import tempfile
import time

parser = argparse.ArgumentParser()
parser.add_argument('--qemu', required=True)
parser.add_argument('--ninja', default='ninja')
parser.add_argument('--kernel', required=True, type=Path)
parser.add_argument('--image', required=True, type=Path)
a = parser.parse_args()
build = a.kernel.resolve().parent
expectations = {1: b'kernel stack locked growth: OK', 2: b'kernel stack: protection fault',
                3: b'kernel stack: emergency frames exhausted', 4: b'kernel stack: guard overflow',
                5: b'kernel virtual pool: 1000 stacks, fragmentation and reuse OK',
                6: b'kernel virtual pool: OOM rollback and recovery OK',
                8: b'kernel stack trim: release, regrowth and ownership OK'}
with tempfile.TemporaryDirectory(prefix='vm-stack-', dir=build) as temporary:
    root = Path(temporary)
    image = root / 'fs.img'
    shutil.copyfile(a.image, image)
    for mode, expected in expectations.items():
        kernel = build_kernel_probe(build, a.ninja, root, mode)
        # 1000 stacks also fit when each reservation uses the supported 64 MiB
        # capacity (32 leaf-table pages plus the initial data-page suffix per stack).
        ram = '256M' if mode == 5 else '128M'
        guest = subprocess.Popen([a.qemu, '-machine', 'virt', '-bios', 'none', '-kernel', str(kernel), *bootstrap_args(a.kernel),
            '-m', ram, '-smp', '1', '-nographic', '-snapshot', '-global', 'virtio-mmio.force-legacy=false',
            '-drive', f'file={image},if=none,format=raw,id=x0',
            '-device', 'virtio-blk-device,drive=x0,bus=virtio-mmio-bus.0'],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, bufsize=0)
        transcript = bytearray()
        selector = selectors.DefaultSelector()
        selector.register(guest.stdout, selectors.EVENT_READ)
        try:
            deadline = time.monotonic() + 20
            while expected not in transcript:
                assert guest.poll() is None and time.monotonic() < deadline, transcript.decode(errors='replace')
                for key, _ in selector.select(.1):
                    transcript.extend(os.read(key.fd, 65536))
                if mode in (1, 5, 6, 8):
                    assert b'panic:' not in transcript, transcript.decode(errors='replace')
            print(f'VM kernel probe {mode}: passed', flush=True)
        finally:
            guest.stdin.write(b'\x01x')
            guest.stdin.flush()
            try: guest.wait(timeout=5)
            except subprocess.TimeoutExpired: guest.kill(); guest.wait()
            selector.close()
            (build / f'vm-stack-{mode}.log').write_bytes(transcript)
print('Stack faults, 1000-stack pool reuse and allocation OOM rollback contracts passed')
