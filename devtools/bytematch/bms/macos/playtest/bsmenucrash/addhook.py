# Insert the TEST-ONLY UI hook (settingscrash/uihook.inc) into the lane worktree's BlackMesaUIInstance.cpp; buildhook.sh restores it.
p = '/Users/yashsingh/.t3/worktrees/source-engine/t3-9e398354-b60de5a757e77b46/blackmesaui/BlackMesaUIInstance.cpp'
s = open(p).read()
s = s.replace('#include "cocoa_gl_context.h"\n', '#include "cocoa_gl_context.h"\n#define BMS_UI_TESTHOOK 1\n#include "uihook.inc"\n', 1)
s = s.replace('bool BlackMesaUIInstance::requestImageData()\n{\n', 'bool BlackMesaUIInstance::requestImageData()\n{\n#ifdef BMS_UI_TESTHOOK\n\tif ( m_bInitialized )\n\t{\n\t\tUIHook_Start( this, m_pRootItem );\n\t\tUIHook_Poll( this, m_pRootItem );\n\t}\n#endif\n', 1)
assert s.count('UIHook_Poll( this') == 1 and s.count('uihook.inc') == 1
open(p, 'w').write(s)
