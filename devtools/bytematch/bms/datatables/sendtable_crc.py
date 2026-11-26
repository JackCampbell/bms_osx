#!/usr/bin/env python3
"""Recreate the i386 engine's SendTable CRC byte stream from an extraction."""

import argparse
import json
from pathlib import Path
import struct
import zlib


PROP_TYPES = ('DPT_Int', 'DPT_Float', 'DPT_Vector', 'DPT_VectorXY', 'DPT_String',
              'DPT_Array', 'DPT_DataTable')
SPROP_EXCLUDE = 1 << 6
SPROP_INSIDEARRAY = 1 << 8


def crc_inputs(game):
    tables = {table['name']: table for table in game['sendtables']}
    if len(tables) != len(game['sendtables']):
        raise ValueError('ambiguous SendTable name')
    if not game['serverclasses']:
        raise ValueError('the extraction has no ServerClass list')

    # SV_BuildSendTablesArray appends one root per ServerClass in link-list order.
    for server_class in game['serverclasses']:
        table = tables[server_class['table']]
        props = table['props']
        yield table['name'].encode('ascii')
        yield struct.pack('<i', table['nprops'])
        for i, prop in enumerate(props):
            kind = prop['type']
            flags = prop['flags']
            # CSendTablePrecalc::SetupFlatPropertyArray calls SetupArrayProps_R.
            if i + 1 < len(props) and props[i + 1]['type'] == 'DPT_Array':
                flags |= SPROP_INSIDEARRAY
            yield struct.pack('<i', PROP_TYPES.index(kind))
            yield prop['name'].encode('ascii')
            yield struct.pack('<I', flags)
            if kind == 'DPT_DataTable':
                yield prop['table'].encode('ascii')
            elif flags & SPROP_EXCLUDE:
                yield prop['exclude_dt'].encode('ascii')
            elif kind == 'DPT_Array':
                yield struct.pack('<i', prop['elements'])
            else:
                yield struct.pack('<ffi', prop['low'], prop['high'], prop['bits'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('extraction', nargs='+', type=Path)
    args = parser.parse_args()
    for path in args.extraction:
        data = b''.join(crc_inputs(json.loads(path.read_text())))
        print(f'{path}: {zlib.crc32(data):#010x} ({len(data)} CRC input bytes)')


if __name__ == '__main__':
    main()
