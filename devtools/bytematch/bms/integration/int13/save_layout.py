#!/usr/bin/env python3
"""Print the layout of a Source save file, to compare it between platforms.

    save_layout.py <file.sav>

Prints the 'JSAV' container header, the field records of the global block
(GameHeader and what follows) and the embedded level state files.  The field
record sizes follow from the data descriptions, so they match i386 only if
every saved field keeps its i386 width.
"""
import struct
import sys

MAX_PATH = 260  # tier0/platform.h on every platform


def cstring(data):
    return data.split(b'\0', 1)[0].decode('latin-1')


data = open(sys.argv[1], 'rb').read()
magic, version, size, token_count, token_size = struct.unpack_from('<4s4i', data)
print(f'magic {magic.decode()} version {version:#x} data {size} tokens {token_count} token bytes {token_size}')
at = 20
tokens = data[at:at + token_size].split(b'\0')
at += token_size
body, end = at, at + size

# CSave records: int16 size, int16 token, data.  A structure starts with a
# record named after it whose int is the number of field records that follow.
structures = ('GameHeader', 'GLOBAL', 'cEntities', 'adjacentLevels')
while at + 4 <= end:
    length, token = struct.unpack_from('<hH', data, at)
    if not 0 <= token < len(tokens) or length < 0 or at + 4 + length > end:
        break
    name = tokens[token].decode('latin-1')
    value = data[at + 4:at + 4 + length]
    at += 4 + length
    if name in structures and length == 4:
        count = struct.unpack('<i', value)[0]
        print(f'  {name}: {count} fields')
        for _ in range(count):
            length, token = struct.unpack_from('<hH', data, at)
            field = tokens[token].decode('latin-1')
            value = data[at + 4:at + 4 + length]
            at += 4 + length
            shown = str(struct.unpack('<i', value)[0]) if length == 4 else repr(cstring(value))[:60]
            print(f'    {field:<20} {length:>4} bytes  {shown}')
        if name != 'GameHeader':
            break
    else:
        break
print(f'global block ends at {end} of {len(data)} file bytes')

files = struct.unpack_from('<i', data, end)[0]
print(f'{files} level state files')
at = end + 4
while at + MAX_PATH + 4 <= len(data):
    name = cstring(data[at:at + MAX_PATH])
    length = struct.unpack_from('<i', data, at + MAX_PATH)[0]
    at += MAX_PATH + 4
    if not name or length < 0 or at + length > len(data):
        print(f'unreadable entry at {at - MAX_PATH - 4}')
        break
    head = data[at:at + 8]
    tag = f' tag version {struct.unpack_from("<i", head, 4)[0]:#x}' if len(head) == 8 else ''
    print(f'  file {name:<24} {length:>8} bytes  starts {head[:4]!r}{tag}')
    at += length
print('container consumed exactly' if at == len(data) else f'{len(data) - at} bytes left over')
