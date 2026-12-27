#!/usr/bin/env python3
"""Check service routing status from a booted user shell."""
import argparse
from pathlib import Path
import shutil
import tempfile

from console_login import login_root
from fs_elf_plugins import Guest


def check_route(guest, name, values):
    body = guest.command(f'routectl show {name}', name)
    expected = [name, *values.split()]
    assert expected in [line.split() for line in body.splitlines()], body


def main():
    parser = argparse.ArgumentParser()
    for name in ('kernel', 'bootstrap', 'image'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--qemu', required=True)
    parser.add_argument('--cpus', type=int, required=True)
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix='xv-routes-') as directory:
        image = Path(directory) / 'root.img'
        shutil.copyfile(args.image, image)
        guest = Guest(args, image, args.kernel.parent / f'routes-{args.cpus}cpu.log')
        try:
            login_root(guest.expect, guest.process)
            providers = guest.command('cat /proc/fsplugins', 'ext3 0 mounted')
            rows = [line.split() for line in providers.splitlines()]
            for name in ('ext3', 'devfs', 'proc', 'ramfs', 'kpaths'):
                assert any(row[:3] == [name, '0', 'mounted'] for row in rows), providers
            check_route(guest, 'block_transfer', 'drivers request 1 ready')
            for route in ('scheduler_runnable', 'scheduler_create_task', 'scheduler_destroy_task'):
                check_route(guest, route, 'scheduler request 1 ready')
            check_route(guest, 'process_execution_dispatch', 'process request 1 ready')
            for route in ('sandbox_attach', 'sandbox_detach'):
                check_route(guest, route, 'sandbox request 1 ready')
            for route in ('sandbox_authorize', 'sandbox_inspect', 'sandbox_restrict'):
                check_route(guest, route, 'sandbox request 1 ready')
            check_route(guest, 'network_device_changed', 'net notification 1 ready')
            for route in ('memory_allocate_page', 'vm_map_anonymous', 'vm_map_shared_pages',
                          'vm_resize', 'vm_handle_fault', 'vm_copy_to', 'vm_grow_to'):
                check_route(guest, route, 'memory request 1 ready')
            for route in ('net_create_socket', 'net_socket_bind', 'net_socket_accept',
                          'net_socket_send', 'net_socket_receive', 'net_socket_close'):
                check_route(guest, route, 'net request 1 ready')
            for route in ('net_socket_read', 'net_socket_write', 'net_socket_poll', 'net_socket_stat'):
                check_route(guest, route, 'net request 1 ready')
            check_route(guest, 'scheduler_task_retirable', 'scheduler request 1 ready')
            check_route(guest, 'console_put_sync', 'drivers request 1 ready')
            check_route(guest, 'trap_gateway_page', 'trap request 1 ready')
            check_route(guest, 'trap_take_stack_frame', 'trap request 1 ready')
            check_route(guest, 'drivers_pin_terminal', 'drivers request 1 ready')
            for route, owner in (('net_run_timers', 'net'), ('ipc_run_collector', 'ipc'),
                                 ('fs_run_reclaimer', 'fs')):
                check_route(guest, route, f'{owner} request 1 ready')
            check_route(guest, 'drivers_run_hotplug', 'drivers request 1 ready')
            for route in ('ipc_query_local_socket', 'ipc_query_shared_memory', 'ipc_query_message_queue'):
                check_route(guest, route, 'ipc request 1 ready')
            for route in ('timer_interrupt', 'timer_pause', 'timer_uptime'):
                check_route(guest, route, 'timer request 1 ready')
            for route in ('memory_in_stack_window', 'memory_stack_margin_mapped'):
                check_route(guest, route, 'memory request 1 ready')
            check_route(guest, 'hardware_description', 'hardware request 1 ready')
            check_route(guest, 'mapping_load_page', 'memory request 1 ready')
            check_route(guest, 'io_object_read', 'io request 1 ready')
            check_route(guest, 'fs_last_external_file_ref', 'fs notification 1 ready')
            for name in ('process_poll_open', 'process_poll_watch', 'process_poll_sleep',
                         'process_poll_close', 'process_syscall_arguments', 'process_prepare_user_return',
                         'process_yield'):
                check_route(guest, name, 'process request 1 ready')
            check_route(guest, 'drivers_synchronize_code', 'drivers request 1 ready')
            for route in ('monotonic_milliseconds', 'arm_local_timer_earlier'):
                check_route(guest, route, 'trap request 1 ready')
            for name in ('fs_install_fd', 'fs_close_fd', 'fs_pin_fd'):
                check_route(guest, name, 'fs request 1 ready')
            for name in ('process_file_context', 'process_current_address_space'):
                check_route(guest, name, 'process request 1 ready')
            check_route(guest, 'memory_create_address_space', 'memory request 1 ready')
            check_route(guest, 'fs_file_read', 'fs request 1 ready')
            check_route(guest, 'ipc_local_send', 'ipc request 1 ready')
            check_route(guest, 'process_credentials_snapshot', 'process request 1 ready')
            body = guest.command('routectl list fs', 'fs_file_read')
            rows = [line.split() for line in body.splitlines() if line.rstrip().endswith('ready')]
            assert rows and all(row[1] == 'fs' for row in rows), body
            for name in ('process_task_registers', 'process_execution_select', 'process_poll_table'):
                guest.command(f'routectl show {name}', f'no matching route: {name}')
            plugins = guest.command('pluginctl list', 'charset:GB18030')
            for name in ('UTF-8', 'UTF-16LE', 'UTF-16BE', 'UTF-32LE', 'UTF-32BE', 'GB2312', 'GBK', 'GB18030'):
                assert any(f'charset:{name}' in line.split() and line.rstrip().endswith('active')
                           for line in plugins.splitlines()), name
            charset = guest.command('cat /kpaths/characters/transcode', 'receiver characters')
            assert 'requires /drivers/charset_encode' in charset, charset
            guest.command('ls /kpaths', 'interrupts')
            guest.command('ls /kpaths/interrupts', 'external_interrupt')
            check_route(guest, 'external_interrupt', 'interrupts request 1 ready')
            check_route(guest, 'drivers_deliver_irq', 'drivers request 1 ready')
            entry = guest.command('cat /kpaths/storage/block_transfer', 'handlers 1')
            assert 'path /storage/block_transfer' in entry and 'receiver drivers' in entry, entry
            entry = guest.command('cat /kpaths/storage/transfer', 'requires /storage/block_transfer')
            assert 'receiver volume' in entry, entry
            guest.command('cat /kpaths/drivers/missing_function', 'cannot open', failure=True)
            guest.command('mkdir /kpaths/storage/extra', 'failed', failure=True)
            for path, chinese, english in (
                ('/memory/vm/copy_string', '从用户地址复制以 NUL 结尾的字符串', 'Copy a NUL-terminated string'),
                ('/characters/transcode', '把输入从源编码转换为目标编码', 'Convert input from one encoding to another'),
                ('/storage/block_transfer', '从指定扇区起按长度执行块设备读写', 'Read or write the requested length'),
                ('/storage/transfer', '在租约许可的块范围内执行读写', 'Read or write within a leased range'),
                ('/memory/stack_probe', '调用诊断内核启用时的栈地址探测处理器', 'Call the stack address probe handler'),
            ):
                text = guest.command(f'cat /kpaths{path}', chinese)
                lines = text.splitlines()
                assert lines[0] == '说明（中文）' and chinese in lines[1], text
                heading = lines.index('Description (English)')
                assert heading > 1 and english in lines[heading + 1], text
                assert lines[heading + 3] == f'path {path}', text
            shared_mount = guest.command('routectl paths /storage', 'block_transfer')
            rows = [line.split() for line in shared_mount.splitlines() if line.startswith('/storage/')]
            assert any(row[:3] == ['/storage/acquire', 'volume_acquire', 'volume'] for row in rows), shared_mount
            assert any(row[:3] == ['/storage/block_transfer', 'block_transfer', 'drivers'] for row in rows), shared_mount
            assert len({row[0] for row in rows}) == len(rows), shared_mount
            body = guest.command('routectl show /storage/block_transfer', 'ready')
            assert ['/storage/block_transfer', 'block_transfer', 'drivers', 'request',
                    '1', 'ready'] in [line.split() for line in body.splitlines()], body
            body = guest.command('routectl deps /storage/transfer', '/storage/block_transfer')
            assert '/storage/block_transfer' in body.splitlines(), body
            guest.command('routectl show /storage/missing_function', 'no matching route: /storage/missing_function')
        finally:
            guest.close()


if __name__ == '__main__':
    main()
