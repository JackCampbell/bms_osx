#!/usr/bin/env python3
"""Decode a Qt 5 moc meta object (revision 7) from a retail ELF: class info, methods (signals,
slots, invokables) with return/argument types and names, properties, enums.

usage: qtmeta.py <module.so> <Class>
The class's staticMetaObject must be in .dynsym (BlackMesaUI is built with default visibility).
"""
import sys, struct
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

TYPES = {0: 'UnknownType', 1: 'bool', 2: 'int', 3: 'uint', 4: 'qlonglong', 5: 'qulonglong', 6: 'double',
         7: 'QChar', 8: 'QVariantMap', 9: 'QVariantList', 10: 'QString', 11: 'QStringList', 12: 'QByteArray',
         13: 'QBitArray', 14: 'QDate', 15: 'QTime', 16: 'QDateTime', 17: 'QUrl', 18: 'QLocale', 19: 'QRect',
         20: 'QRectF', 21: 'QSize', 22: 'QSizeF', 23: 'QLine', 24: 'QLineF', 25: 'QPoint', 26: 'QPointF',
         27: 'QRegExp', 28: 'QVariantHash', 29: 'QEasingCurve', 30: 'QUuid', 31: 'void*', 32: 'long',
         33: 'short', 34: 'char', 35: 'ulong', 36: 'ushort', 37: 'uchar', 38: 'float', 39: 'QObject*',
         40: 'signed char', 41: 'QVariant', 42: 'QModelIndex', 43: 'void', 44: 'QRegularExpression',
         45: 'QJsonValue', 46: 'QJsonObject', 47: 'QJsonArray', 48: 'QJsonDocument', 49: 'QByteArrayList',
         50: 'QPersistentModelIndex', 64: 'QFont', 65: 'QPixmap', 66: 'QBrush', 67: 'QColor', 68: 'QPalette',
         69: 'QIcon', 70: 'QImage', 71: 'QPolygon', 72: 'QRegion', 73: 'QBitmap', 74: 'QCursor',
         75: 'QKeySequence', 76: 'QPen', 77: 'QTextLength', 78: 'QTextFormat', 79: 'QMatrix', 80: 'QTransform',
         81: 'QMatrix4x4', 82: 'QVector2D', 83: 'QVector3D', 84: 'QVector4D', 85: 'QQuaternion',
         86: 'QPolygonF', 121: 'QSizePolicy'}
IS_UNRESOLVED = 0x80000000


def main():
    path, cls = sys.argv[1], sys.argv[2]
    f = open(path, 'rb')
    e = ELFFile(f)
    rel = {}
    for s in e.iter_sections():
        if isinstance(s, RelocationSection):
            symtab = e.get_section(s['sh_link'])
            for r in s.iter_relocations():
                if r['r_info_type'] == 8:   # R_386_RELATIVE
                    rel[r['r_offset']] = None
                elif r['r_info_type'] in (1, 6):
                    rel[r['r_offset']] = symtab.get_symbol(r['r_info_sym']).name

    def rd(addr, n):
        for s in e.iter_sections():
            if s['sh_addr'] <= addr < s['sh_addr'] + s['sh_size'] and s['sh_type'] != 'SHT_NOBITS':
                off = addr - s['sh_addr']
                return s.data()[off:off + n]
        raise KeyError(hex(addr))

    def u32(addr):
        return struct.unpack('<I', rd(addr, 4))[0]

    dyn = e.get_section_by_name('.dynsym')
    mangled = '_ZN%d%s16staticMetaObjectE' % (len(cls), cls)
    sym = [s for s in dyn.iter_symbols() if s.name == mangled][0]
    mo = sym['st_value']
    # QMetaObject::d { superdata, stringdata, data, static_metacall, relatedMetaObjects, extradata }
    superdata, stringdata, data = u32(mo), u32(mo + 4), u32(mo + 8)
    print('super:', rel.get(mo) or hex(superdata))

    def string(i):
        # QByteArrayData: ref(4) size(4) alloc:31|capacityReserved:1 (4) offset(4)
        base = stringdata + i * 16
        size = struct.unpack('<i', rd(base + 4, 4))[0]
        offset = struct.unpack('<i', rd(base + 12, 4))[0]
        return rd(base + offset, size).decode('latin-1')

    def tname(t):
        if t & IS_UNRESOLVED:
            return string(t & ~IS_UNRESOLVED)
        return TYPES.get(t, 'type%d' % t)

    d = [u32(data + 4 * i) for i in range(14)]
    rev, classname, ci_count, ci_idx, m_count, m_idx, p_count, p_idx, e_count, e_idx, c_count, c_idx, flags, sig_count = d
    print('class %s  rev %d  methods %d  props %d  enums %d  signals %d' % (string(classname), rev, m_count, p_count, e_count, sig_count))
    for i in range(ci_count):
        print('  classinfo', string(u32(data + 4 * (ci_idx + 2 * i))), string(u32(data + 4 * (ci_idx + 2 * i + 1))))
    kinds = {0: 'method', 1: 'signal', 2: 'slot', 3: 'ctor'}
    for i in range(m_count):
        name, argc, params, tag, mflags = [u32(data + 4 * (m_idx + 5 * i + k)) for k in range(5)]
        ret = tname(u32(data + 4 * params))
        types = [tname(u32(data + 4 * (params + 1 + a))) for a in range(argc)]
        names = [string(u32(data + 4 * (params + 1 + argc + a))) for a in range(argc)]
        kind = kinds[(mflags >> 2) & 3]
        access = {0: 'private', 1: 'protected', 2: 'public'}[mflags & 3]
        extra = ' cloned' if mflags & 0x20 else ''
        extra += ' scriptable' if mflags & 0x40 else ''
        print('  %-6s %-9s %s %s(%s)%s' % (kind, access, ret, string(name), ', '.join('%s %s' % tn for tn in zip(types, names)), extra))
    for i in range(p_count):
        name, t, pflags = [u32(data + 4 * (p_idx + 3 * i + k)) for k in range(3)]
        bits = []
        for b, n in ((1, 'READ'), (2, 'WRITE'), (4, 'RESETTABLE'), (0x100, 'DESIGNABLE?'), (0x4000, 'SCRIPTABLE'), (0x400, 'CONSTANT'), (0x800, 'FINAL'), (0x400000, 'NOTIFY')):
            if pflags & b:
                bits.append(n)
        print('  property %s %s  flags=%#x %s' % (tname(t), string(name), pflags, ' '.join(bits)))
    if p_count and flags & 0:
        pass
    # notify signal indices follow the property block when any property has NOTIFY
    if p_count:
        nb = p_idx + 3 * p_count
        print('  notify signals:', [u32(data + 4 * (nb + i)) for i in range(p_count)])
    for i in range(e_count):
        name, eflags, count, edata = [u32(data + 4 * (e_idx + 4 * i + k)) for k in range(4)]
        vals = ['%s=%d' % (string(u32(data + 4 * (edata + 2 * k))), struct.unpack('<i', struct.pack('<I', u32(data + 4 * (edata + 2 * k + 1))))[0]) for k in range(count)]
        print('  enum %s flags=%d: %s' % (string(name), eflags, ', '.join(vals)))


main()
