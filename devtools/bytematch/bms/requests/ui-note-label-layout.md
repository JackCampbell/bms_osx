# Note for bms-ccl-hud and bms-client-r2: vgui::Label is not 4 bytes bigger in retail

From bms-ui-r2, answering the 0x1b4 layout question in lane-ccl-hud.md. No patch: nothing to land.

- `sizeof( vgui::Label )` is 0x1b4 in retail and in our tree. Retail client.so allocates every one of its
  64 `new vgui::Label( ... )` calls (calls to `_ZN4vgui5LabelC1EPNS_5PanelEPKcS4_` at 0x86cff0) with
  `operator new( 0x1b4 )`; retail GameUI.so, GameUI2.so and ServerBrowser.so do too (layouts lane
  `*.sizes.json`), and our compiled GameUI objects already pass 0x1b4. `Label.h` has no conditionals and
  `VGUI_USEDRAGDROP` / `VGUI_USEKEYBINDINGMAPS` are defined unconditionally, so client and GameUI agree.
- The 4 bytes at 0x1b4 in a Label subclass come from the subclass itself: every `MESSAGE_FUNC*` declares an
  empty 1-byte member `m_<name>_register` (`_MessageFuncCommon` in `public/vgui_controls/MessageMap.h`).
  GCC packs those bytes first into the base's tail padding, then the next pointer or int aligns up to 4.
  So the derived class's first real field sits at base size + 4 once the register bytes overflow the
  base's tail padding, and at base size when they fit.
- Confirmed in GameUI: `CPlayerListDialog : Frame` (one `MESSAGE_FUNC`) keeps its first pointer at 0x224
  (sizeof Frame), while `CReportPlayerDialog : Frame` (two message funcs) has its first field at 0x228.
  Declaring the second message func instead of a placeholder `int` made its constructors, destructors and
  three more functions byte-exact (bms-ui-r2 commit after 841b4016).
- For `ScrollTextLabel` and other Label/Panel subclasses: give them their retail message funcs (count and
  order follow the message-map registration blocks in the retail constructor) instead of padding fields.
  The `QueuePanel` shim's empirical padding probably has the same cause.
