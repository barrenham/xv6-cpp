#!/usr/bin/env python3
"""Check direct calls and layer transitions at the kernel domain boundaries."""

import argparse
import json
from pathlib import Path
import re
import subprocess


ROOT = Path(__file__).resolve().parents[1] / 'kernel'
UPPER = {
    'services/filesystem': 'fs',
    'services/volume': 'volume',
    'services/network': 'net',
    'services/process': 'process',
    'services/sandbox': 'sandbox',
    'services/scheduler': 'scheduler',
    'services/timer': 'timer',
    'services/memory': 'memory',
    'core/ipc': 'ipc',
}
LOWER = {
    'lower/drivers': 'drivers',
    'lower/syscalls': 'syscall',
    'lower/traps': 'trap',
    'lower/hardware': 'hardware',
    'plugins': 'plugins',
}
NAMESPACES = (set(UPPER.values()) | set(LOWER.values())) - {'memory'}
LAYOUTS = {*UPPER, *LOWER, 'lower/hardware', 'routing'}
LINK_DOMAINS = {**UPPER, **LOWER, 'core/memory': 'memory', 'core/sync': 'sync',
                'core/support': 'support', 'boot': 'boot'}
RUNTIME_SYMBOLS = {'memcpy', 'memcmp', 'memset', 'memmove', '__cxa_pure_virtual',
                   'strcmp', 'strcpy', 'strlen'}
IMPLEMENTATIONS = {f'xv.{owner}': owner for owner in set(UPPER.values()) | set(LOWER.values())}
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


def directions():
    routing = ROOT / 'routing'
    sources = ('boundary/upper/routes.inc', 'boundary/contracts/device_routes.inc', 'boundary/contracts/plugin_routes.inc',
               'boundary/contracts/socket_routes.inc')
    ports = {}
    for filename in sources:
        for direction, name in re.findall(r'XV_ROUTE\(\w+, (Upward|Downward|Request|Notification), (\w+),',
                                          (routing / filename).read_text()):
            ports[name] = direction
    for directory in (*UPPER, *LOWER):
        contract = ROOT / directory / 'boundary/route_contracts.inc'
        if contract.is_file():
            for direction, name in re.findall(r'XV_KERNEL_ROUTE\(\w+, (Upward|Downward), (\w+),',
                                              contract.read_text()):
                ports[name] = direction
    for filename, macro, prefix in (
        ('memory_services.inc', 'XV_MEMORY_SERVICE', 'memory_'),
        ('address_space_routes.inc', 'XV_ADDRESS_ROUTE', 'vm_'),
    ):
        for name in re.findall(rf'{macro}\((\w+),', (routing / 'boundary/contracts' / filename).read_text()):
            ports[prefix + name] = 'Upward'
    for name in re.findall(r'XV_OBJECT_ROUTE\((\w+),',
                           (routing / 'boundary/contracts/object_routes.inc').read_text()):
        ports[f'io_object_{name}'] = 'Upward'
    ports.update({name: 'Upward' for name in
                  ('io_object_device_control', 'io_object_executable_image')})
    for name in re.findall(r'XV_MAPPING_ROUTE\((\w+),',
                           (routing / 'boundary/contracts/mapping_routes.inc').read_text()):
        ports[f'mapping_{name}'] = 'Request'
    for name in ('process_vm_synchronize', 'process_vm_wake',
                 'fs_reclaim_pages', 'fs_reclaim_pages_slow'):
        ports[name] = 'Request'
    return ports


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
    wiring = ROOT / 'routing/modules/bridge/assembly.cpp'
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

    ports = directions()
    failures = check_implementation_imports()
    for directory in sorted(LAYOUTS):
        module_root = ROOT / directory
        for partition in ('boundary', 'modules'):
            if not (module_root / partition).is_dir():
                failures.append(f'{directory}: missing {partition} directory')
        for path in sorted(module_root.iterdir()):
            if path.is_file() and path.suffix in SOURCE_SUFFIXES:
                failures.append(f'{path.relative_to(ROOT)}: source must live inside its module boundary')
    for directory, domain in (UPPER | LOWER).items():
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
                    for dependency in UPPER | LOWER:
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
                if domain in LOWER and 'process_task_registers' in code:
                    failures.append(f'{prefix}: lower layer accesses a writable trap frame')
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
                    if directory in LOWER and name.startswith('volume_'):
                        failures.append(f'{prefix}: lower layer bypasses disk publication')
                    if directory in LOWER and ports.get(name) == 'Upward' and action in {'send', 'invoke'}:
                        failures.append(f'{prefix}: lower layer bypasses the bridge for {name}')
                    if directory in LOWER and ports.get(name) in {'Request', 'Notification'}:
                        failures.append(f'{prefix}: lower layer accesses upper-only route {name}')
                    if directory in UPPER and name in ports and action in {
                        'from_lower', 'invoke_from_lower', 'local', 'invoke_local',
                    }:
                        failures.append(f'{prefix}: upper layer uses a lower entry for {name}')
                if directory in UPPER and 'xv::lower_messages::' in code:
                    failures.append(f'{prefix}: upper layer accesses the lower dispatcher')
                if directory in LOWER and 'xv::routes::network_device_changed.publish' in code:
                    failures.append(f'{prefix}: lower event bypasses the bridge')
    for filename, implementations in (
        ('services.cppm', ('xv.fs', 'xv.address_space', 'xv.process')),
        ('memory_routes.cppm', ('xv.address_space',)),
    ):
        source = ROOT / 'routing' / 'boundary' / 'contracts' / filename
        for line in source.read_text().splitlines():
            if any(line.strip() == f'import {module};' for module in implementations):
                failures.append(f'{source.relative_to(ROOT)}: contract imports a service implementation')
    contracts = set((ROOT / 'routing/boundary').rglob('*.inc'))
    contracts.update(ROOT / directory / 'boundary/route_contracts.inc' for directory in UPPER | LOWER)
    for contract in sorted(contracts):
        if contract.is_file() and CALLBACK_PAYLOAD.search(contract.read_text()):
            failures.append(f'{contract.relative_to(ROOT)}: route passes an executable callback as data')
    if args.build:
        failures.extend(check_link_dependencies(args.build.resolve(), args.nm))
    if failures:
        raise SystemExit('Kernel routing boundary violations:\n' + '\n'.join(failures))


if __name__ == '__main__':
    main()
