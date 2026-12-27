#!/usr/bin/env python3
"""Boot from GPT and exercise isolated GPT, MBR and logical partition I/O."""
import argparse
import binascii
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

from console_login import login_root, PASSWORD
from fs_elf_plugins import Guest


SECTOR = 512


def mbr(*entries):
    data = bytearray(SECTOR)
    data[510:] = b'\x55\xaa'
    for i, (kind, first, length) in enumerate(entries):
        struct.pack_into('<B3xII', data, 450 + 16 * i, kind, first, length)
    return data


def gpt_header(current, other, first, last, table, entries):
    data = bytearray(SECTOR)
    struct.pack_into('<8sIIIIQQQQ16sQIII', data, 0, b'EFI PART', 0x10000, 92, 0, 0,
                     current, other, first, last, b'X' * 16, table, 128, 128,
                     binascii.crc32(entries))
    struct.pack_into('<I', data, 16, binascii.crc32(data[:92]))
    return bytes(data)


def gpt(disk, ranges, payload=None, corrupt_arrays=False):
    entries = bytearray(128 * 128)
    for index, (first, sectors) in enumerate(ranges):
        struct.pack_into('<16s16sQQ', entries, 128 * index, b'P' * 16,
                         (index + 1).to_bytes(16, 'little'), first, first + sectors - 1)
    last_usable = ranges[-1][0] + ranges[-1][1] + 32
    backup_table = last_usable + 1
    last = backup_table + len(entries) // SECTOR
    primary = gpt_header(1, last, 34, last_usable, 2, entries)
    backup = gpt_header(last, 1, 34, last_usable, backup_table, entries)
    if corrupt_arrays:
        entries[56] ^= 1
    with disk.open('wb') as file:
        file.truncate((last + 1) * SECTOR)
        file.write(mbr((0xee, 1, last)))
        file.write(primary)
        file.write(entries)
        if payload:
            file.seek(ranges[0][0] * SECTOR)
            with payload.open('rb') as image:
                shutil.copyfileobj(image, file)
        file.seek(backup_table * SECTOR)
        file.write(entries)
        file.write(backup)


def legacy(disk, xv6, ext3):
    first = 2049
    xv6_size = xv6.stat().st_size // SECTOR
    extended = first + xv6_size + 16
    logical = 7
    ext3_size = ext3.stat().st_size // SECTOR
    low = logical + ext3_size + 16
    high = low + 32
    extent = high + 16
    last = extended + extent + 16
    table = mbr((0x83, first, xv6_size), (0x0f, extended, extent), (0x83, last, 3))
    ebr = mbr((0x83, logical, ext3_size), (0x0f, high, extent - high))
    following = mbr((0x83, 1, 5), (0x0f, low, extent - low))
    final = mbr((0x83, 1, 5))
    with disk.open('wb') as file:
        file.truncate((last + 8) * SECTOR)
        file.write(table)
        file.seek(first * SECTOR)
        with xv6.open('rb') as image:
            shutil.copyfileobj(image, file)
        file.seek(extended * SECTOR)
        file.write(ebr)
        file.seek((extended + logical) * SECTOR)
        with ext3.open('rb') as image:
            shutil.copyfileobj(image, file)
        file.seek((extended + high) * SECTOR)
        file.write(following)
        file.seek((extended + low) * SECTOR)
        file.write(final)
        file.seek(last * SECTOR)
        file.write(b'A' * (3 * SECTOR))
        file.write(b'G' * SECTOR)
    return table, extended, ebr, last


