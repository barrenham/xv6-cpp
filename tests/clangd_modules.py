#!/usr/bin/env python3
"""Check cross-module diagnostics, hover, definition and completion via real LSP.

Build the dev preset first. Reads CMake-built BMIs with the module builder off.
Uses unsaved editor buffers only; never changes project source files.
Background indexing is disabled so the probe only inspects opened files/BMIs and
can shut down without indexing the entire kernel and native standard library.
"""
import argparse
import json
from pathlib import Path
import queue
import subprocess
import tempfile
import threading
import time

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--clangd', required=True)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
source = root / 'kernel/services/process/modules/manager/internal/process_manager.cpp'
uri = source.as_uri()
original = source.read_text()
messages = queue.Queue()
errors = tempfile.TemporaryFile(mode='w+b')
process = subprocess.Popen(
    [args.clangd, '--background-index=false', '--log=error',
     '--query-driver=' + str(Path(args.clangd).resolve().parent / 'clang++')],
    cwd=root, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=errors,
)


def read_messages():
    try:
        while True:
            headers = {}
            while True:
                line = process.stdout.readline()
                if not line:
                    raise EOFError('clangd closed its output')
                if line in (b'\r\n', b'\n'):
                    break
                key, value = line.decode().split(':', 1)
                headers[key.lower()] = value.strip()
            length = int(headers['content-length'])
            data = bytearray()
            while len(data) < length:
                chunk = process.stdout.read(length - len(data))
                if not chunk:
                    raise EOFError('incomplete LSP message')
                data.extend(chunk)
            messages.put(json.loads(data))
    except Exception as error:
        messages.put(error)


threading.Thread(target=read_messages, daemon=True).start()
request_id = 0


def send(message):
    data = json.dumps(message).encode()
    process.stdin.write(f'Content-Length: {len(data)}\r\n\r\n'.encode() + data)
    process.stdin.flush()


def receive_until(predicate, timeout=25):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        message = messages.get(timeout=max(0.01, deadline - time.monotonic()))
        if isinstance(message, Exception):
            raise message
        if 'method' in message and 'id' in message:
            # Acknowledge optional server requests such as progress creation.
            send({'jsonrpc': '2.0', 'id': message['id'], 'result': None})
        if predicate(message):
            return message
    raise TimeoutError('LSP response timed out')


def notify(method, params):
    send({'jsonrpc': '2.0', 'method': method, 'params': params})


def request(method, params):
    global request_id
    request_id += 1
    current = request_id
    send({'jsonrpc': '2.0', 'id': current, 'method': method, 'params': params})
    response = receive_until(lambda message: message.get('id') == current)
    if 'error' in response:
        raise RuntimeError(response['error'])
    return response.get('result')


