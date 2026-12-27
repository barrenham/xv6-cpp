"""Build a private kernel with routed VM probes enabled."""
import json
import shlex
import subprocess


def build_kernel_probe(build, ninja, directory, mode):
    records = json.loads((build / 'compile_commands.json').read_text())
    link = subprocess.check_output([ninja, '-C', str(build), '-t', 'commands', 'kernel.elf'],
                                   text=True).splitlines()[-1]
    link = shlex.split(link.split(' && ')[1])
    sources = {'lower/traps/modules/arch/riscv/kernel_platform.cpp'}
    if mode == 2 or mode >= 5:
        sources.add('services/memory/internal/route_bindings.cpp')
    objects = {}
    for source in sorted(sources):
        record = next(row for row in records if row['file'].endswith('/kernel/' + source))
        command = shlex.split(record['command'])
        output = command.index('-o') + 1
        original = command[output]
        probe = directory / f'probe-{mode}-{source.split("/")[-1]}.obj'
        command[output] = str(probe)
        command[command.index('-DXV_VM_SELF_TEST=0')] = f'-DXV_VM_SELF_TEST={mode}'
        subprocess.run(command, cwd=record['directory'], check=True)
        objects[original] = str(probe)
    kernel = directory / f'probe-{mode}.elf'
    link = [objects.get(arg, arg) for arg in link]
    link[link.index('-o') + 1] = str(kernel)
    subprocess.run(link, cwd=build, check=True)
    return kernel