def main():
    parser = argparse.ArgumentParser()
    for name in ('kernel', 'bootstrap', 'program', 'image', 'mkfs'):
        parser.add_argument(f'--{name}', required=True, type=Path)
    parser.add_argument('--qemu', required=True)
    parser.add_argument('--cpus', type=int, required=True)
    args = parser.parse_args()
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
    from pack_boot_assets import pack, unpack
    base, assets = unpack(args.bootstrap.read_bytes())
    logs = args.kernel.parent
    with tempfile.TemporaryDirectory(prefix='xv-partitions-') as temporary:
        directory = Path(temporary)
        manifest = directory / 'empty.tsv'
        manifest.write_text('')
        xv6, ext3 = directory / 'xv6.img', directory / 'ext3.img'
        for disk, kind in ((xv6, 'xv6'), (ext3, 'ext3')):
            subprocess.run([str(args.mkfs), str(disk), '--manifest', str(manifest), '--filesystem', kind],
                           check=True)

        root, data, bad = (directory / f'{name}.img' for name in ('root', 'data', 'bad'))
        root_size = args.image.stat().st_size // SECTOR
        others = 2048 + root_size + 16
        gpt(root, [(2048, root_size)] + [(others + 16 * i, 9) for i in range(33)], args.image)
        gpt(bad, [(2048, 9)], corrupt_arrays=True)
        table, extended, ebr, last = legacy(data, xv6, ext3)
        extra = ('-drive', f'file={bad},if=none,format=raw,id=bad',
                 '-device', 'virtio-blk-device,drive=bad,bus=virtio-mmio-bus.3')

        args.bootstrap = directory / 'pre-root.elf'
        drivers = [asset for asset in assets if asset[0].startswith('drivers/')]
        args.bootstrap.write_bytes(pack(args.program.read_bytes(), drivers))
        guest = Guest(args, root, logs / f'volume-{args.cpus}cpu-raw.log', data=data, extra=extra)
        try:
            guest.expect('fsdiskboot: PASS: partition bounds and lease isolation')
        finally:
            guest.close()

        args.bootstrap = directory / 'partition-root.elf'
        assets = [(name, contents + b'\nroot_source=/dev/vda1\n' if name == 'boot.cfg' else contents,
                   executable) for name, contents, executable in assets]
        args.bootstrap.write_bytes(pack(base, assets))
        for phase in ('first', 'backup'):
            if phase == 'backup':
                with root.open('r+b') as file:
                    file.seek(SECTOR + 16)
                    crc = file.read(1)
                    file.seek(SECTOR + 16)
                    file.write(bytes([crc[0] ^ 1]))
            guest = Guest(args, root, logs / f'volume-{args.cpus}cpu-{phase}.log', data=data, extra=extra)
            try:
                if phase == 'first':
                    login_root(guest.expect, guest.process)
                else:
                    guest.expect('login: ')
                    guest.send('root')
                    guest.expect('Password: ')
                    guest.send(PASSWORD)
                    guest.expect('root:/root$ ')
                devices = guest.command('cat /proc/partitions')
                for name in ('vda1', 'vda34', 'vdb1', 'vdb3', 'vdb5', 'vdb6', 'vdb7', 'vdc'):
                    assert name in devices.split(), devices
                assert 'vdc1' not in devices.split(), devices
                guest.command('ls /dev', expect='vda34')
                guest.command('wc /dev/vdb3', expect='1536')
                guest.command('routectl show volume_transfer', expect='ready')
                guest.command('mkdir /tmp/a /tmp/b /tmp/c')
                guest.command('mount -t xv6 -s /dev/vdb1 /tmp/a')
                guest.command('mount -t ext3 -s vdb5 /tmp/b')
                guest.command('mount -t ext3 -s /dev/vda /tmp/c', failure=True)
                guest.command('mount -t xv6 -s vdb1 /tmp/c', failure=True)
                if phase == 'first':
                    guest.command('echo PRIMARY_VOLUME > /tmp/a/keep')
                    guest.command('echo LOGICAL_VOLUME > /tmp/b/keep')
                    guest.command('echo GPT_VOLUME > /root/keep')
                guest.command('cat /tmp/a/keep', expect='PRIMARY_VOLUME')
                guest.command('cat /tmp/b/keep', expect='LOGICAL_VOLUME')
                guest.command('cat /root/keep', expect='GPT_VOLUME')
                guest.command('sync')
                guest.command('umount /tmp/a')
                guest.command('umount /tmp/b')
            finally:
                guest.close()

        with data.open('rb') as file:
            assert file.read(SECTOR) == table, 'MBR changed'
            file.seek(extended * SECTOR)
            assert file.read(SECTOR) == ebr, 'EBR changed'
            file.seek(last * SECTOR)
            assert file.read(3 * SECTOR) == b'A' * (3 * SECTOR - 1) + b'X'
            assert file.read(SECTOR) == b'G' * SECTOR, 'write crossed partition end'
    print(f'partition volumes ({args.cpus} CPUs): GPT boot and backup, MBR/EBR mounts, bounds and persistence passed')


if __name__ == '__main__':
    main()
