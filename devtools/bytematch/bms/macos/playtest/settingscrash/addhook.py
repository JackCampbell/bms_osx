# Insert the test hook (uihook.inc) into the worktree's BlackMesaUIInstance.cpp (test builds only; buildhook.sh restores it).
p = '/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-r13-settingscrash/blackmesaui/BlackMesaUIInstance.cpp'
s = open(p).read()
s = s.replace('#include "cocoa_gl_context.h"\n', '#include "cocoa_gl_context.h"\n#define BMS_UI_TESTHOOK 1\n#include "uihook.inc"\n', 1)
s = s.replace('bool BlackMesaUIInstance::requestImageData()\n{\n', 'bool BlackMesaUIInstance::requestImageData()\n{\n#ifdef BMS_UI_TESTHOOK\n\tif ( m_bInitialized )\n\t{\n\t\tUIHook_Start( this, m_pRootItem );\n\t\tUIHook_Poll( this, m_pRootItem );\n\t}\n#endif\n', 1)
assert s.count('UIHook_Poll( this') == 1 and s.count('uihook.inc') == 1
open(p, 'w').write(s)
