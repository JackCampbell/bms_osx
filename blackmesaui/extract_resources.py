#!/usr/bin/env python3
"""Stage the embedded GLSL resources from the owned retail BlackMesaUI.dll or BlackMesaUI.so."""

import argparse
import hashlib
from pathlib import Path
import struct
import xml.etree.ElementTree as ET
import zlib

# Both retail libraries embed the same uncompressed, length-prefixed Qt resources.
# The Windows build has no symbol table. Check each payload before writing it.
BLIT_SHADERS = {
    'Fragment': (609, 'bcf5a0ee04cb830cf799754a57d6a74b851e99dbd848445099228cf1ef2b7b23'),
    'Vertex': (198, '0300ebbf6a6f3b3f564c5b169cc64b68d25308df58d2ddd8f3a480c88a4812f6'),
}


def retail_shaders(binary):
    data = binary.read_bytes()
    shaders = {}
    for kind, (size, digest) in BLIT_SHADERS.items():
        marker = struct.pack('>I', size)
        pos = data.find(marker)
        while pos != -1:
            payload = data[pos + 4:pos + 4 + size]
            if hashlib.sha256(payload).hexdigest() == digest:
                shaders[f'GLSL/BlitFrameBuffer{kind}Shader.glsl'] = payload
                break
            pos = data.find(marker, pos + 1)
        else:
            raise ValueError(f'{binary}: missing or changed {kind} shader. Verify the game files in Steam.')
    return shaders


def stage_retail(binary, output):
    root = ET.Element('RCC')
    group = ET.SubElement(root, 'qresource', prefix='/')
    for name, payload in retail_shaders(binary).items():
        path = output / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(payload)
        ET.SubElement(group, 'file').text = name
    ET.ElementTree(root).write(output / 'BlackMesaUI.qrc', encoding='utf-8')


def resource_arrays(binary):
    from elftools.elf.elffile import ELFFile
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
    if binary.suffix.lower() == '.dll':
        return stage_retail(binary, output)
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
