#!/usr/bin/env python3
"""Stage the embedded GLSL resources from the owned retail BlackMesaUI.so."""

import argparse
from pathlib import Path
import struct
import xml.etree.ElementTree as ET
import zlib

from elftools.elf.elffile import ELFFile


def resource_arrays(binary):
    with binary.open('rb') as stream:
        elf = ELFFile(stream)
        symtab = elf.get_section_by_name('.symtab')
        arrays = []
        for key in ('struct', 'name', 'data'):
            name = 'qt_resource_' + key
            symbol, = symtab.get_symbol_by_name('_ZL%d%s' % (len(name), name))
            section = elf.get_section(symbol['st_shndx'])
            offset = symbol['st_value'] - section['sh_addr']
            arrays.append(section.data()[offset:offset + symbol['st_size']])
        return arrays


def stage(binary, output):
    tree, names, contents = resource_arrays(binary)
    document = ET.Element('RCC')
    resource = ET.SubElement(document, 'qresource', prefix='/')

    def extract(index, parent):
        node = index * 22  # Qt 5.9 resource format version 2
        name_offset, flags, count, start = struct.unpack_from('>IHII', tree, node)
        if index:
            length, = struct.unpack_from('>H', names, name_offset)
            name_offset += 6  # length and Qt name hash
            name = names[name_offset:name_offset + 2 * length].decode('utf-16-be')
            if not name or name in ('.', '..') or '/' in name or '\\' in name:
                raise ValueError('invalid resource component: %r' % name)
            parent = parent / name
        if flags & 2:  # Directory
            for child in range(start, start + count):
                extract(child, parent)
            return
        size, = struct.unpack_from('>I', contents, start)
        data = contents[start + 4:start + 4 + size]
        if flags & 1:  # qCompress adds a 32-bit uncompressed length
            data = zlib.decompress(data[4:])
        path = output / parent
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        ET.SubElement(resource, 'file').text = parent.as_posix()

    extract(0, Path())
    ET.ElementTree(document).write(output / 'BlackMesaUI.qrc', encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('retail', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    stage(args.retail, args.output)
