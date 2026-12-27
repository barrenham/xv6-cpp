#!/usr/bin/env python3
"""Exercise plugin lifecycle and registered syscalls across both privilege domains."""
import argparse
from pathlib import Path
import re
import shutil
import tempfile

from console_login import login_root
from fs_elf_plugins import Guest


def check_boot_syscalls(guest):
    sources = Path(__file__).resolve().parents[1] / 'kernel/lower/syscalls/modules/handlers/'
    declarations = [name for path in sources.glob('*.cpp')
                    for name in re.findall(r'^XV_BOOT_SYSCALL\((\w+)', path.read_text(), re.M)]
    assert declarations and len(declarations) == len(set(declarations)), declarations
    output = guest.command('pluginctl list', 'boot:root-storage')
    boot = {}
    for line in output.splitlines():
        match = re.fullmatch(r'\d+ syscall:(\w+) v(\d+) builtin (\w+)', line)
        if match:
            name, version, state = match.groups()
            assert name not in boot and int(version) >= 1 and state == 'active', line
            boot[name] = state
    # The standard kernel enables LAB_PGTBL. cpupin is conditional on LAB_LOCK.
    assert set(boot) | {'cpupin'} == set(declarations), output


def main():
    parser = argparse.ArgumentParser()
    for name in ('kernel', 'bootstrap', 'image'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--qemu', required=True)
    parser.add_argument('--cpus', type=int, required=True)
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix='xv-plugin-') as directory:
        image = Path(directory) / 'root.img'
        shutil.copyfile(args.image, image)
        guest = Guest(args, image, args.kernel.parent / f'plugins-{args.cpus}cpu.log')
        try:
            login_root(guest.expect, guest.process)
            check_boot_syscalls(guest)
            guest.command('plugincontract', 'PLUGIN CONTRACT PASS')
        finally:
            guest.close()


if __name__ == '__main__':
    main()
