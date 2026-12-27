#!/usr/bin/env python3
"""Check direct calls and declared routes at the kernel domain boundaries."""

import argparse
import json
from pathlib import Path
import re
import subprocess


ROOT = Path(__file__).resolve().parents[1] / 'kernel'
MODULES = {
    'services/filesystem': 'fs',
    'services/characters': 'characters',
    'services/volume': 'volume',
    'services/network': 'net',
    'services/process': 'process',
    'services/sandbox': 'sandbox',
    'services/scheduler': 'scheduler',
    'services/timer': 'timer',
    'services/memory': 'memory',
    'core/ipc': 'ipc',
    'drivers': 'drivers',
    'syscalls': 'syscall',
    'traps': 'trap',
    'hardware': 'hardware',
    'plugins': 'plugins',
    'interrupts': 'interrupts',
}
BOUNDARIES = {owner: ROOT / folder / 'boundary' for folder, owner in MODULES.items()}
BOUNDARIES.update({owner: ROOT / folder / 'boundary' for owner, folder in {
    'boot': 'boot', 'support': 'core/support', 'sync': 'core/sync', 'io': 'io', 'routing': 'routing',
}.items()})
ROUTING = ROOT / 'routing/boundary'
CONTRACTS = ROUTING / 'contracts'
NAMESPACES = set(MODULES.values()) - {'memory'}
LAYOUTS = {*MODULES, 'routing'}
LINK_DOMAINS = {**MODULES, 'core/memory': 'memory', 'core/sync': 'sync',
                'core/support': 'support', 'boot': 'boot'}
RUNTIME_SYMBOLS = {'memcpy', 'memcmp', 'memset', 'memmove', '__cxa_pure_virtual',
                   'strcmp', 'strcpy', 'strlen'}
IMPLEMENTATIONS = {f'xv.{owner}': owner for owner in set(MODULES.values())}
IMPLEMENTATIONS.update({'xv.address_space': 'memory', 'xv.memory_service': 'memory'})
DIRECT_MAPPING_OPERATION = re.compile(
    r'\b(?:backing|backings\[[^\]]+\])\s*->\s*'
    r'(?:retain|release|enable_write|synchronize|page_available|length|page|'
    r'demand_paged|blocking_load|loads_pinned|load_page)\(')
SOURCE_SUFFIXES = {'.cpp', '.cppm', '.h', '.hpp', '.inc', '.S'}
SCHEDULER_BYPASS = re.compile(r'\bscheduler(?:_|\(\))\.(?:suspend|make_runnable)\(')
QUALIFIED_CALL = re.compile(r'\bxv::(\w+)::([a-z]\w*)\s*\(')
ROUTE_CALL = re.compile(r'\b(\w+)\.(send|publish|from_lower|local|invoke\w*)\(')
MODULE_IMPORT = re.compile(r'\bimport (xv\.[\w.]+)\s*;')
CALLBACK_PAYLOAD = re.compile(r'\(\s*\*\s*\w*\s*\)\s*\(')
ALLOCATOR_ACCESS = re.compile(r'\bxv::memory::(?:allocator|allocate_object|deallocate_object|kernel_page_table|walk_entry)\s*\(')
ADDRESS_SPACE_ACCESS = re.compile(
    r'\bmemory(?:\(\))?\s*\.\s*(?:create|reset|resize|grow_to|copy_to|copy_in|copy_out|'
    r'handle_fault|prefault_mappings|map_\w+|unmap_\w+|protect_\w+)\s*\(')


def collect_boundaries(index):
    files = []
    for line in index.read_text().splitlines():
        if not line.strip() or line.lstrip().startswith('//'):
            continue
        include = re.fullmatch(r'#include "kernel/(.+)"', line)
        assert include, f'{index}: expected an include of an owning boundary, found {line}'
        boundary_file = ROOT / include[1]
        assert boundary_file.parent in BOUNDARIES.values(), boundary_file
        assert boundary_file not in files, f'{index}: repeated boundary {boundary_file}'
        files.append(boundary_file)
    return files


