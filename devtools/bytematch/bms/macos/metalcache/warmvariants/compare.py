"""Compare each rebuilt Linux i386 object with integration 20's: every allocated section's bytes and
relocations (object_diff.sections, .eh_frame included), plus the defined function symbols."""
import importlib.util, sys
from pathlib import Path
from elftools.elf.elffile import ELFFile
src = Path(sys.argv[1]).read_text().replace(" and s.name != '.eh_frame'", "")
objdiff = type(sys)('object_diff'); objdiff.__file__ = sys.argv[1]
exec(compile(src, sys.argv[1], 'exec'), objdiff.__dict__)
work, ref = Path(sys.argv[2]), Path(sys.argv[3])
bad = total = 0
for actual in sorted(work.glob('*/*.o')):
    with actual.open('rb') as f:
        syms = ELFFile(f).get_section_by_name('.symtab')
        funcs = sum(s['st_info']['type'] == 'STT_FUNC' and s['st_shndx'] != 'SHN_UNDEF' for s in syms.iter_symbols())
    total += funcs
    a, b = objdiff.sections(actual), objdiff.sections(ref / actual.relative_to(work))
    diff = sorted(k for k in a.keys() | b.keys() if a.get(k) != b.get(k))
    bad += bool(diff)
    print(actual.relative_to(work), funcs, 'functions,', 'DIFFERENT: ' + ', '.join(map(str, diff)) if diff else 'allocated bytes and relocations match')
print('%d objects, %d defined functions, %d objects differ' % (len(list(work.glob('*/*.o'))), total, bad))
raise SystemExit(bool(bad))
