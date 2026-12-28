# vgui2

Interfaces provided by `vgui2.dll` on Windows and `vgui2.so` on Linux. [Back to the index](README.md).

## IInput

- **Version name:** `VGUI_Input005`
- **Declared in:** [public/vgui/IInput.h](../../public/vgui/IInput.h#L46)
- **Provided by:** `CInputSystem` in [vgui2/src/InputWin32.cpp](../../vgui2/src/InputWin32.cpp#L322)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void SetMouseFocus(VPANEL newMouseFocus)` |  |
| 3 | 2 | `void SetMouseCapture(VPANEL panel)` |  |
| 4 | 3 | `void GetKeyCodeText(KeyCode code, OUT_Z_BYTECAP(buflen) char *buf, int buflen)` | returns the string name of a scan code |
| 5 | 4 | `VPANEL GetFocus()` | focus |
| 6 | 5 | `VPANEL GetCalculatedFocus()` | to handle cases where the focus changes inside a frame. |
| 7 | 6 | `VPANEL GetMouseOver()` | returns the panel the mouse is currently over, ignoring mouse capture |
| 8 | 7 | `void SetCursorPos(int x, int y)` | mouse state |
| 9 | 8 | `void GetCursorPos(int &x, int &y)` |  |
| 10 | 9 | `bool WasMousePressed(MouseCode code)` |  |
| 11 | 10 | `bool WasMouseDoublePressed(MouseCode code)` |  |
| 12 | 11 | `bool IsMouseDown(MouseCode code)` |  |
| 13 | 12 | `void SetCursorOveride(HCursor cursor)` | cursor override |
| 14 | 13 | `HCursor GetCursorOveride()` |  |
| 15 | 14 | `bool WasMouseReleased(MouseCode code)` | key state |
| 16 | 15 | `bool WasKeyPressed(KeyCode code)` |  |
| 17 | 16 | `bool IsKeyDown(KeyCode code)` |  |
| 18 | 17 | `bool WasKeyTyped(KeyCode code)` |  |
| 19 | 18 | `bool WasKeyReleased(KeyCode code)` |  |
| 20 | 19 | `VPANEL GetAppModalSurface()` |  |
| 21 | 20 | `void SetAppModalSurface(VPANEL panel)` | set the modal dialog panel. all events will go only to this panel and its children. |
| 22 | 21 | `void ReleaseAppModalSurface()` | release the modal dialog panel do this when your modal dialog finishes. |
| 23 | 22 | `void GetCursorPosition( int &x, int &y )` |  |
| 24 | 23 | `void SetIMEWindow( void *hwnd )` |  |
| 25 | 24 | `void *GetIMEWindow()` |  |
| 26 | 25 | `void OnChangeIME( bool forward )` |  |
| 27 | 26 | `int GetCurrentIMEHandle()` |  |
| 28 | 27 | `int GetEnglishIMEHandle()` |  |
| 29 | 28 | `void GetIMELanguageName( OUT_Z_BYTECAP(unicodeBufferSizeInBytes) wchar_t *buf, int unicodeBufferSizeInBytes )` | Returns the Language Bar label (Chinese, Korean, Japanese, Russion, Thai, etc.) |
| 30 | 29 | `void GetIMELanguageShortCode( OUT_Z_BYTECAP(unicodeBufferSizeInBytes) wchar_t *buf, int unicodeBufferSizeInBytes )` | Returns the short code for the language (EN, CH, KO, JP, RU, TH, etc. ). |
| 31 | 30 | `int GetIMELanguageList( LanguageItem *dest, int destcount )` | Call with NULL dest to get item count |
| 32 | 31 | `int GetIMEConversionModes( ConversionModeItem *dest, int destcount )` |  |
| 33 | 32 | `int GetIMESentenceModes( SentenceModeItem *dest, int destcount )` |  |
| 34 | 33 | `void OnChangeIMEByHandle( int handleValue )` |  |
| 35 | 34 | `void OnChangeIMEConversionModeByHandle( int handleValue )` |  |
| 36 | 35 | `void OnChangeIMESentenceModeByHandle( int handleValue )` |  |
| 37 | 36 | `void OnInputLanguageChanged()` |  |
| 38 | 37 | `void OnIMEStartComposition()` |  |
| 39 | 38 | `void OnIMEComposition( int flags )` |  |
| 40 | 39 | `void OnIMEEndComposition()` |  |
| 41 | 40 | `void OnIMEShowCandidates()` |  |
| 42 | 41 | `void OnIMEChangeCandidates()` |  |
| 43 | 42 | `void OnIMECloseCandidates()` |  |
| 44 | 43 | `void OnIMERecomputeModes()` |  |
| 45 | 44 | `int GetCandidateListCount()` |  |
| 46 | 45 | `void GetCandidate( int num, OUT_Z_BYTECAP(destSizeBytes) wchar_t *dest, int destSizeBytes )` |  |
| 47 | 46 | `int GetCandidateListSelectedItem()` |  |
| 48 | 47 | `int GetCandidateListPageSize()` |  |
| 49 | 48 | `int GetCandidateListPageStart()` |  |
| 50 | 49 | `void SetCandidateWindowPos( int x, int y )` | NOTE: We render our own candidate lists most of the time... |
| 51 | 50 | `bool GetShouldInvertCompositionString()` |  |
| 52 | 51 | `bool CandidateListStartsAtOne()` |  |
| 53 | 52 | `void SetCandidateListPageStart( int start )` |  |
| 54 | 53 | `void SetMouseCaptureEx(VPANEL panel, MouseCode captureStartMouseCode )` | Passes in a keycode which allows hitting other mouse buttons w/o cancelling capture mode |
| 55 | 54 | `void RegisterKeyCodeUnhandledListener( VPANEL panel )` | Because OnKeyCodeTyped uses CallParentFunction and is therefore message based, there's no way to know if handler actually swallowed the specified keycode. To get around this, I set a global before calling the kb focus OnKeyCodeTyped function and if we ever get to a Panel::OnKeyCodeTypes we know that nobody handled the message and in that case we can post a message to any "unhandled keycode" listeners This will generate an MESSAGE_FUNC_INT( "KeyCodeUnhandled" "code" code ) message to each such listener |
| 56 | 55 | `void UnregisterKeyCodeUnhandledListener( VPANEL panel )` |  |
| 57 | 56 | `void OnKeyCodeUnhandled( int keyCode )` | Posts unhandled message to all interested panels |
| 58 | 57 | `void SetModalSubTree( VPANEL subTree, VPANEL unhandledMouseClickListener, bool restrictMessagesToSubTree = true )` | Assumes subTree is a child panel of the root panel for the vgui contect if restrictMessagesToSubTree is true, then mouse and kb messages are only routed to the subTree and it's children and mouse/kb focus can only be on one of the subTree children, if a mouse click occurs outside of the subtree, and "UnhandledMouseClick" message is sent to unhandledMouseClickListener panel if it's set if restrictMessagesToSubTree is false, then mouse and kb messages are routed as normal except that they are not routed down into the subtree however, if a mouse click occurs outside of the subtree, and "UnhandleMouseClick" message is sent to unhandledMouseClickListener panel if it's set |
| 59 | 58 | `void ReleaseModalSubTree()` |  |
| 60 | 59 | `VPANEL GetModalSubTree()` |  |
| 61 | 60 | `void SetModalSubTreeReceiveMessages( bool state )` | These toggle whether the modal subtree is exclusively receiving messages or conversely whether it's being excluded from receiving messages Sends a "ModalSubTree", state message |
| 62 | 61 | `bool ShouldModalSubTreeReceiveMessages() const` |  |
| 63 | 62 | `VPANEL GetMouseCapture()` |  |

## IInputInternal

- **Version name:** `VGUI_InputInternal001`
- **Declared in:** [public/vgui/IInputInternal.h](../../public/vgui/IInputInternal.h#L30)
- **Provided by:** `CInputSystem` in [vgui2/src/InputWin32.cpp](../../vgui2/src/InputWin32.cpp#L323)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void SetMouseFocus(VPANEL newMouseFocus)` | From `IInput`. |
| 3 | 2 | `void SetMouseCapture(VPANEL panel)` | From `IInput`. |
| 4 | 3 | `void GetKeyCodeText(KeyCode code, OUT_Z_BYTECAP(buflen) char *buf, int buflen)` | From `IInput`. returns the string name of a scan code |
| 5 | 4 | `VPANEL GetFocus()` | From `IInput`. focus |
| 6 | 5 | `VPANEL GetCalculatedFocus()` | From `IInput`. to handle cases where the focus changes inside a frame. |
| 7 | 6 | `VPANEL GetMouseOver()` | From `IInput`. returns the panel the mouse is currently over, ignoring mouse capture |
| 8 | 7 | `void SetCursorPos(int x, int y)` | From `IInput`. mouse state |
| 9 | 8 | `void GetCursorPos(int &x, int &y)` | From `IInput`. |
| 10 | 9 | `bool WasMousePressed(MouseCode code)` | From `IInput`. |
| 11 | 10 | `bool WasMouseDoublePressed(MouseCode code)` | From `IInput`. |
| 12 | 11 | `bool IsMouseDown(MouseCode code)` | From `IInput`. |
| 13 | 12 | `void SetCursorOveride(HCursor cursor)` | From `IInput`. cursor override |
| 14 | 13 | `HCursor GetCursorOveride()` | From `IInput`. |
| 15 | 14 | `bool WasMouseReleased(MouseCode code)` | From `IInput`. key state |
| 16 | 15 | `bool WasKeyPressed(KeyCode code)` | From `IInput`. |
| 17 | 16 | `bool IsKeyDown(KeyCode code)` | From `IInput`. |
| 18 | 17 | `bool WasKeyTyped(KeyCode code)` | From `IInput`. |
| 19 | 18 | `bool WasKeyReleased(KeyCode code)` | From `IInput`. |
| 20 | 19 | `VPANEL GetAppModalSurface()` | From `IInput`. |
| 21 | 20 | `void SetAppModalSurface(VPANEL panel)` | From `IInput`. set the modal dialog panel. all events will go only to this panel and its children. |
| 22 | 21 | `void ReleaseAppModalSurface()` | From `IInput`. release the modal dialog panel do this when your modal dialog finishes. |
| 23 | 22 | `void GetCursorPosition( int &x, int &y )` | From `IInput`. |
| 24 | 23 | `void SetIMEWindow( void *hwnd )` | From `IInput`. |
| 25 | 24 | `void *GetIMEWindow()` | From `IInput`. |
| 26 | 25 | `void OnChangeIME( bool forward )` | From `IInput`. |
| 27 | 26 | `int GetCurrentIMEHandle()` | From `IInput`. |
| 28 | 27 | `int GetEnglishIMEHandle()` | From `IInput`. |
| 29 | 28 | `void GetIMELanguageName( OUT_Z_BYTECAP(unicodeBufferSizeInBytes) wchar_t *buf, int unicodeBufferSizeInBytes )` | From `IInput`. Returns the Language Bar label (Chinese, Korean, Japanese, Russion, Thai, etc.) |
| 30 | 29 | `void GetIMELanguageShortCode( OUT_Z_BYTECAP(unicodeBufferSizeInBytes) wchar_t *buf, int unicodeBufferSizeInBytes )` | From `IInput`. Returns the short code for the language (EN, CH, KO, JP, RU, TH, etc. ). |
| 31 | 30 | `int GetIMELanguageList( LanguageItem *dest, int destcount )` | From `IInput`. Call with NULL dest to get item count |
| 32 | 31 | `int GetIMEConversionModes( ConversionModeItem *dest, int destcount )` | From `IInput`. |
| 33 | 32 | `int GetIMESentenceModes( SentenceModeItem *dest, int destcount )` | From `IInput`. |
| 34 | 33 | `void OnChangeIMEByHandle( int handleValue )` | From `IInput`. |
| 35 | 34 | `void OnChangeIMEConversionModeByHandle( int handleValue )` | From `IInput`. |
| 36 | 35 | `void OnChangeIMESentenceModeByHandle( int handleValue )` | From `IInput`. |
| 37 | 36 | `void OnInputLanguageChanged()` | From `IInput`. |
| 38 | 37 | `void OnIMEStartComposition()` | From `IInput`. |
| 39 | 38 | `void OnIMEComposition( int flags )` | From `IInput`. |
| 40 | 39 | `void OnIMEEndComposition()` | From `IInput`. |
| 41 | 40 | `void OnIMEShowCandidates()` | From `IInput`. |
| 42 | 41 | `void OnIMEChangeCandidates()` | From `IInput`. |
| 43 | 42 | `void OnIMECloseCandidates()` | From `IInput`. |
| 44 | 43 | `void OnIMERecomputeModes()` | From `IInput`. |
| 45 | 44 | `int GetCandidateListCount()` | From `IInput`. |
| 46 | 45 | `void GetCandidate( int num, OUT_Z_BYTECAP(destSizeBytes) wchar_t *dest, int destSizeBytes )` | From `IInput`. |
| 47 | 46 | `int GetCandidateListSelectedItem()` | From `IInput`. |
| 48 | 47 | `int GetCandidateListPageSize()` | From `IInput`. |
| 49 | 48 | `int GetCandidateListPageStart()` | From `IInput`. |
| 50 | 49 | `void SetCandidateWindowPos( int x, int y )` | From `IInput`. NOTE: We render our own candidate lists most of the time... |
| 51 | 50 | `bool GetShouldInvertCompositionString()` | From `IInput`. |
| 52 | 51 | `bool CandidateListStartsAtOne()` | From `IInput`. |
| 53 | 52 | `void SetCandidateListPageStart( int start )` | From `IInput`. |
| 54 | 53 | `void SetMouseCaptureEx(VPANEL panel, MouseCode captureStartMouseCode )` | From `IInput`. Passes in a keycode which allows hitting other mouse buttons w/o cancelling capture mode |
| 55 | 54 | `void RegisterKeyCodeUnhandledListener( VPANEL panel )` | From `IInput`. Because OnKeyCodeTyped uses CallParentFunction and is therefore message based, there's no way to know if handler actually swallowed the specified keycode. To get around this, I set a global before calling the kb focus OnKeyCodeTyped function and if we ever get to a Panel::OnKeyCodeTypes we know that nobody handled the message and in that case we can post a message to any "unhandled keycode" listeners This will generate an MESSAGE_FUNC_INT( "KeyCodeUnhandled" "code" code ) message to each such listener |
| 56 | 55 | `void UnregisterKeyCodeUnhandledListener( VPANEL panel )` | From `IInput`. |
| 57 | 56 | `void OnKeyCodeUnhandled( int keyCode )` | From `IInput`. Posts unhandled message to all interested panels |
| 58 | 57 | `void SetModalSubTree( VPANEL subTree, VPANEL unhandledMouseClickListener, bool restrictMessagesToSubTree = true )` | From `IInput`. Assumes subTree is a child panel of the root panel for the vgui contect if restrictMessagesToSubTree is true, then mouse and kb messages are only routed to the subTree and it's children and mouse/kb focus can only be on one of the subTree children, if a mouse click occurs outside of the subtree, and "UnhandledMouseClick" message is sent to unhandledMouseClickListener panel if it's set if restrictMessagesToSubTree is false, then mouse and kb messages are routed as normal except that they are not routed down into the subtree however, if a mouse click occurs outside of the subtree, and "UnhandleMouseClick" message is sent to unhandledMouseClickListener panel if it's set |
| 59 | 58 | `void ReleaseModalSubTree()` | From `IInput`. |
| 60 | 59 | `VPANEL GetModalSubTree()` | From `IInput`. |
| 61 | 60 | `void SetModalSubTreeReceiveMessages( bool state )` | From `IInput`. These toggle whether the modal subtree is exclusively receiving messages or conversely whether it's being excluded from receiving messages Sends a "ModalSubTree", state message |
| 62 | 61 | `bool ShouldModalSubTreeReceiveMessages() const` | From `IInput`. |
| 63 | 62 | `VPANEL GetMouseCapture()` | From `IInput`. |
| 64 | 63 | `void RunFrame()` |  |
| 65 | 64 | `void UpdateMouseFocus(int x, int y)` |  |
| 66 | 65 | `void PanelDeleted(VPANEL panel)` | called when a panel becomes invalid |
| 67 | 66 | `bool InternalCursorMoved(int x,int y)` | expects input in surface space |
| 68 | 67 | `bool InternalMousePressed(MouseCode code)` |  |
| 69 | 68 | `bool InternalMouseDoublePressed(MouseCode code)` |  |
| 70 | 69 | `bool InternalMouseReleased(MouseCode code)` |  |
| 71 | 70 | `bool InternalMouseWheeled(int delta)` |  |
| 72 | 71 | `bool InternalKeyCodePressed(KeyCode code)` |  |
| 73 | 72 | `void InternalKeyCodeTyped(KeyCode code)` |  |
| 74 | 73 | `void InternalKeyTyped(wchar_t unichar)` |  |
| 75 | 74 | `bool InternalKeyCodeReleased(KeyCode code)` |  |
| 76 | 75 | `HInputContext CreateInputContext()` | Creates/ destroys "input" contexts, which contains information about which controls have mouse + key focus, for example. |
| 77 | 76 | `void DestroyInputContext( HInputContext context )` |  |
| 78 | 77 | `void AssociatePanelWithInputContext( HInputContext context, VPANEL pRoot )` | Associates a particular panel with an input context Associating NULL is valid; it disconnects the panel from the context |
| 79 | 78 | `void ActivateInputContext( HInputContext context )` | Activates a particular input context, use DEFAULT_INPUT_CONTEXT to get the one normally used by VGUI |
| 80 | 79 | `void PostCursorMessage()` | This method is called to post a cursor message to the current input context |
| 81 | 80 | `void UpdateCursorPosInternal( int x, int y )` | Cursor position; this is the current position read from the input queue. We need to set it because client code may read this during Mouse Pressed events, etc. |
| 82 | 81 | `void HandleExplicitSetCursor( )` | Called to handle explicit calls to CursorSetPos after input processing is complete |
| 83 | 82 | `void SetKeyCodeState( KeyCode code, bool bPressed )` | Updates the internal key/mouse state associated with the current input context without sending messages |
| 84 | 83 | `void SetMouseCodeState( MouseCode code, MouseCodeState_t state )` |  |
| 85 | 84 | `void UpdateButtonState( const InputEvent_t &event )` |  |

## ILocalize

Handles localization of text looks up string names and returns the localized unicode text

- **Version name:** `Localize_001`
- **Declared in:** [public/tier1/ilocalize.h](../../public/tier1/ilocalize.h#L35)
- **Provided by:** `CLocalizedStringTable` in [vgui2/src/LocalizedStringTable.cpp](../../vgui2/src/LocalizedStringTable.cpp#L180)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool AddFile( const char *fileName, const char *pPathID = NULL, bool bIncludeFallbackSearchPaths = false )` |  |
| 1 | 1 | `void RemoveAll()` | Remove all strings from the table |
| 2 | 2 | `wchar_t *Find(char const *tokenName)` | Finds the localized text for tokenName |
| 3 | 3 | `StringIndex_t FindIndex(const char *tokenName)` | finds the index of a token by token name, INVALID_STRING_INDEX if not found |
| 4 | 4 | `const char *GetNameByIndex(StringIndex_t index)` | gets the values by the string index |
| 5 | 5 | `wchar_t *GetValueByIndex(StringIndex_t index)` |  |
| 6 | 6 | `StringIndex_t GetFirstStringIndex()` | iteration functions |
| 7 | 7 | `StringIndex_t GetNextStringIndex(StringIndex_t index)` | returns the next index, or INVALID_STRING_INDEX if no more strings available |
| 8 | 8 | `void AddString( const char *tokenName, wchar_t *unicodeString, const char *fileName )` | adds a single name/unicode string pair to the table |
| 9 | 9 | `void SetValueByIndex(StringIndex_t index, wchar_t *newValue)` | changes the value of a string |
| 10 | 10 | `bool SaveToFile( const char *fileName )` | saves the entire contents of the token tree to the file |
| 11 | 11 | `int GetLocalizationFileCount()` | iterates the filenames |
| 12 | 12 | `const char *GetLocalizationFileName(int index)` |  |
| 13 | 13 | `const char *GetFileNameByIndex(StringIndex_t index)` | returns the name of the file the specified localized string is stored in |
| 14 | 14 | `void ReloadLocalizationFiles( )` | for development only, reloads localization files |
| 15 | 15 | `const char *FindAsUTF8( const char *pchTokenName )` |  |
| 16 | 17 | `void ConstructString(OUT_Z_BYTECAP(unicodeBufferSizeInBytes) wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, const char *tokenName, KeyValues *localizationVariables)` | need to replace the existing ConstructString with this |
| 17 | 16 | `void ConstructString(OUT_Z_BYTECAP(unicodeBufferSizeInBytes) wchar_t *unicodeOutput, int unicodeBufferSizeInBytes, StringIndex_t unlocalizedTextSymbol, KeyValues *localizationVariables)` |  |

## IPanel

interface from Client panels -> vgui panels

- **Version name:** `VGUI_Panel009`
- **Declared in:** [public/vgui/IPanel.h](../../public/vgui/IPanel.h#L37)
- **Provided by:** `VPanelWrapper` in [vgui2/src/VPanelWrapper.cpp](../../vgui2/src/VPanelWrapper.cpp#L366)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void Init(VPANEL vguiPanel, IClientPanel *panel)` |  |
| 3 | 2 | `void SetPos(VPANEL vguiPanel, int x, int y)` | methods |
| 4 | 3 | `void GetPos(VPANEL vguiPanel, int &x, int &y)` |  |
| 5 | 4 | `void SetSize(VPANEL vguiPanel, int wide,int tall)` |  |
| 6 | 5 | `void GetSize(VPANEL vguiPanel, int &wide, int &tall)` |  |
| 7 | 6 | `void SetMinimumSize(VPANEL vguiPanel, int wide, int tall)` |  |
| 8 | 7 | `void GetMinimumSize(VPANEL vguiPanel, int &wide, int &tall)` |  |
| 9 | 8 | `void SetZPos(VPANEL vguiPanel, int z)` |  |
| 10 | 9 | `int GetZPos(VPANEL vguiPanel)` |  |
| 11 | 10 | `void GetAbsPos(VPANEL vguiPanel, int &x, int &y)` |  |
| 12 | 11 | `void GetClipRect(VPANEL vguiPanel, int &x0, int &y0, int &x1, int &y1)` |  |
| 13 | 12 | `void SetInset(VPANEL vguiPanel, int left, int top, int right, int bottom)` |  |
| 14 | 13 | `void GetInset(VPANEL vguiPanel, int &left, int &top, int &right, int &bottom)` |  |
| 15 | 14 | `void SetVisible(VPANEL vguiPanel, bool state)` |  |
| 16 | 15 | `bool IsVisible(VPANEL vguiPanel)` |  |
| 17 | 16 | `void SetParent(VPANEL vguiPanel, VPANEL newParent)` |  |
| 18 | 17 | `int GetChildCount(VPANEL vguiPanel)` |  |
| 19 | 18 | `VPANEL GetChild(VPANEL vguiPanel, int index)` |  |
| 20 | 19 | `CUtlVector< VPANEL > &GetChildren( VPANEL vguiPanel )` |  |
| 21 | 20 | `VPANEL GetParent(VPANEL vguiPanel)` |  |
| 22 | 21 | `void MoveToFront(VPANEL vguiPanel)` |  |
| 23 | 22 | `void MoveToBack(VPANEL vguiPanel)` |  |
| 24 | 23 | `bool HasParent(VPANEL vguiPanel, VPANEL potentialParent)` |  |
| 25 | 24 | `bool IsPopup(VPANEL vguiPanel)` |  |
| 26 | 25 | `void SetPopup(VPANEL vguiPanel, bool state)` |  |
| 27 | 26 | `bool IsFullyVisible( VPANEL vguiPanel )` |  |
| 28 | 27 | `HScheme GetScheme(VPANEL vguiPanel)` | gets the scheme this panel uses |
| 29 | 28 | `bool IsProportional(VPANEL vguiPanel)` | gets whether or not this panel should scale with screen resolution |
| 30 | 29 | `int GetProportionalMode(VPANEL vguiPanel)` | **Added for Black Mesa.** |
| 31 | 30 | `bool IsAutoDeleteSet(VPANEL vguiPanel)` | returns true if auto-deletion flag is set |
| 32 | 31 | `void DeletePanel(VPANEL vguiPanel)` | deletes the Panel * associated with the vpanel |
| 33 | 32 | `void SetKeyBoardInputEnabled(VPANEL vguiPanel, bool state)` | input interest |
| 34 | 33 | `void SetMouseInputEnabled(VPANEL vguiPanel, bool state)` |  |
| 35 | 34 | `bool IsKeyBoardInputEnabled(VPANEL vguiPanel)` |  |
| 36 | 35 | `bool IsMouseInputEnabled(VPANEL vguiPanel)` |  |
| 37 | 36 | `void Solve(VPANEL vguiPanel)` | calculates the panels current position within the hierarchy |
| 38 | 37 | `const char *GetName(VPANEL vguiPanel)` | gets names of the object (for debugging purposes) |
| 39 | 38 | `const char *GetClassName(VPANEL vguiPanel)` |  |
| 40 | 39 | `void SendMessage(VPANEL vguiPanel, KeyValues *params, VPANEL ifromPanel)` | delivers a message to the panel |
| 41 | 40 | `void Think(VPANEL vguiPanel)` | these pass through to the IClientPanel |
| 42 | 41 | `void PerformApplySchemeSettings(VPANEL vguiPanel)` |  |
| 43 | 42 | `void PaintTraverse(VPANEL vguiPanel, bool forceRepaint, bool allowForce = true)` |  |
| 44 | 43 | `void Repaint(VPANEL vguiPanel)` |  |
| 45 | 44 | `VPANEL IsWithinTraverse(VPANEL vguiPanel, int x, int y, bool traversePopups)` |  |
| 46 | 45 | `void OnChildAdded(VPANEL vguiPanel, VPANEL child)` |  |
| 47 | 46 | `void OnSizeChanged(VPANEL vguiPanel, int newWide, int newTall)` |  |
| 48 | 47 | `void InternalFocusChanged(VPANEL vguiPanel, bool lost)` |  |
| 49 | 48 | `bool RequestInfo(VPANEL vguiPanel, KeyValues *outputData)` |  |
| 50 | 49 | `void RequestFocus(VPANEL vguiPanel, int direction = 0)` |  |
| 51 | 50 | `bool RequestFocusPrev(VPANEL vguiPanel, VPANEL existingPanel)` |  |
| 52 | 51 | `bool RequestFocusNext(VPANEL vguiPanel, VPANEL existingPanel)` |  |
| 53 | 52 | `VPANEL GetCurrentKeyFocus(VPANEL vguiPanel)` |  |
| 54 | 53 | `int GetTabPosition(VPANEL vguiPanel)` |  |
| 55 | 54 | `SurfacePlat *Plat(VPANEL vguiPanel)` | used by ISurface to store platform-specific data |
| 56 | 55 | `void SetPlat(VPANEL vguiPanel, SurfacePlat *Plat)` |  |
| 57 | 56 | `Panel *GetPanel(VPANEL vguiPanel, const char *destinationModule)` | returns a pointer to the vgui controls baseclass Panel * destinationModule needs to be passed in to verify that the returned Panel * is from the same module it must be from the same module since Panel * vtbl may be different in each module |
| 58 | 57 | `bool IsEnabled(VPANEL vguiPanel)` |  |
| 59 | 58 | `void SetEnabled(VPANEL vguiPanel, bool state)` |  |
| 60 | 59 | `bool IsTopmostPopup( VPANEL vguiPanel)` | Used by the drag/drop manager to always draw on top |
| 61 | 60 | `void SetTopmostPopup( VPANEL vguiPanel, bool state )` |  |
| 62 | 61 | `void SetSiblingPin(VPANEL vguiPanel, VPANEL newSibling, byte iMyCornerToPin = 0, byte iSiblingCornerToPinTo = 0 )` | sibling pins |

## ISchemeManager

- **Version name:** `VGUI_Scheme010`
- **Declared in:** [public/vgui/IScheme.h](../../public/vgui/IScheme.h#L70)
- **Provided by:** `CSchemeManager` in [vgui2/src/Scheme.cpp](../../vgui2/src/Scheme.cpp#L243)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `HScheme LoadSchemeFromFile(const char *fileName, const char *tag)` |  |
| 3 | 2 | `void ReloadSchemes()` | reloads the scheme from the file - should only be used during development |
| 4 | 3 | `void ReloadFonts()` | reloads scheme fonts |
| 5 | 4 | `HScheme GetDefaultScheme()` | returns a handle to the default (first loaded) scheme |
| 6 | 5 | `HScheme GetScheme(const char *tag)` | returns a handle to the scheme identified by "tag" |
| 7 | 6 | `IImage *GetImage(const char *imageName, bool hardwareFiltered)` | returns a pointer to an image |
| 8 | 7 | `HTexture GetImageID(const char *imageName, bool hardwareFiltered)` |  |
| 9 | 8 | `IScheme *GetIScheme( HScheme scheme )` | FIXME: This interface should go away!!! It's an icky back-door If you're using this interface, try instead to cache off the information in ApplySchemeSettings |
| 10 | 9 | `void Shutdown( bool full = true )` | unload all schemes |
| 11 | 10 | `int GetProportionalScaledValue( int nProportionalMode, int normalizedValue )` | **Changed for Black Mesa.** gets the proportional coordinates for doing screen-size independant panel layouts use these for font, image and panel size scaling (they all use the pixel height of the display for scaling) nProportionalMode selects the base height: 0 = 480, 1 = 1080 (see IClientPanel::GetProportionalMode) |
| 12 | 11 | `int GetProportionalNormalizedValue( int nProportionalMode, int scaledValue )` | **Changed for Black Mesa.** |
| 13 | 12 | `HScheme LoadSchemeFromFileEx( VPANEL sizingPanel, const char *fileName, const char *tag)` | loads a scheme from a file first scheme loaded becomes the default scheme, and all subsequent loaded scheme are derivitives of that |
| 14 | 13 | `int GetProportionalScaledValueEx( int nProportionalMode, HScheme scheme, int normalizedValue )` | **Changed for Black Mesa.** gets the proportional coordinates for doing screen-size independant panel layouts use these for font, image and panel size scaling (they all use the pixel height of the display for scaling) |
| 15 | 14 | `int GetProportionalNormalizedValueEx( int nProportionalMode, HScheme scheme, int scaledValue )` | **Changed for Black Mesa.** |
| 16 | 15 | `bool DeleteImage( const char *pImageName )` | Returns true if image evicted, false otherwise |

## ISystem

Wraps contextless windows system functions

- **Version name:** `VGUI_System010`
- **Declared in:** [public/vgui/ISystem.h](../../public/vgui/ISystem.h#L31)
- **Provided by:** `CSystem` in [vgui2/src/system_posix.cpp](../../vgui2/src/system_posix.cpp#L147) on Linux, [vgui2/src/System.cpp](../../vgui2/src/System.cpp#L222) on Windows

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IBaseInterface()` | From `IBaseInterface`. |
| 2 | 1 | `void Shutdown()` |  |
| 3 | 2 | `void RunFrame()` | called every frame |
| 4 | 3 | `void ShellExecute(const char *command, const char *file)` | use this with the "open" command to launch web browsers/explorer windows, eg. ShellExecute("open", "www.valvesoftware.com") |
| 5 | 4 | `double GetFrameTime()` | returns the time at the start of the frame, in seconds |
| 6 | 5 | `double GetCurrentTime()` | returns the current time, in seconds |
| 7 | 6 | `long GetTimeMillis()` | returns the current time, in milliseconds |
| 8 | 7 | `int GetClipboardTextCount()` | clipboard access |
| 9 | 9 | `void SetClipboardText(const char *text, int textLen)` |  |
| 10 | 8 | `void SetClipboardText(const wchar_t *text, int textLen)` |  |
| 11 | 11 | `int GetClipboardText(int offset, char *buf, int bufLen)` |  |
| 12 | 10 | `int GetClipboardText(int offset, wchar_t *buf, int bufLen)` |  |
| 13 | 12 | `bool SetRegistryString(const char *key, const char *value)` | windows registry |
| 14 | 13 | `bool GetRegistryString(const char *key, char *value, int valueLen)` |  |
| 15 | 14 | `bool SetRegistryInteger(const char *key, int value)` |  |
| 16 | 15 | `bool GetRegistryInteger(const char *key, int &value)` |  |
| 17 | 16 | `KeyValues *GetUserConfigFileData(const char *dialogName, int dialogID)` | user config |
| 18 | 17 | `void SetUserConfigFile(const char *fileName, const char *pathName)` | sets the name of the config file to save/restore from. Settings are loaded immediately. |
| 19 | 18 | `void SaveUserConfigFile()` | saves all the current settings to the user config file |
| 20 | 19 | `bool SetWatchForComputerUse(bool state)` | sets the watch on global computer use returns true if supported |
| 21 | 20 | `double GetTimeSinceLastUse()` | returns the time, in seconds, since the last computer use. |
| 22 | 21 | `int GetAvailableDrives(char *buf, int bufLen)` | Get a string containing the available drives If the function succeeds, the return value is the length, in characters, of the strings copied to the buffer, not including the terminating null character. |
| 23 | 22 | `bool CommandLineParamExists(const char *paramName)` | exe command line options accessors returns whether or not the parameter was on the command line |
| 24 | 23 | `const char *GetFullCommandLine()` | returns the full command line, including the exe name |
| 25 | 24 | `KeyCode KeyCode_VirtualKeyToVGUI( int keyCode )` |  |
| 26 | 25 | `bool GetCurrentTimeAndDate(int *year, int *month, int *dayOfWeek, int *day, int *hour, int *minute, int *second)` | returns the current local time and date fills in every field that a pointer is given to it for |
| 27 | 26 | `double GetFreeDiskSpace(const char *path)` | returns the amount of available disk space, in bytes, on the drive path can be any path, drive letter is stripped out |
| 28 | 27 | `bool CreateShortcut(const char *linkFileName, const char *targetPath, const char *arguments, const char *workingDirectory, const char *iconFile)` | shortcut (.lnk) modification functions |
| 29 | 28 | `bool GetShortcutTarget(const char *linkFileName, char *targetPath, char *arguments, int destBufferSizes)` |  |
| 30 | 29 | `bool ModifyShortcutTarget(const char *linkFileName, const char *targetPath, const char *arguments, const char *workingDirectory)` |  |
| 31 | 30 | `bool GetCommandLineParamValue(const char *paramName, char *value, int valueBufferSize)` | gets the string following a command line param !! move this function up on changing interface version number |
| 32 | 31 | `bool DeleteRegistryKey(const char *keyName)` | recursively deletes a registry key and all it's subkeys !! move this function next to other registry function on changing interface version number |
| 33 | 32 | `const char *GetDesktopFolderPath()` |  |
| 34 | 33 | `void ShellExecuteEx( const char *command, const char *file, const char *pParams )` | use this with the "open" command to launch web browsers/explorer windows, eg. ShellExecute("open", "www.valvesoftware.com") |
| 35 | 34 | `void SetClipboardImage( void *pWnd, int x1, int y1, int x2, int y2 )` | Copy a portion of the application client area to the clipboard (x1,y1) specifies the top-left corner of the client rect to copy (x2,y2) specifies the bottom-right corner of the client rect to copy Requires: x2 > x1 && y2 > y1 Dimensions of the copied rectangle are (x2 - x1) x (y2 - y1) Pixel at (x1,y1) is copied, pixels at column x2 and row y2 are *not* copied |

## IVGui

Interface to core vgui components

- **Version name:** `VGUI_ivgui008`
- **Declared in:** [public/vgui/IVGui.h](../../public/vgui/IVGui.h#L40)
- **Provided by:** `CVGui` in [vgui2/src/vgui.cpp](../../vgui2/src/vgui.cpp#L261)

| # | Function | Notes |
|--:|---|---|
| 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | `const AppSystemInfo_t* GetDependencies()` | **Added for Black Mesa.** From `IAppSystem`. Returns all dependent libraries |
| 6 | `AppSystemTier_t GetTier()` | **Added for Black Mesa.** From `IAppSystem`. Returns the tier |
| 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | **Added for Black Mesa.** From `IAppSystem`. Reconnect to a particular interface |
| 8 | `void Start()` |  |
| 9 | `void Stop()` | signals vgui to Stop running |
| 10 | `bool IsRunning()` | returns true if vgui is current active |
| 11 | `void RunFrame()` | runs a single frame of vgui |
| 12 | `void ShutdownMessage(unsigned int shutdownID)` | broadcasts "ShutdownRequest" "id" message to all top-level panels in the app |
| 13 | `VPANEL AllocPanel()` | panel allocation |
| 14 | `void FreePanel(VPANEL panel)` |  |
| 15 | `void DPrintf(PRINTF_FORMAT_STRING const char *format, ...)` | debugging prints |
| 16 | `void DPrintf2(PRINTF_FORMAT_STRING const char *format, ...)` |  |
| 17 | `void SpewAllActivePanelNames()` |  |
| 18 | `HPanel PanelToHandle(VPANEL panel)` | safe-pointer handle methods |
| 19 | `VPANEL HandleToPanel(HPanel index)` |  |
| 20 | `void MarkPanelForDeletion(VPANEL panel)` |  |
| 21 | `void AddTickSignal(VPANEL panel, int intervalMilliseconds = 0 )` | makes panel receive a 'Tick' message every frame (~50ms, depending on sleep times/framerate) panel is automatically removed from tick signal list when it's deleted |
| 22 | `void RemoveTickSignal(VPANEL panel)` |  |
| 23 | `void PostMessage(VPANEL target, KeyValues *params, VPANEL from, float delaySeconds = 0.0f)` | message sending |
| 24 | `HContext CreateContext()` | Creates/ destroys vgui contexts, which contains information about which controls have mouse + key focus, for example. |
| 25 | `void DestroyContext( HContext context )` |  |
| 26 | `void AssociatePanelWithContext( HContext context, VPANEL pRoot )` | Associates a particular panel with a vgui context Associating NULL is valid; it disconnects the panel from the context |
| 27 | `void ActivateContext( HContext context )` | Activates a particular context, use DEFAULT_VGUI_CONTEXT to get the one normally used by VGUI |
| 28 | `void SetSleep( bool state)` | whether to sleep each frame or not, true = sleep |
| 29 | `bool GetShouldVGuiControlSleep()` | data accessor for above |
| 30 | `void SetVRMode( bool bVRMode )` | enables VR mode |
| 31 | `bool GetVRMode()` |  |
| 32 | `void AddTickSignalToHead( VPANEL panel, int intervalMilliseconds = 0 )` | add a tick signal like above, but to the head of the list of tick signals |