def route_files():
    return [
        *collect_boundaries(ROUTING / 'routes.inc'),
        *(path for name in ('device_routes', 'plugin_routes', 'socket_routes', 'kernel_routes', 'vm_client_routes')
          for path in collect_boundaries(CONTRACTS / f'{name}.inc')),
        *(BOUNDARIES['memory'] / f'{name}.inc' for name in ('memory_services', 'address_space_routes', 'mapping_routes')),
        BOUNDARIES['io'] / 'object_routes.inc',
    ]


def route_contracts():
    ports = {}

    def register(file, name, owner, kind, path):
        assert file.parent == BOUNDARIES[owner], f'{file}: {path} belongs in {BOUNDARIES[owner]}'
        assert name not in ports, f'duplicate route alias {name}'
        ports[name] = (owner, kind, path)

    for file in route_files():
        source = file.read_text()
        for mount, owner, kind, name in re.findall(
            r'XV_(?:MOUNTED_ROUTE|KERNEL_ROUTE|ROUTE)\(\s*'
            r'(?:"([^"]+)",\s*)?(\w+),\s*(Request|Notification),\s*(\w+),',
            source
        ):
            register(file, name, owner, kind,
                     (mount or '/' + owner) + '/' + name.removeprefix(owner + '_'))

        for owner, name in re.findall(r'XV_VM_CLIENT_ROUTE\((\w+),\s*(\w+),', source):
            register(file, name, owner, 'Request', '/' + owner + '/' + name.removeprefix(owner + '_'))

        for macro, owner, prefix, mount in (
            ('MEMORY_SERVICE', 'memory', 'memory_', '/memory'),
            ('ADDRESS_ROUTE', 'memory', 'vm_', '/memory/vm'),
            ('MAPPING_ROUTE', 'memory', 'mapping_', '/memory/backing'),
            (r'OBJECT_(?:CUSTOM_)?ROUTE', 'io', 'io_object_', '/io/object'),
        ):
            for name in re.findall(rf'XV_{macro}\((\w+),', source):
                register(file, prefix + name, owner, 'Request', mount + '/' + name)

    return ports


def check_required_paths(ports):
    failures = []
    owners = {path: owner for owner, _, path in ports.values()}
    imports = {}
    for file in collect_boundaries(CONTRACTS / 'requirements.inc'):
        for owner, paths in re.findall(r'XV_SERVICE_REQUIRES\((\w+),([^)]*)\)', file.read_text()):
            assert file.parent == BOUNDARIES[owner], (file, owner)
            assert owner not in imports, f'{file}: duplicate requirements for {owner}'
            imports[owner] = set(re.findall(r'"([^"]+)"', paths))
            for path in imports[owner] - owners.keys():
                failures.append(f'{owner}: unknown required path {path}')

    declared = set()
    for file in collect_boundaries(CONTRACTS / 'function_requirements.inc'):
        for declaration in re.findall(r'XV_FUNCTION_REQUIRES\([^)]*\)', file.read_text()):
            consumer, *paths = re.findall(r'"([^"]+)"', declaration)
            assert consumer not in declared, f'{file}: duplicate requirements for {consumer}'
            declared.add(consumer)
            if consumer not in owners or file.parent != BOUNDARIES[owners[consumer]]:
                failures.append(f'{file}: requirements belong at the boundary providing {consumer}')
            for path in set(paths) - owners.keys():
                failures.append(f'{consumer}: unknown required path {path}')

    for file in collect_boundaries(CONTRACTS / 'route_descriptions.inc'):
        for path in re.findall(r'XV_ROUTE_DESCRIPTION\("([^"]+)"', file.read_text()):
            if path not in owners or file.parent != BOUNDARIES[owners[path]]:
                failures.append(f'{file}: documentation belongs at the boundary providing {path}')

    for folder, owner in {**LINK_DOMAINS, "routing/modules/events": "routing"}.items():
        for path in (ROOT / folder).rglob('*'):
            if path.suffix not in SOURCE_SUFFIXES:
                continue
            for number, line in enumerate(path.read_text().splitlines(), 1):
                for name, _ in ROUTE_CALL.findall(line.split('//', 1)[0]):
                    route = ports.get(name)
                    if route and route[0] != owner and route[2] not in imports.get(owner, ()):
                        failures.append(f'{path.relative_to(ROOT)}:{number}: {owner} must declare {route[2]}')
    return failures


