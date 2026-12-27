#!/usr/bin/env python3
"""Check production kernel sources and service submodule boundaries."""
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


def submodule_name(path, modules):
    return path.relative_to(modules).parts[0] if path.is_relative_to(modules) else None


services = repo / 'kernel/services'
api_path = Path('internal/api.cppm')
allowed_internal = {'api.cppm', 'routes.inc', 'assembly.cpp'}
for service in sorted(path for path in services.iterdir() if path.is_dir()):
    modules = service / 'modules'
    for submodule in sorted(path for path in modules.iterdir() if path.is_dir()):
        assert (submodule / api_path).is_file(), (submodule, 'missing submodule API')
    for internal in service.rglob('internal'):
        assert internal.is_dir() and all(path.is_file() and path.name in allowed_internal
                                         for path in internal.iterdir()), internal

    units = {}
    partitions = {}
    for path in sorted(service.rglob('*')):
        if path.suffix not in ('.cpp', '.cppm'):
            continue
        source = path.read_text()
        declaration = re.search(r'^\s*(?:export )?module ([\w.]+)(?::([\w.]+))?;', source, re.M)
        if declaration:
            module_name, partition = declaration.groups()
            units[path] = (module_name, source)
            if partition:
                partitions[module_name, partition] = path

    for path, (module_name, source) in units.items():
        owner = submodule_name(path, modules)
        for dependency in re.findall(r'^\s*(?:export )?import :([\w.]+);', source, re.M):
            target = partitions.get((module_name, dependency))
            target_owner = submodule_name(target, modules) if target else None
            if target_owner and target_owner != owner:
                assert target == modules / target_owner / api_path, (path, target, 'use the submodule API')
        for target_owner in re.findall(r'^#include "kernel/services/' + re.escape(service.name)
                                       + r'/modules/([^/]+)/', source, re.M):
            assert target_owner == owner, (path, target_owner, 'include a shared contract instead')

process_service = services / 'process'
process_modules = process_service / 'modules'
process_entry = process_service / 'boundary/process.cppm'
for path in process_service.rglob('*.cppm'):
    if path != process_entry:
        assert not re.search(r'^\s*export\b', path.read_text(), re.M), (path, 'private process partition exports declarations')
process_submodules = {path.name for path in process_modules.iterdir() if path.is_dir()}
manager = process_modules / 'manager'
private_records = re.compile(r'\b(?:\w+StateManager|TaskFilesManager|MembershipManager|TaskRecordBindings|'
                             r'ProcessFamiliesManager|TaskRecordManager|TaskRecordSlot|'
                             r'ProcessResources|\w+StateRecord)\b')
for path in process_service.rglob('*'):
    if path.suffix in ('.cpp', '.cppm', '.inc') and (
        not path.is_relative_to(manager) or path.is_relative_to(manager / 'internal')
    ):
        assert not private_records.search(path.read_text()), (path, 'manager records must stay private')
descriptor = process_modules / 'lifecycle/descriptor.cppm'
assert not re.search(r'\b(?:memory|user_address_space|credentials|credential_snapshot|file_context|'
                     r'pin_file|clear_file_pins)\s*\(|\brecords_\b', descriptor.read_text()), (
    descriptor, 'Process must not expose subsystem resources or hold record bindings')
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
    for dependency in re.findall(r'^(?:export )?import :([\w.]+);', source, re.M):
        target = dependency.split('.')[0]
        assert dependency != 'api', f'{path} must use a submodule API instead of the service API'
        assert target not in process_submodules or target == owner or dependency == target, (path, dependency)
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
