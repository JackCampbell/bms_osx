#!/usr/bin/env python3
"""Run the Linux game's registration function and log calls to CUserMessages::Register."""

import argparse
import json
from pathlib import Path

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

from elfemu import BASE, Module
from extract import s32


def extract_messages(path, symbols):
    module = Module(path)
    for line in symbols.read_text().splitlines() if symbols else ():
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        address, name, *_ = line.split()
        module.sym_by_name.setdefault(name, (BASE + int(address, 16), 0, 'STT_FUNC'))

    entry = module.sym_by_name['_Z20RegisterUserMessagesv'][0]
    register = module.sym_by_name['_ZN13CUserMessages8RegisterEPKci'][0]
    messages = []

    def record(uc, _address, _size, _context):
        stack = uc.reg_read(UC_X86_REG_ESP)
        name = module.cstr(module.r32(stack + 8))
        size = s32(module.r32(stack + 12))
        if not name or size < -1 or size > 255:
            raise ValueError(f'invalid user message at {stack:#x}: {name!r}, {size}')
        messages.append(dict(id=len(messages), name=name, size=size))
        # The constructor normally supplies a live CUserMessages object.
        # Record the arguments, then return to the caller without mutating that object.
        uc.reg_write(UC_X86_REG_ESP, stack + 4)
        uc.reg_write(UC_X86_REG_EIP, module.r32(stack))

    module.uc.hook_add(UC_HOOK_CODE, record, begin=register, end=register)
    _, error = module.call(entry)
    if error or not messages:
        raise RuntimeError(f'{path}: {error or "no registrations observed"}')
    return messages


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('module', type=Path)
    parser.add_argument('--symbols', type=Path, help='optional ADDR SYMBOL map for a stripped module')
    args = parser.parse_args()
    print(json.dumps(extract_messages(args.module, args.symbols), indent=1))


if __name__ == '__main__':
    main()