def check_link_dependencies(build, nm):
    records = json.loads((build / 'compile_commands.json').read_text())
    objects = {}
    for record in records:
        output = record.get('output', '')
        if not output.startswith('kernel/CMakeFiles/kernel.dir/'):
            continue
        source = Path(record['file']).resolve().relative_to(ROOT).as_posix()
        for prefix, owner in LINK_DOMAINS.items():
            if source.startswith(prefix + '/'):
                objects[output] = (owner, source)
                break
    if not objects:
        raise SystemExit('No kernel object files found in the compile database')

    failures = []
    domains = set(LINK_DOMAINS.values()) - {'sync'}
    c_definitions = {}
    definitions = subprocess.check_output(
        [str(nm), '--defined-only', '--extern-only', '--demangle', '--print-file-name', *objects],
        cwd=build, text=True,
    )
    for line in definitions.splitlines():
        match = re.fullmatch(r'(.*):\s+[0-9a-fA-F]+\s+[A-Z]\s+(\w+)', line)
        if match:
            output, symbol = match.groups()
            c_definitions.setdefault(symbol, set()).add(objects[output][0])
    references = subprocess.check_output(
        [str(nm), '--undefined-only', '--demangle', '--print-file-name', *objects],
        cwd=build, text=True,
    )
    for line in references.splitlines():
        match = re.fullmatch(r'(.*):\s+U (.*)', line)
        if not match:
            continue
        output, symbol = match.groups()
        owner, source = objects[output]
        if symbol == 'trampoline' and owner != 'trap':
            failures.append(f'{source}: links directly to the trap trampoline')
        providers = c_definitions.get(symbol, set())
        if providers - {owner} and symbol not in RUNTIME_SYMBOLS:
            failures.append(f'{source}: links directly to C symbol {symbol} from {sorted(providers)}')
        declaration = symbol.partition('(')[0]
        if not declaration.startswith('xv::'):
            continue
        name = re.sub(r'@[a-zA-Z0-9_.]+', '', declaration)
        target_owner = name.split('::')[1]
        if target_owner in domains and target_owner != owner:
            failures.append(f'{source}: links directly to {symbol}')
    return failures


