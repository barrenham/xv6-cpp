#!/usr/bin/env python3
"""Exercise sandbox management, routing, and process inheritance in QEMU."""
import argparse
from pathlib import Path
import shutil
import tempfile

from console_login import login_root
from fs_elf_plugins import Guest


def main():
    parser = argparse.ArgumentParser()
    for name in ('kernel', 'bootstrap', 'image'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--qemu', required=True)
    parser.add_argument('--cpus', required=True, type=int)
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix='xv-sandbox-') as directory:
        image = Path(directory) / 'root.img'
        shutil.copyfile(args.image, image)
        guest = Guest(args, image, args.kernel.parent / f'sandbox-{args.cpus}cpu.log')
        try:
            login_root(guest.expect, guest.process)
            guest.command('sandboxctl show', 'base')
            guest.command('sandboxctl run 20,4096 sandboxctl show', 'deny 4096')
            guest.command('/usr/tests/sandboxtest', 'sandboxtest: OK')
            guest.command('sandboxctl show', 'base')
            guest.command('mkdir /tmp/sandbox-dir')
            guest.command('ls /tmp', 'sandbox-dir')
        finally:
            guest.close()


if __name__ == '__main__':
    main()
