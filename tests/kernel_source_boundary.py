#!/usr/bin/env python3
"""Keep obsolete backend implementations out of the kernel source tree."""
import argparse
import json
import re
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('--build', type=Path, required=True)
args = parser.parse_args()
repo = Path(__file__).resolve().parents[1]
records = json.loads((args.build / 'compile_commands.json').read_text())
compiled = {Path(row['file']).resolve() for row in records
            if 'kernel/CMakeFiles/kernel.dir/' in row['command']}
assert compiled, 'missing production kernel compilation records'
sources = {path.resolve() for path in (repo / 'kernel').rglob('*')
           if path.suffix in ('.cpp', '.cppm', '.c', '.S')}
assert sources <= compiled, f'nonproduction source retained in kernel: {sorted(sources - compiled)}'
process_service = repo / 'kernel/services/process'
process_modules = process_service / 'modules'
process_entry = process_service / 'boundary/process.cppm'
for path in process_service.rglob('*.cppm'):
    if path != process_entry:
        assert not re.search(r'^\s*export\b', path.read_text(), re.M), (path, 'private process partition exports declarations')
process_submodules = {path.name for path in process_modules.iterdir() if path.is_dir()}
for name in process_submodules:
    entry = process_modules / name / 'internal/api.cppm'
    assert entry.is_file(), f'missing process submodule API: {entry}'
    assert re.search(rf'^module xv\.process:{name};', entry.read_text(), re.M), entry
for path in sorted(process_modules.rglob('*')):
    if path.suffix not in ('.cpp', '.cppm'):
        continue
    directory = '.'.join(path.relative_to(process_modules).parts[:-1])
    owner = directory.split('.')[0]
    source = path.read_text()
    partition = re.search(r'^module xv\.process:([\w.]+);', source, re.M)
    entry = process_modules / owner / 'internal/api.cppm'
    assert partition and (
        (path == entry and partition[1] == owner)
        or partition[1] == directory
        or partition[1].startswith(directory + '.')
    ), path
    if owner != 'manager':
        assert path.is_relative_to(entry.parent), path
        assert not re.search(r'\b(?:using\s+\w+Manager\s*=\s*TaskRecordManager|struct\s+\w+StateRecord)\b',
                             source), (path, 'task record manager belongs to manager')
    for dependency in re.findall(r'^(?:export )?import :([\w.]+);', source, re.M):
        target = dependency.split('.')[0]
        assert dependency != 'api', f'{path} must use a submodule API instead of the service API'
        assert target not in process_submodules or target == owner or dependency == target, (path, dependency)
    for target in re.findall(r'^#include "kernel/services/process/modules/(\w+)/', source, re.M):
        assert target == owner, (path, target)
for directory in ('ext3', 'devfs', 'procfs', 'ramfs', 'journal', 'path', 'format'):
    assert not any((repo / 'kernel/services/filesystem' / directory).rglob('*')), directory
for relative in ('kernel/services/filesystem/modules/inode/xv6_filesystem.cpp', 'kernel/services/filesystem/modules/inode/disk_filesystem.cpp',
                 'kernel/services/filesystem/modules/vfs/initialize_flow.cppm'):
    assert not (repo / relative).exists(), relative
for name in ('volume.cpp', 'mutate.cpp', 'jbd.cpp', 'volume.h', 'jbd.h', 'format.h'):
    assert (repo / 'user/fs/backends/ext3' / name).is_file(), name
assert (repo / 'user/fs/backends/xv6/format.h').is_file()
text = '\n'.join(path.read_text() for path in sources if path.suffix != '.S')
for obsolete in ('ServiceJournal', 'Transaction::secondary', 'service_mode_',
                 'VirtualFileSystem::mount_ram', 'VirtualFileSystem::mount_disk'):
    assert obsolete not in text, obsolete
print(f'Kernel source boundary: all {len(sources)} sources belong to the production kernel; '
      'old FS implementations and mode/journal fallbacks removed')