def check_implementation_imports():
    failures = []
    wiring = ROOT / 'routing/internal/assembly.cpp'
    for path in ROOT.rglob('*'):
        if path.suffix not in {'.cpp', '.cppm'} or path == wiring:
            continue
        source = path.relative_to(ROOT).as_posix()
        owner = next((domain for prefix, domain in LINK_DOMAINS.items()
                      if source.startswith(prefix + '/')), None)
        for number, line in enumerate(path.read_text().splitlines(), 1):
            match = MODULE_IMPORT.search(line.split('//', 1)[0])
            if not match:
                continue
            module = '.'.join(match[1].split('.')[:2])
            dependency = IMPLEMENTATIONS.get(module)
            if dependency and dependency != owner:
                failures.append(f'{source}:{number}: imports {match[1]} across a service boundary')
    return failures


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path)
    parser.add_argument('--nm', type=Path)
    args = parser.parse_args()
    if bool(args.build) != bool(args.nm):
        parser.error('--build and --nm must be supplied together')

    declared = route_contracts()
    failures = check_implementation_imports() + check_required_paths(declared)
    for directory in sorted(LAYOUTS):
        module_root = ROOT / directory
        for partition in ('boundary', 'modules'):
            if not (module_root / partition).is_dir():
                failures.append(f'{directory}: missing {partition} directory')
        for path in sorted(module_root.iterdir()):
            if path.is_file() and path.suffix in SOURCE_SUFFIXES:
                failures.append(f'{path.relative_to(ROOT)}: source must live inside its module boundary')
    for directory, domain in (MODULES).items():
        module_root = ROOT / directory
        assert module_root.is_dir(), f'missing audited module: {module_root}'
        for path in sorted(module_root.rglob('*')):
            if path.suffix not in SOURCE_SUFFIXES:
                continue
            for number, line in enumerate(path.read_text().splitlines(), 1):
                code = line.split('//', 1)[0]
                prefix = f'{path.relative_to(ROOT)}:{number}'
                if domain != 'process' and re.search(r'\bimport xv\.process\s*;', code):
                    failures.append(f'{prefix}: imports the process implementation')
                include = re.match(r'\s*#include "kernel/(.*)"', code)
                if include:
                    for dependency in MODULES:
                        if dependency != directory and include[1].startswith((
                            f'{dependency}/internal/', f'{dependency}/modules/',
                        )):
                            failures.append(f'{prefix}: includes an internal file from {dependency}')
                if domain != 'net' and re.search(r'\b(?:import xv\.net|xv::net::)', code):
                    failures.append(f'{prefix}: imports or accesses a network implementation')
                if domain == 'net' and re.search(r'\b(?:import xv\.(?:arch|drivers|process)|xv::(?:arch|drivers|process)::)', code):
                    failures.append(f'{prefix}: network accesses an architecture, driver, or process implementation')
                if domain not in {'timer', 'trap'} and re.search(
                    r'\bxv::arch::(?:r_time|[rw]_stimecmp)\s*\(', code
                ):
                    failures.append(f'{prefix}: clock access bypasses the timer or trap router')
                if domain != 'memory' and ALLOCATOR_ACCESS.search(code):
                    failures.append(f'{prefix}: direct memory implementation access')
                if domain != 'memory' and ADDRESS_SPACE_ACCESS.search(code):
                    failures.append(f'{prefix}: address-space operation bypasses memory service')
                if domain == 'memory' and DIRECT_MAPPING_OPERATION.search(code):
                    failures.append(f'{prefix}: mapping backend operation bypasses the router')
                if domain == 'fs' and 'xv::io::query<' in code:
                    failures.append(f'{prefix}: filesystem capability lookup bypasses the router')
                if domain == 'trap' and re.search(r'import xv\.timer|xv::timer::', code):
                    failures.append(f'{prefix}: trap accesses timer implementation')
                if domain == 'scheduler' and re.search(r'\b(?:import xv\.process|xv::process::)', code):
                    failures.append(f'{prefix}: scheduler accesses process implementation')
                if domain == 'process' and re.search(
                    r'import xv\.scheduler|xv::scheduler::|#include "kernel/services/scheduler/', code
                ):
                    failures.append(f'{prefix}: process accesses scheduler implementation')
                if directory == 'services/process' and SCHEDULER_BYPASS.search(code):
                    failures.append(f'{prefix}: scheduler request bypass')
                if re.search(r'\bxv::routes::\w+\.invoke(?:_from_lower|_local)?\s*<', code):
                    failures.append(f'{prefix}: route exposes a service implementation to its caller')
                for owner, handler in QUALIFIED_CALL.findall(code):
                    if owner in NAMESPACES and owner != domain:
                        failures.append(f'{prefix}: {owner}::{handler}')
                for name, action in ROUTE_CALL.findall(code):
                    if domain == 'fs' and name in {'block_capacity', 'block_transfer', 'block_flush'}:
                        failures.append(f'{prefix}: filesystem bypasses volume management')
                    if name in declared and action not in {'send', 'publish'}:
                        failures.append(f'{prefix}: {name} bypasses the path entry')
                if re.search(r'\bxv(?:::|\.)(?:lower_messages|layer_bridge)\b', code):
                    failures.append(f'{prefix}: references the retired layer bridge')
    for filename, implementations in (
        ('services.cppm', ('xv.fs', 'xv.address_space', 'xv.process')),
        ('memory_routes.cppm', ('xv.address_space',)),
    ):
        source = ROOT / 'routing' / 'boundary' / 'contracts' / filename
        for line in source.read_text().splitlines():
            if any(line.strip() == f'import {module};' for module in implementations):
                failures.append(f'{source.relative_to(ROOT)}: contract imports a service implementation')
    for contract in sorted(route_files()):
        if contract.is_file() and CALLBACK_PAYLOAD.search(contract.read_text()):
            failures.append(f'{contract.relative_to(ROOT)}: route passes an executable callback as data')
    if args.build:
        failures.extend(check_link_dependencies(args.build.resolve(), args.nm))
    if failures:
        raise SystemExit('Kernel routing boundary violations:\n' + '\n'.join(failures))


if __name__ == '__main__':
    main()
