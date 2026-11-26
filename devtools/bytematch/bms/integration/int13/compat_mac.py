"""Read the network registration data out of a running Darwin game under lldb.

    LLDB_BREAK=CServerPlugin::ServerActivate COMPAT_OUT=<file> \
    LLDB_AFTER="command script import <this file>" \
    lldb_run.sh <game-dir> <log> +map <map>

The stop is the point where the Linux probe (datatables/runtime_probe.h) runs,
and the output uses the same "COMPAT ..." lines, so the two files compare
directly with a text diff.
"""
import os

import lldb


def lookup(target, name, module):
    values = target.FindGlobalVariables(name, 16)
    for i in range(values.GetSize()):
        value = values.GetValueAtIndex(i)
        owner = value.GetAddress().GetModule().GetFileSpec().GetFilename()
        if owner == module:
            return value
    raise RuntimeError(f'{name} not found in {module}')


def member(value, *names):
    for name in names:
        value = value.GetChildMemberWithName(name)
        if not value.IsValid():
            raise RuntimeError(f'no member {name}')
    return value


def text(process, address, limit=256):
    error = lldb.SBError()
    result = process.ReadCStringFromMemory(address, limit, error)
    if not error.Success():
        raise RuntimeError(f'cannot read string at {address:#x}: {error}')
    return result


def elements(target, vector):
    """The elements of a CUtlVector."""
    count = member(vector, 'm_Size').GetValueAsSigned()
    base = member(vector, 'm_Memory', 'm_pMemory')
    kind = base.GetType().GetPointeeType()
    start = base.GetValueAsUnsigned()
    for i in range(count):
        address = lldb.SBAddress(start + i * kind.GetByteSize(), target)
        yield target.CreateValueFromAddress(f'element{i}', address, kind)


def evaluate(frame, expression):
    value = frame.EvaluateExpression(expression)
    if not value.GetError().Success():
        raise RuntimeError(f'{expression}: {value.GetError()}')
    return value


def probe(debugger, out):
    target = debugger.GetSelectedTarget()
    process = target.GetProcess()
    frame = process.GetSelectedThread().GetSelectedFrame()

    crc = evaluate(frame, '(unsigned int)SendTable_GetCRC()').GetValueAsUnsigned()
    print(f'COMPAT crc {crc:08x}', file=out)

    manager = lookup(target, 's_GameEventManager', 'engine.dylib')
    for i, event in enumerate(elements(target, member(manager, 'm_GameEvents'))):
        error = lldb.SBError()
        name_address = member(event, 'name').GetLoadAddress()
        name = process.ReadCStringFromMemory(name_address, 33, error)[:32]
        print('COMPAT event %d %d %d %d %s' % (i, member(event, 'eventid').GetValueAsSigned(),
              member(event, 'local').GetValueAsUnsigned(), member(event, 'reliable').GetValueAsUnsigned(), name),
              file=out)

    container = lookup(target, 'networkStringTableContainerServer', 'engine.dylib').Dereference()
    for pointer in elements(target, member(container, 'm_Tables')):
        table = pointer.Dereference()
        print('COMPAT stringtable %d %d %d %s' % (
            member(table, 'm_id').GetValueAsSigned(), member(table, 'm_nMaxEntries').GetValueAsSigned(),
            member(table, 'm_nEntryBits').GetValueAsSigned(),
            text(process, member(table, 'm_pszTableName').GetValueAsUnsigned())), file=out)

    node = lookup(target, 'g_pServerClassHead', 'server.dylib')
    count = 0
    while node.GetValueAsUnsigned():
        server_class = node.Dereference()
        count += 1
        if count > 2048:
            raise RuntimeError('server class list does not end')
        print('COMPAT serverclass %d %s' % (member(server_class, 'm_ClassID').GetValueAsSigned(),
              text(process, member(server_class, 'm_pNetworkName').GetValueAsUnsigned())), file=out)
        node = member(server_class, 'm_pNext')

    messages = lookup(target, 'usermessages', 'server.dylib').GetValueAsUnsigned()
    table = f'((CUserMessages*){messages:#x})'
    for i in range(256):
        if not evaluate(frame, f'(int){table}->IsValidIndex({i})').GetValueAsUnsigned():
            break
        size = evaluate(frame, f'(int){table}->GetUserMessageSize({i})').GetValueAsSigned()
        name = evaluate(frame, f'(const char*){table}->GetUserMessageName({i})')
        print('COMPAT message %d %d %s' % (i, size, text(process, name.GetValueAsUnsigned())), file=out)
    print('COMPAT complete', file=out)


def __lldb_init_module(debugger, internal_dict):
    path = os.environ['COMPAT_OUT']
    with open(path, 'w') as out:
        probe(debugger, out)
    print(f'compat data written to {path}')
