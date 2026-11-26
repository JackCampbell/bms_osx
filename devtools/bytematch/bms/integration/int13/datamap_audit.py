"""List saved datamap fields whose width differs from what the save code assumes.

    LLDB_BREAK=CServerPlugin::ServerActivate AUDIT_OUT=<file> \
    LLDB_AFTER="command script import <this file>" \
    lldb_run.sh <game-dir> <log> +map <map>

Save and restore size a field as fieldSize * gSizes[fieldType] (datamap.h's
DECLARE_FIELD_SIZE).  A saved field whose member is another width reads or
clears its neighbours, or loses data.  This walks every m_DataMap in the loaded
game modules and reports those fields.
"""
import os
import struct

import lldb

MODULES = ('server.dylib', 'client.dylib', 'engine.dylib', 'vphysics.dylib')
# fieldtype_t order and datamap.h sizes on a 64-bit target; None: sized by other means.
SIZES = [None, 4, 8, 12, 16, 4, 1, 2, 1, 4, None, None, 8, 4, 8, 12, 4, 4, 8, 8, 4, None,
         64, 64, 48, 8, 4, 4, 8, 16]
NAMES = ('VOID FLOAT STRING VECTOR QUATERNION INTEGER BOOLEAN SHORT CHARACTER COLOR32 EMBEDDED '
         'CUSTOM CLASSPTR EHANDLE EDICT POSITION_VECTOR TIME TICK MODELNAME SOUNDNAME INPUT FUNCTION '
         'VMATRIX VMATRIX_WORLDSPACE MATRIX3X4_WORLDSPACE INTERVAL MODELINDEX MATERIALINDEX '
         'VECTOR2D VECTOR4D').split()
FTYPEDESC_SAVE = 0x0002


def offsets(target, name, members):
    kind = target.FindFirstType(name)
    found = {}
    for i in range(kind.GetNumberOfFields()):
        field = kind.GetFieldAtIndex(i)
        found[field.GetName()] = field.GetOffsetInBytes()
    return kind.GetByteSize(), [found[m] for m in members]


def audit(debugger, out):
    target = debugger.GetSelectedTarget()
    process = target.GetProcess()
    error = lldb.SBError()

    def read(address, size):
        data = process.ReadMemory(address, size, error)
        if not error.Success():
            raise RuntimeError(f'cannot read {address:#x}: {error}')
        return data

    def integer(data, offset, code='i'):
        return struct.unpack_from('<' + code, data, offset)[0]

    map_size, map_at = offsets(target, 'datamap_t', ('dataDesc', 'dataNumFields', 'dataClassName'))
    desc_size, desc_at = offsets(target, 'typedescription_t',
                                 ('fieldType', 'fieldName', 'fieldSize', 'flags', 'fieldSizeInBytes'))
    maps = fields = bad = 0
    for module_name in MODULES:
        for module in target.module_iter():
            if module.GetFileSpec().GetFilename() != module_name:
                continue
            for symbol in module:
                if not (symbol.GetName() or '').endswith('::m_DataMap'):
                    continue
                address = symbol.GetStartAddress().GetLoadAddress(target)
                if address == lldb.LLDB_INVALID_ADDRESS:
                    continue
                header = read(address, map_size)
                base = integer(header, map_at[0], 'Q')
                count = integer(header, map_at[1])
                if not base or not 0 < count < 4096:
                    continue
                maps += 1
                table = read(base, count * desc_size)
                for i in range(count):
                    row = table[i * desc_size:(i + 1) * desc_size]
                    kind, size, flags, width = (integer(row, desc_at[0]), integer(row, desc_at[2], 'H'),
                                                integer(row, desc_at[3], 'h'), integer(row, desc_at[4]))
                    if not flags & FTYPEDESC_SAVE or not 0 <= kind < len(SIZES) or SIZES[kind] is None:
                        continue
                    fields += 1
                    if width != size * SIZES[kind]:
                        bad += 1
                        name = process.ReadCStringFromMemory(integer(row, desc_at[1], 'Q'), 128, error)
                        print(f'{module_name} {symbol.GetName()[:-len("::m_DataMap")]}::{name} '
                              f'FIELD_{NAMES[kind]} x{size}: member {width} bytes, save code {size * SIZES[kind]}',
                              file=out)
    print(f'{maps} datamaps, {fields} saved fields of fixed width, {bad} mismatches', file=out)


def __lldb_init_module(debugger, internal_dict):
    path = os.environ['AUDIT_OUT']
    with open(path, 'w') as out:
        audit(debugger, out)
    print(f'audit written to {path}')