def position(text, offset):
    prefix = text[:offset]
    # Protocol positions are UTF-16 code units, not bytes or Python code points.
    return {'line': prefix.count('\n'),
            'character': len(prefix.rsplit('\n', 1)[-1].encode('utf-16-le')) // 2}


def at(text, token):
    return {'textDocument': {'uri': uri},
            'position': position(text, text.rindex(token))}


try:
    request('initialize', {
        'processId': None,
        'rootUri': root.as_uri(),
        'workspaceFolders': [{'uri': root.as_uri(), 'name': root.name}],
        'capabilities': {'textDocument': {'definition': {'linkSupport': True}}},
    })
    notify('initialized', {})
    notify('textDocument/didOpen', {
        'textDocument': {'uri': uri, 'languageId': 'cpp', 'version': 1, 'text': original},
    })
    diagnostic = receive_until(lambda message:
        message.get('method') == 'textDocument/publishDiagnostics'
        and message.get('params', {}).get('uri') == uri)
    problems = diagnostic['params'].get('diagnostics', [])
    assert not [item for item in problems if item.get('severity') == 1], problems
    print('module consumer diagnostics: no errors', flush=True)

    probe = original + '''
void xv_clangd_module_probe()
{
  xv::memory::PhysicalPageAllocator &memory = xv::memory::allocator();
  memory.max_order();
}
'''
    notify('textDocument/didChange', {
        'textDocument': {'uri': uri, 'version': 2}, 'contentChanges': [{'text': probe}],
    })
    hover = request('textDocument/hover', at(probe, 'PhysicalPageAllocator'))
    assert hover and 'PhysicalPageAllocator' in json.dumps(hover), hover
    print('cross-module type hover: passed', flush=True)

    definitions = request('textDocument/definition', at(probe, 'PhysicalPageAllocator'))
    assert definitions, 'no module definition returned'
    if not isinstance(definitions, list):
        definitions = [definitions]
    targets = [item.get('targetUri', item.get('uri', '')) for item in definitions]
    assert any(target.endswith('/page_allocator.cppm') for target in targets), targets
    print('cross-module definition: page_allocator.cppm', flush=True)

    completion_text = probe.replace('  memory.max_order();', '  memory.')
    notify('textDocument/didChange', {
        'textDocument': {'uri': uri, 'version': 3},
        'contentChanges': [{'text': completion_text}],
    })
    offset = completion_text.rindex('memory.') + len('memory.')
    completion = request('textDocument/completion', {
        'textDocument': {'uri': uri}, 'position': position(completion_text, offset),
        'context': {'triggerKind': 2, 'triggerCharacter': '.'},
    })
    items = completion.get('items', []) if isinstance(completion, dict) else completion
    labels = [item.get('filterText', item.get('label', '')).strip() for item in items or []]
    for name in ['allocate', 'deallocate', 'split_to_pages', 'supports', 'max_order']:
        assert any(name == label or label.startswith(name + '(') for label in labels), (name, labels)
    print('cross-module member completion: passed', flush=True)
    for version, type_name, module_file, methods in [
        (4, 'PhysicalAddress', 'physical_address.cppm',
         ['raw', 'page_number', 'is_aligned', 'align_up', 'align_down', 'advanced']),
        (5, 'PhysicalMemoryRange', 'physical_memory_range.cppm',
         ['begin', 'end', 'contains', 'contains_block', 'page_index', 'page_address']),
        (6, 'SpinLock', 'spinlock.cppm',
         ['init', 'acquire', 'release', 'holding', 'kind', 'name']),
        (7, 'AddressSpace', 'address_space.cppm',
         ['size', 'copy_in', 'copy_out', 'copy_string', 'resize', 'handle_fault']),
        (8, 'DescriptorTable', 'table.cppm',
         ['get', 'install', 'take', 'close', 'duplicate', 'close_all']),
        (9, 'WorkingDirectory', 'table.cppm',
         ['get', 'duplicate', 'replace', 'clear']),
        (10, 'Inode', 'inode.cppm', ['kind', 'device_major', 'device', 'number', 'size_bytes']),
        (11, 'Buffer', 'block_cache.cppm', ['bytes', 'block_number', 'device']),
    ]:
        namespace = ('sync' if type_name == 'SpinLock' else
                     'fs' if type_name in ['Inode', 'Buffer', 'DescriptorTable', 'WorkingDirectory'] else
                     'process' if type_name in ['AddressSpace']
                     else 'memory')
        value_probe = original + (
            '\nvoid xv_clangd_value_probe()\n{\n'
            f'  xv::{namespace}::{type_name} value;\n  value.\n}}\n'
        )
        notify('textDocument/didChange', {
            'textDocument': {'uri': uri, 'version': version},
            'contentChanges': [{'text': value_probe}],
        })
        definitions = request('textDocument/definition', at(value_probe, type_name))
        if not isinstance(definitions, list):
            definitions = [definitions] if definitions else []
        targets = [item.get('targetUri', item.get('uri', '')) for item in definitions]
        assert any(target.endswith('/' + module_file) for target in targets), targets
        offset = value_probe.rindex('value.') + len('value.')
        completion = request('textDocument/completion', {
            'textDocument': {'uri': uri}, 'position': position(value_probe, offset),
            'context': {'triggerKind': 2, 'triggerCharacter': '.'},
        })
        items = completion.get('items', []) if isinstance(completion, dict) else completion
        labels = [item.get('filterText', item.get('label', '')).strip() for item in items or []]
        for name in methods:
            assert any(name == label or label.startswith(name + '(') for label in labels), (name, labels)
        print(f'{type_name} definition and member completion: passed', flush=True)
    memory_uri = uri
    driver_file = root / 'kernel/boot/main.cpp'
    driver_text = driver_file.read_text()
    uri = driver_file.as_uri()
    notify('textDocument/didOpen', {
        'textDocument': {'uri': uri, 'languageId': 'cpp', 'version': 1,
                         'text': driver_text},
    })
    diagnostic = receive_until(lambda message:
        message.get('method') == 'textDocument/publishDiagnostics'
        and message.get('params', {}).get('uri') == uri)
    problems = diagnostic['params'].get('diagnostics', [])
    assert not [item for item in problems if item.get('severity') == 1], problems
    for version, type_name, service, module_file, methods in [
        (2, 'SerialPort', 'serial_port', 'serial_port.cppm',
         ['attach', 'write', 'put_sync', 'drain', 'handle_interrupt', 'initialize', 'irq']),
        (3, 'BlockDevice', 'block_device', 'block_device.cppm',
         ['transfer', 'handle_interrupt', 'initialize', 'irq']),
        (4, 'InterruptController', 'interrupt_controller', 'interrupt_controller.cppm',
         ['initialize_hart', 'enable', 'claim', 'complete', 'set_priority']),
        (8, 'BlockCache', 'cache', 'block_cache.cppm', ['read', 'write', 'pin', 'unpin', 'release']),
        (10, 'FileSystem', 'filesystem', 'filesystem.cppm', ['lookup_entry', 'create_at', 'link_at', 'unlink_at', 'read', 'write']),
        (11, 'OpenFileTable', 'files', 'open_file.cppm', ['allocate', 'retain', 'release', 'read', 'write', 'stat', 'ioctl']),
        (12, 'DeviceRegistry', 'devices', 'open_file.cppm', ['attach', 'get']),
        (13, 'TrapController', 'controller', 'trap_controller.cppm',
         ['initialize_hart', 'handle_user', 'handle_kernel', 'prepare_return', 'return_to_user']),
        (15, 'KernelPageTable', 'kernel_page_table', 'kernel_page_table.cppm',
         ['initialize', 'activate_hart', 'root']),
        (16, 'VirtualFileSystem', 'filesystem', 'vfs.cppm', ['lookup', 'create', 'link', 'unlink', 'mount_service']),
    ]:
        namespace = ('memory' if type_name == 'KernelPageTable' else
                     'trap' if type_name in ['TrapController'] else
                     'fs' if type_name in ['BlockCache', 'FileSystem', 'VirtualFileSystem', 'OpenFileTable', 'DeviceRegistry']
                     else 'drivers')
        initializer = f'xv::{namespace}::{service}()'
        if type_name == 'FileSystem':
            initializer = 'xv::fs::filesystem().root()->owner()'
        probe = driver_text + (
            '\nvoid xv_clangd_driver_probe()\n{\n'
            f'  xv::{namespace}::{type_name} &device = {initializer};\n'
            '  device.\n}\n'
        )
        notify('textDocument/didChange', {
            'textDocument': {'uri': uri, 'version': version},
            'contentChanges': [{'text': probe}],
        })
        hover = request('textDocument/hover', at(probe, type_name))
        assert hover and type_name in json.dumps(hover), hover
        definitions = request('textDocument/definition', at(probe, type_name))
        if not isinstance(definitions, list):
            definitions = [definitions] if definitions else []
        targets = [item.get('targetUri', item.get('uri', '')) for item in definitions]
        assert any(target.endswith('/' + module_file) for target in targets), targets
        offset = probe.rindex('device.') + len('device.')
        completion = request('textDocument/completion', {
            'textDocument': {'uri': uri}, 'position': position(probe, offset),
            'context': {'triggerKind': 2, 'triggerCharacter': '.'},
        })
        items = completion.get('items', []) if isinstance(completion, dict) else completion
        labels = [item.get('filterText', item.get('label', '')).strip() for item in items or []]
        for name in methods:
            assert any(name == label or label.startswith(name + '(') for label in labels), (name, labels)
        print(f'{type_name} hover, definition and member completion: passed', flush=True)
    notify('textDocument/didClose', {'textDocument': {'uri': uri}})
    uri = memory_uri
    opened = []
    private_process_types = {
        'kernel/services/process/modules/manager/internal/assembly.cpp':
            ('Process &process', '/modules/lifecycle/internal/descriptor.cppm'),
        'kernel/services/process/modules/exec/internal/elf_loader.cpp':
            ('ExecutableLoader &', '/modules/exec/internal/api.cppm'),
    }
    for relative in ['kernel/services/network/modules/dhcp/message.cppm', 'kernel/services/network/modules/dhcp/message.cpp',
                     'kernel/services/network/modules/dhcp/lease.cppm', 'kernel/services/network/modules/dhcp/lease.cpp',
                     'kernel/services/network/modules/dhcp/client.cppm', 'kernel/services/network/modules/dhcp/client.cpp',
                     'tests/dhcp_contract.cpp', 'user/tests/dhcptest.cpp',
                     'kernel/services/network/modules/ethernet/port.cppm', 'kernel/services/network/modules/bridge/bridge.cppm',
                     'kernel/services/network/modules/bridge/bridge.cpp', 'kernel/services/network/modules/bridge/manager.cpp',
                     'tests/bridge_contract.cpp', 'user/tests/bridgetest.cpp',
                     'kernel/services/network/modules/interfaces/configuration.cppm', 'kernel/services/network/modules/interfaces/configuration.cpp',
                     'kernel/services/network/modules/management/control.cppm', 'kernel/services/network/modules/management/control.cpp', 'kernel/services/network/boundary/abi/netctl.h',
                     'kernel/lower/syscalls/modules/handlers/sysnetctl.cpp', 'tests/network_control.cpp',
                     'user/apps/network/netctl/netctl.cpp', 'user/tests/netctltest.cpp',
                     'kernel/services/network/modules/interfaces/interface.cppm', 'kernel/services/network/modules/interfaces/interface.cpp',
                     'kernel/services/network/modules/interfaces/loopback.cppm', 'kernel/services/network/modules/interfaces/loopback.cpp',
                     'kernel/services/network/modules/interfaces/ethernet_interface.cppm', 'kernel/services/network/modules/interfaces/ethernet_interface.cpp',
                     'kernel/services/network/modules/interfaces/tunnel.cppm', 'kernel/services/network/modules/interfaces/tunnel.cpp',
                     'kernel/services/network/modules/routing/routing.cppm', 'kernel/services/network/modules/routing/routing.cpp',
                     'kernel/services/network/shared/packet.cpp', 'tests/network_interfaces.cpp', 'user/tests/multinet.cpp',
                     'kernel/io/object.cppm',
                     'kernel/services/filesystem/modules/file/file_operations.cppm', 'kernel/services/filesystem/modules/file/file_operations.cpp',
                     'kernel/services/filesystem/modules/file/open_file.cppm', 'kernel/services/filesystem/modules/file/open_file.cpp',
                     'kernel/services/network/shared/packet.cppm', 'kernel/services/network/internal/stack.cpp',
                     'kernel/services/network/modules/ethernet/ethernet.cpp', 'kernel/services/network/modules/arp/arp.cpp',
                     'kernel/services/network/modules/ipv4/ipv4.cppm', 'kernel/services/network/modules/ipv4/ipv4.cpp', 'kernel/services/network/modules/icmp/icmp.cpp',
                     'kernel/services/network/modules/transport/udp.cpp', 'kernel/services/network/modules/transport/tcp.cppm',
                     'kernel/services/network/modules/transport/tcp_protocol.cpp',
                     'user/runtime/dns/codec.h', 'user/runtime/dns/codec.cpp',
                     'user/runtime/dns/dns.h', 'user/runtime/dns/resolver.cpp',
                     'user/apps/network/nslookup/nslookup.cpp', 'user/tests/dnstest.cpp',
                     'tests/dns_contract.cpp',
                     'user/runtime/http/http.h', 'user/runtime/http/codec.h',
                     'user/runtime/http/codec.cpp', 'user/runtime/http/client.cpp',
                     'user/apps/network/curl/curl.cpp', 'user/tests/httptest.cpp',
                     'tests/http_contract.cpp',
                     'kernel/services/network/modules/transport/retransmission_timer.cppm',
                     'kernel/services/network/modules/transport/stream_buffer.cppm', 'kernel/services/network/modules/transport/congestion.cppm',
                     'kernel/services/network/modules/socket/tcp_sender.cpp', 'kernel/services/network/modules/socket/tcp_receiver.cpp',
                     'tests/tcp_contract.cpp', 'tests/tcp_buffers.cpp', 'user/tests/tcpduplex.cpp',
                     'kernel/services/network/modules/socket/socket.cppm', 'kernel/services/network/modules/socket/registry.cpp',
                     'kernel/services/network/modules/socket/tcp_socket.cppm', 'kernel/services/network/modules/socket/tcp_socket.cpp',
                     'kernel/services/network/modules/socket/udp_socket.cpp', 'kernel/services/network/modules/socket/inet_socket.cpp',
                     'kernel/lower/syscalls/modules/handlers/syssocket.cpp', 'user/tests/sockettest.cpp',
                     'kernel/lower/drivers/modules/net/ethernet.cppm',
                     'drivers/backends/e1000/device.cppm',
                     'drivers/backends/e1000/device.cpp',
                     'kernel/services/network/boundary/net.cppm',
                     'kernel/services/network/boundary/kernel_routes.cpp',
                     'kernel/services/network/internal/routes.cppm',
                     'kernel/services/network/internal/platform/kernel_platform.cpp',
                     'user/tests/nettest.cpp',
                     'tests/network_contract.cpp', 'tests/network_test_device.cpp',
                     'tests/network_test_platform.cpp',
                     'tests/allocator_contract.cpp', 'tests/allocator_test_platform.cpp',
                     'kernel/core/memory/address/physical_address.cppm', 'kernel/core/memory/allocator/allocator_service.cpp',
                     'tests/sync_contract.cpp', 'tests/sync_test_platform.cpp',
                     'kernel/core/sync/lock.cppm', 'kernel/core/sync/spin/spinlock.cppm',
                     'kernel/core/sync/sleep/sleeplock.cpp', 'kernel/services/filesystem/modules/pipe/pipe.cpp',
                     'tests/driver_test_platform.cpp', 'tests/driver_contract.cpp',
                     'drivers/backends/serial/device.cppm',
                     'kernel/lower/drivers/modules/tty/core/terminal_output.cppm',
                     'kernel/lower/drivers/modules/tty/pty/pty.cppm',
                     'kernel/lower/drivers/modules/tty/pty/pty.cpp',
                     'user/apps/terminal/pty/pty.cpp',
                     'user/tests/ptytest.cpp',
                     'user/tests/poll_checks.cpp',
                     'user/tests/nonblock_checks.cpp',
                     'kernel/lower/syscalls/modules/handlers/syspoll.cpp',
                     'kernel/core/sync/poll_table.cppm',
                     'kernel/services/process/boundary/poll_entry.cppm',
                     'kernel/services/process/boundary/poll_wait.cppm',
                     'kernel/services/process/modules/manager/wait/poll_wait.cpp',
                     'kernel/lower/drivers/modules/tty/core/tty.cpp',
                     'kernel/lower/drivers/modules/tty/core/tty.cppm',
                     'kernel/lower/drivers/modules/tty/ldisc/line_discipline.cppm',
                     'kernel/lower/drivers/modules/tty/ldisc/n_tty.cppm',
                     'kernel/lower/drivers/modules/tty/ldisc/n_tty.cpp',
                     'user/runtime/termios.cpp',
                     'user/tests/ttytest.cpp',
                     'user/apps/terminal/stty/stty.cpp',
                     'examples/kernel-driver/virtio_block.cpp',
                     'kernel/lower/drivers/modules/board/qemu_virt.cpp',
                     'tests/process_contract.cpp',
                     'kernel/services/process/boundary/api.cppm',
                     'kernel/services/process/modules/address_space/internal/api.cppm',
                     'kernel/services/process/modules/arch/internal/api.cppm',
                     'kernel/services/process/modules/credentials/internal/api.cppm',
                     'kernel/services/process/modules/exec/internal/api.cppm',
                     'kernel/services/process/modules/lifecycle/internal/api.cppm',
                     'kernel/services/process/modules/lifecycle/internal/threads.cpp',
                     'kernel/services/process/modules/manager/internal/api.cppm',
                     'kernel/services/process/modules/manager/internal/assembly.cpp',
                     'kernel/services/process/modules/manager/families/process_families_manager.cppm',
                     'kernel/services/process/modules/manager/threads/thread_operations.cpp',
                     'kernel/services/process/modules/manager/groups/process_membership.cppm',
                     'kernel/services/process/modules/manager/groups/process_groups.cppm',
                     'kernel/services/process/modules/manager/groups/process_groups.cpp',
                     'kernel/services/process/modules/signals/internal/api.cppm',
                     'kernel/services/process/modules/signals/internal/process_signals.cpp',
                     'kernel/services/process/modules/signals/internal/user_signals.cpp',
                     'user/runtime/signals.cpp',
                     'user/tests/signal_handlers.cpp',
                     'user/tests/child_signals.cpp',
                     'kernel/services/process/modules/manager/signals/signal_delivery.cpp',
                     'tests/signal_checks.cpp',
                     'user/tests/signaltest.cpp',
                     'kernel/services/process/modules/manager/groups/group_operations.cpp',
                     'kernel/services/process/modules/manager/groups/terminal_control.cpp',
                     'user/tests/fgtest.cpp',
                     'user/tests/jobtest.cpp',
                     'kernel/services/process/modules/manager/families/wait_child.cpp',
                     'user/apps/shell/sh/sh.cpp',
                     'kernel/services/process/modules/manager/groups/kernel_platform.cpp',
                     'tests/process_groups_checks.cpp',
                     'tests/process_groups_contract.cpp',
                     'user/tests/grouptest.cpp',
                     'kernel/services/filesystem/modules/descriptors/table.cpp',
                     'kernel/services/memory/modules/address_space/address_space.cpp',
                     'kernel/services/scheduler/internal/runtime/scheduler_runtime.cpp',
                     'kernel/services/scheduler/internal/runtime/scheduler_runtime.cppm',
                     'kernel/services/scheduler/modules/policies/cfs.cppm',
                     'kernel/services/scheduler/modules/policies/round_robin.cppm',
                     'kernel/services/scheduler/modules/policies/mlfq.cppm',
                     'kernel/services/scheduler/boundary/runtime.cppm',
                     'kernel/services/scheduler/internal/assembly.cpp',
                     'kernel/services/scheduler/internal/task.cpp',
                     'kernel/services/process/modules/arch/internal/execution.cpp',
                     'kernel/services/process/modules/arch/internal/cpu.cppm', 'kernel/services/process/modules/arch/internal/cpu.cpp',
                     'kernel/services/process/modules/arch/internal/first_return.cpp',
                     'kernel/services/process/modules/manager/wait/sleep.cpp',
                     'kernel/services/process/modules/manager/internal/process_manager.cppm',
                     'kernel/services/process/modules/manager/storage/process_store.cppm',
                     'kernel/services/process/modules/manager/storage/paged_process_store.cpp',
                     'kernel/services/scheduler/modules/queues/fifo_ready_queue.cpp',
                     'kernel/services/process/modules/manager/storage/process_store.cpp',
                     'kernel/services/process/modules/manager/wait/wait_channels.cpp',
                     'kernel/services/process/modules/arch/internal/cpu_affinity.cpp',
                     'tests/process_storage_checks.cpp',
                     'tests/process_storage_test_platform.cpp',
                     'tests/process_storage_contract.cpp',
                     'kernel/services/process/modules/manager/storage/kernel_platform.cpp',
                     'kernel/services/process/modules/exec/internal/elf_loader.cpp',
                     'tests/fs_contract.cpp', 'tests/fs_test_platform.cpp',
                     'kernel/services/filesystem/modules/vfs/vfs.cppm', 'kernel/services/filesystem/modules/vfs/vfs.cpp',
                                          'user/tests/devfstest.cpp',
                     'user/tests/namedptytest.cpp', 'user/tests/procfstest.cpp',
                     'user/apps/system/ps/ps.cpp', 'user/apps/system/free/free.cpp',
                     'user/runtime/pty.cpp', 'tests/fs_driver_platform.cpp',
                                                               'kernel/services/filesystem/modules/buffer/page_buffer.cppm', 'kernel/services/filesystem/modules/buffer/page_buffer.cpp',
                     'user/tests/ramfstest.cpp',
                     'kernel/services/filesystem/modules/vfs/permissions.cpp', 'kernel/services/process/modules/credentials/internal/api.cppm',
                     'user/runtime/environment.cpp', 'user/runtime/accounts.cpp',
                     'user/apps/shell/sh/environment.cpp', 'user/apps/coreutils/env/env.cpp',
                     'user/apps/accounts/id/id.cpp', 'user/apps/accounts/useradd/useradd.cpp', 'user/apps/accounts/su/su.cpp',
                     'user/apps/filesystem/chmod/chmod.cpp', 'user/apps/filesystem/chown/chown.cpp',
                     'user/tests/envtest.cpp', 'user/tests/permissiontest.cpp',
                     'kernel/services/filesystem/boundary/fs.cppm', 'kernel/services/filesystem/modules/cache/lru_block_cache.cpp',
                     'kernel/lower/syscalls/boundary/syscall.cppm',
                     'kernel/lower/syscalls/internal/arguments.cppm', 'kernel/lower/syscalls/internal/registry.cppm',
                     'kernel/lower/syscalls/boundary/syscall.cpp', 'kernel/lower/syscalls/internal/arguments.cpp',
                     'kernel/lower/syscalls/modules/handlers/sysfile.cpp', 'kernel/lower/syscalls/modules/handlers/sysproc.cpp',
                     'kernel/lower/syscalls/modules/handlers/sysvm.cpp',
                     'tests/trap_contract.cpp', 'tests/trap_test_platform.cpp',
                     'kernel/lower/traps/boundary/trap.cppm', 'kernel/lower/traps/modules/event/trap_event.cppm',
                     'kernel/lower/traps/modules/controller/trap_controller.cpp',
                     'kernel/lower/traps/modules/handlers/system_call.cpp',
                     'kernel/services/timer/modules/clock/tick_clock.cpp',
                     'kernel/core/memory/paging/kernel_page_table.cppm',
                     'kernel/core/memory/paging/kernel_page_table.cpp',
                     'kernel/core/support/print.cppm', 'kernel/core/support/printk.cpp',
                     'kernel/core/support/runtime.cppm', 'kernel/core/support/string.cpp',
                     'kernel/core/support/compiler_memory.cpp',
                     'kernel/core/arch/arch.cppm', 'kernel/core/sync/interrupts.cppm',
                     'kernel/core/sync/platform/kernel_bridge.cpp',
                     'kernel/core/sync/platform/kernel_platform.cpp',
                     'kernel/core/memory/paging/user_paging.cppm',
                     'kernel/services/filesystem/modules/descriptors/platform.cppm',
                     'kernel/services/filesystem/modules/descriptors/kernel_platform.cpp',
                     'tests/process_test_platform.cpp', 'tests/runtime_contract.cpp',
                     'kernel/boot/boot.cppm', 'kernel/boot/state.cppm',
                     'kernel/boot/start.cpp', 'kernel/boot/entry.cpp',
                     'kernel/core/memory/boot/kalloc.cpp',
                     'kernel/core/support/stats.cpp',
                     'kernel/lower/traps/modules/arch/riscv/entry.cpp',
                     'kernel/routing/boundary/upper/routes.cppm',
                     'kernel/routing/modules/bridge/layer_bridge.cpp',
                     'kernel/routing/boundary/lower/lower_messages.cppm',
                     'kernel/lower/traps/modules/arch/riscv/kernel_platform.cpp']:
        file = root / relative
        target_uri = file.as_uri()
        notify('textDocument/didOpen', {
            'textDocument': {'uri': target_uri, 'languageId': 'cpp', 'version': 1,
                             'text': file.read_text()},
        })
        diagnostic = receive_until(lambda message:
            message.get('method') == 'textDocument/publishDiagnostics'
            and message.get('params', {}).get('uri') == target_uri)
        problems = diagnostic['params'].get('diagnostics', [])
        assert not [item for item in problems if item.get('severity') == 1], (relative, problems)
        print(relative + ': prebuilt modules, no errors', flush=True)
        if relative in private_process_types:
            token, module_file = private_process_types[relative]
            source_text = file.read_text()
            location = {'textDocument': {'uri': target_uri},
                        'position': position(source_text, source_text.index(token))}
            definitions = request('textDocument/definition', location)
            if not isinstance(definitions, list):
                definitions = [definitions] if definitions else []
            targets = [item.get('targetUri', item.get('uri', '')) for item in definitions]
            assert any(target.endswith(module_file) for target in targets), targets
        if relative == 'kernel/lower/traps/modules/arch/riscv/kernel_platform.cpp':
            target_text = file.read_text()
            qualifier = 'xv::lower_messages::'
            offset = target_text.index(qualifier + 'system_call.publish()') + len(qualifier)
            location = {'textDocument': {'uri': target_uri},
                        'position': position(target_text, offset)}
            hover = request('textDocument/hover', location)
            assert hover and 'system_call' in json.dumps(hover), hover
            definitions = request('textDocument/definition', location)
            assert definitions, 'no lower syscall channel definition returned'
            if not isinstance(definitions, list):
                definitions = [definitions]
            targets = [item.get('targetUri', item.get('uri', ''))
                       for item in definitions]
            assert any(target.endswith('/kernel/routing/boundary/lower/lower_messages.cppm')
                       for target in targets), targets
            print('lower syscall channel hover and module definition: passed', flush=True)

        opened.append(target_uri)
    for target_uri in opened:
        notify('textDocument/didClose', {'textDocument': {'uri': target_uri}})
    notify('textDocument/didClose', {'textDocument': {'uri': uri}})
    request('shutdown', None)
    notify('exit', None)
    process.wait(timeout=5)
    assert process.returncode == 0, process.returncode
except Exception:
    errors.seek(0)
    print(errors.read().decode(errors='replace')[-6000:])
    raise
finally:
    if process.poll() is None:
        process.terminate()
        try:
            process.wait(timeout=3)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()
    errors.close()
