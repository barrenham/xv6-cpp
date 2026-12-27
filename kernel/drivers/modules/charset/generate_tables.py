"""Generate GB codec tables from the build interpreter's standard codecs."""
import sys
from pathlib import Path


def trails():
    yield from range(0x40, 0x7F)
    yield from range(0x80, 0xFF)


def table(encoding):
    decoded = []
    mapped = set()
    for lead in range(0x81, 0xFF):
        for trail in trails():
            try:
                scalar = ord(bytes([lead, trail]).decode(encoding))
            except UnicodeDecodeError:
                scalar = 0
            decoded.append(scalar)
            if scalar:
                mapped.add(scalar)

    encoded = []
    for scalar in sorted(mapped):
        pair = chr(scalar).encode(encoding)
        if len(pair) == 2:
            assert scalar <= 0xFFFF
            encoded.append((scalar << 16) | int.from_bytes(pair, 'big'))
    return decoded, encoded


def ranges():
    result = []
    for scalar in range(0x80, 0x110000):
        if 0xD800 <= scalar <= 0xDFFF:
            continue
        data = chr(scalar).encode('gb18030')
        if len(data) != 4:
            continue
        a, b, c, d = data
        index = (((a - 0x81) * 10 + b - 0x30) * 126 + c - 0x81) * 10 + d - 0x30
        if result:
            first, start, count = result[-1]
            if scalar == first + count and index == start + count:
                result[-1] = (first, start, count + 1)
                continue
        result.append((scalar, index, 1))
    return result


def array(out, kind, name, values, width):
    print(f'constexpr {kind} {name}[] = {{', file=out)
    for i in range(0, len(values), width):
        print('  ' + ', '.join(values[i:i + width]) + ',', file=out)
    print('};', file=out)


if __name__ == '__main__':
    path = Path(sys.argv[1])
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_suffix('.tmp')
    with temporary.open('w') as out:
        for codec in ('gb2312', 'gbk', 'gb18030'):
            decode, encode = table(codec)
            array(out, 'unsigned short', codec + '_decode', [hex(n) for n in decode], 12)
            array(out, 'unsigned', codec + '_encode', [hex(n) for n in encode], 8)
        mapping = ranges()
        for label, data in (('scalar', mapping), ('index', sorted(mapping, key=lambda row: row[1]))):
            array(out, 'Range', 'gb18030_' + label,
                  [f'{{{scalar}, {index}, {count}}}' for scalar, index, count in data], 4)
    temporary.replace(path)
