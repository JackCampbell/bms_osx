# vguimatsurface

Interfaces provided by `vguimatsurface.dll` on Windows and `vguimatsurface.so` on Linux. [Back to the index](README.md).

## ISurface

Wraps contextless windows system functions

- **Version name:** `VGUI_Surface030`
- **Declared in:** [public/vgui/ISurface.h](../../public/vgui/ISurface.h#L120)
- **Provided by:** `CMatSystemSurface` in [vguimatsurface/MatSystemSurface.cpp](../../vguimatsurface/MatSystemSurface.cpp#L153)
- **Only in the SP SDK:** `GetProportionalBase`, `AccessChromeHTMLController`

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | 5 | `const AppSystemInfo_t* GetDependencies()` | From `IAppSystem`. Returns all dependent libraries |
| 6 | 6 | `AppSystemTier_t GetTier()` | From `IAppSystem`. Returns the tier |
| 7 | 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | From `IAppSystem`. Reconnect to a particular interface |
| 8 | 8 | `void RunFrame()` | frame |
| 9 | 9 | `VPANEL GetEmbeddedPanel()` | hierarchy root |
| 10 | 10 | `void SetEmbeddedPanel( VPANEL pPanel )` |  |
| 11 | 11 | `void PushMakeCurrent(VPANEL panel, bool useInsets)` | drawing context |
| 12 | 12 | `void PopMakeCurrent(VPANEL panel)` |  |
| 13 | 14 | `void DrawSetColor(int r, int g, int b, int a)` | rendering functions |
| 14 | 13 | `void DrawSetColor(Color col)` |  |
| 15 | 15 | `void DrawFilledRect(int x0, int y0, int x1, int y1)` |  |
| 16 | 16 | `void DrawFilledRectArray( IntRect *pRects, int numRects )` |  |
| 17 | 17 | `void DrawOutlinedRect(int x0, int y0, int x1, int y1)` |  |
| 18 | 18 | `void DrawLine(int x0, int y0, int x1, int y1)` |  |
| 19 | 19 | `void DrawPolyLine(int *px, int *py, int numPoints)` |  |
| 20 | 20 | `void DrawSetTextFont(HFont font)` |  |
| 21 | 22 | `void DrawSetTextColor(int r, int g, int b, int a)` |  |
| 22 | 21 | `void DrawSetTextColor(Color col)` |  |
| 23 | 23 | `void DrawSetTextPos(int x, int y)` |  |
| 24 | 24 | `void DrawGetTextPos(int& x,int& y)` |  |
| 25 | 25 | `void DrawPrintText(const wchar_t *text, int textLen, FontDrawType_t drawType = FONT_DRAW_DEFAULT, bool bUnknown = false )` | **Changed for Black Mesa.** BMS: extra bool (CMatSystemSurface reads it as a byte) |
| 26 | 26 | `void DrawUnicodeChar(wchar_t wch, FontDrawType_t drawType = FONT_DRAW_DEFAULT )` |  |
| 27 | 27 | `void DrawFlushText()` | flushes any buffered text (for rendering optimizations) |
| 28 | 28 | `IHTML *CreateHTMLWindow(vgui::IHTMLEvents *events,VPANEL context)` |  |
| 29 | 29 | `void PaintHTMLWindow(vgui::IHTML *htmlwin)` |  |
| 30 | 30 | `void DeleteHTMLWindow(IHTML *htmlwin)` |  |
| 31 | 31 | `int DrawGetTextureId( char const *filename )` |  |
| 32 | 32 | `bool DrawGetTextureFile(int id, char *filename, int maxlen )` |  |
| 33 | 33 | `void DrawSetTextureFile(int id, const char *filename, int hardwareFilter, bool forceReload)` |  |
| 34 | 34 | `void DrawSetTextureRGBA(int id, const unsigned char *rgba, int wide, int tall, int hardwareFilter, bool forceReload)` |  |
| 35 | 35 | `void DrawSetTexture(int id)` |  |
| 36 | 36 | `void DrawGetTextureSize(int id, int &wide, int &tall)` |  |
| 37 | 37 | `void DrawTexturedRect(int x0, int y0, int x1, int y1)` |  |
| 38 | 38 | `bool IsTextureIDValid(int id)` |  |
| 39 | 39 | `bool DeleteTextureByID(int id)` |  |
| 40 | 40 | `int CreateNewTextureID( bool procedural = false, bool bShareable = false )` | **Changed for Black Mesa.** |
| 41 | – | `void *GetTextureShareableHandle( int id )` | **Added for Black Mesa.** |
| – | 41 | `void *GetShareableTextureHandle( int id )` | **Added for Black Mesa.** |
| 42 | – | `uint32 CompareExchangeTextureShareableLock( int id, uint32 nExpected, uint32 nDesired )` | **Added for Black Mesa.** |
| – | 42 | `uint32 CompareExchangeShareableTextureLock( int id, uint32 nExpected, uint32 nDesired )` | **Added for Black Mesa.** |
| 43 | – | `uint32 LoadTextureShareableLock( int id )` | **Added for Black Mesa.** |
| – | 43 | `uint32 LoadShareableTextureLock( int id )` | **Added for Black Mesa.** |
| 44 | 44 | `void GetScreenSize(int &wide, int &tall)` |  |
| 45 | 45 | `void SetAsTopMost(VPANEL panel, bool state)` |  |
| 46 | 46 | `void BringToFront(VPANEL panel)` |  |
| 47 | 47 | `void SetForegroundWindow (VPANEL panel)` |  |
| 48 | 48 | `void SetPanelVisible(VPANEL panel, bool state)` |  |
| 49 | 49 | `void SetMinimized(VPANEL panel, bool state)` |  |
| 50 | 50 | `bool IsMinimized(VPANEL panel)` |  |
| 51 | 51 | `void FlashWindow(VPANEL panel, bool state)` |  |
| 52 | 52 | `void SetTitle(VPANEL panel, const wchar_t *title)` |  |
| 53 | 53 | `void SetAsToolBar(VPANEL panel, bool state)` | removes the window's task bar entry (for context menu's, etc.) |
| 54 | 54 | `void CreatePopup(VPANEL panel, bool minimised, bool showTaskbarIcon = true, bool disabled = false, bool mouseInput = true , bool kbInput = true)` | windows stuff |
| 55 | 55 | `void SwapBuffers(VPANEL panel)` |  |
| 56 | 56 | `void Invalidate(VPANEL panel)` |  |
| 57 | 57 | `void SetCursor(HCursor cursor)` |  |
| 58 | 58 | `void SetCursorAlwaysVisible( bool visible )` |  |
| 59 | 59 | `bool IsCursorVisible()` |  |
| 60 | 60 | `void ApplyChanges()` |  |
| 61 | 61 | `bool IsWithin(int x, int y)` |  |
| 62 | 62 | `bool HasFocus()` |  |
| 63 | 63 | `bool SupportsFeature(SurfaceFeature_e feature)` |  |
| 64 | 64 | `void RestrictPaintToSinglePanel(VPANEL panel)` | restricts what gets drawn to one panel and it's children currently only works in the game |
| 65 | 65 | `void SetModalPanel(VPANEL )` | these two functions obselete, use IInput::SetAppModalSurface() instead |
| 66 | 66 | `VPANEL GetModalPanel()` |  |
| 67 | 67 | `void UnlockCursor()` |  |
| 68 | 68 | `void LockCursor()` |  |
| 69 | 69 | `void SetTranslateExtendedKeys(bool state)` |  |
| 70 | 70 | `VPANEL GetTopmostPopup()` |  |
| 71 | 71 | `void SetTopLevelFocus(VPANEL panel)` | engine-only focus handling (replacing WM_FOCUS windows handling) |
| 72 | 72 | `HFont CreateFont()` | fonts creates an empty handle to a vgui font. windows fonts can be add to this via SetFontGlyphSet(). |
| 73 | 73 | `bool SetFontGlyphSet(HFont font, const char *windowsFontName, int tall, int weight, int blur, int scanlines, int flags, int nRangeMin = 0, int nRangeMax = 0)` |  |
| 74 | 74 | `bool AddCustomFontFile(const char *fontName, const char *fontFileName)` | adds a custom font file (only supports true type font files (.ttf) for now) |
| 75 | 75 | `int GetFontTall(HFont font)` | returns the details about the font |
| 76 | 76 | `int GetFontTallRequested(HFont font)` |  |
| 77 | 77 | `int GetFontAscent(HFont font, wchar_t wch)` |  |
| 78 | 78 | `bool IsFontAdditive(HFont font)` |  |
| 79 | 79 | `void GetCharABCwide(HFont font, int ch, int &a, int &b, int &c)` |  |
| 80 | 80 | `int GetCharacterWidth(HFont font, int ch)` |  |
| 81 | 81 | `void GetTextSize(HFont font, const wchar_t *text, int &wide, int &tall)` |  |
| 82 | 82 | `VPANEL GetNotifyPanel()` | notify icons?!? |
| 83 | 83 | `void SetNotifyIcon(VPANEL context, HTexture icon, VPANEL panelToReceiveMessages, const char *text)` |  |
| 84 | 84 | `void PlaySound(const char *fileName)` | plays a sound |
| 85 | 85 | `int GetPopupCount()` | !! these functions should not be accessed directly, but only through other vgui items !! need to move these to seperate interface |
| 86 | 86 | `VPANEL GetPopup(int index)` |  |
| 87 | 87 | `bool ShouldPaintChildPanel(VPANEL childPanel)` |  |
| 88 | 88 | `bool RecreateContext(VPANEL panel)` |  |
| 89 | 89 | `void AddPanel(VPANEL panel)` |  |
| 90 | 90 | `void ReleasePanel(VPANEL panel)` |  |
| 91 | 91 | `void MovePopupToFront(VPANEL panel)` |  |
| 92 | 92 | `void MovePopupToBack(VPANEL panel)` |  |
| 93 | 93 | `void SolveTraverse(VPANEL panel, bool forceApplySchemeSettings = false)` |  |
| 94 | 94 | `void PaintTraverse(VPANEL panel)` |  |
| 95 | 95 | `void EnableMouseCapture(VPANEL panel, bool state)` |  |
| 96 | 96 | `void GetWorkspaceBounds(int &x, int &y, int &wide, int &tall)` | returns the size of the workspace |
| 97 | 97 | `void GetAbsoluteWindowBounds(int &x, int &y, int &wide, int &tall)` | gets the absolute coordinates of the screen (in windows space) |
| 98 | 98 | `void CalculateMouseVisible()` |  |
| 99 | 99 | `bool NeedKBInput()` |  |
| 100 | 100 | `bool HasCursorPosFunctions()` |  |
| 101 | 101 | `void SurfaceGetCursorPos(int &x, int &y)` |  |
| 102 | 102 | `void SurfaceSetCursorPos(int x, int y)` |  |
| 103 | 103 | `void DrawTexturedLine( const Vertex_t &a, const Vertex_t &b )` | SRC only functions!!! |
| 104 | 104 | `void DrawOutlinedCircle(int x, int y, int radius, int segments)` |  |
| 105 | 105 | `void DrawTexturedPolyLine( const Vertex_t *p,int n )` | (Note: this connects the first and last points). |
| 106 | 106 | `void DrawTexturedSubRect( int x0, int y0, int x1, int y1, float texs0, float text0, float texs1, float text1 )` |  |
| 107 | 107 | `void DrawTexturedPolygon(int n, Vertex_t *pVertice, bool bClipVertices = true )` |  |
| 108 | 108 | `const wchar_t *GetTitle(VPANEL panel)` |  |
| 109 | 109 | `bool IsCursorLocked( void ) const` |  |
| 110 | 110 | `void SetWorkspaceInsets( int left, int top, int right, int bottom )` |  |
| 111 | 111 | `bool DrawGetUnicodeCharRenderInfo( wchar_t ch, CharRenderInfo& info )` | Lower level char drawing code, call DrawGet then pass in info to DrawRender |
| 112 | 112 | `void DrawRenderCharFromInfo( const CharRenderInfo& info )` |  |
| 113 | 113 | `void DrawSetAlphaMultiplier( float alpha )` | global alpha setting functions affect all subsequent draw calls - shouldn't normally be used directly, only in Panel::PaintTraverse() |
| 114 | 114 | `float DrawGetAlphaMultiplier()` |  |
| 115 | 115 | `void SetAllowHTMLJavaScript( bool state )` | web browser |
| 116 | 116 | `void OnScreenSizeChanged( int nOldWidth, int nOldHeight )` | video mode changing |
| 117 | 117 | `vgui::HCursor CreateCursorFromFile( char const *curOrAniFile, char const *pPathID = 0 )` |  |
| 118 | 118 | `IVguiMatInfo *DrawGetTextureMatInfoFactory( int id )` | create IVguiMatInfo object ( IMaterial wrapper in VguiMatSurface, NULL in CWin32Surface ) |
| 119 | 119 | `void PaintTraverseEx(VPANEL panel, bool paintPopups = false )` |  |
| 120 | 120 | `float GetZPos() const` |  |
| 121 | 121 | `void SetPanelForInput( VPANEL vpanel )` | From the Xbox |
| 122 | 122 | `void DrawFilledRectFastFade( int x0, int y0, int x1, int y1, int fadeStartPt, int fadeEndPt, unsigned int alpha0, unsigned int alpha1, bool bHorizontal )` |  |
| 123 | 123 | `void DrawFilledRectFade( int x0, int y0, int x1, int y1, unsigned int alpha0, unsigned int alpha1, bool bHorizontal )` |  |
| 124 | 124 | `void DrawSetTextureRGBAEx(int id, const unsigned char *rgba, int wide, int tall, ImageFormat imageFormat )` |  |
| 125 | 125 | `void DrawSetTextScale(float sx, float sy)` |  |
| 126 | 126 | `bool SetBitmapFontGlyphSet(HFont font, const char *windowsFontName, float scalex, float scaley, int flags)` |  |
| 127 | 127 | `bool AddBitmapFontFile(const char *fontFileName)` | adds a bitmap font file |
| 128 | 128 | `void SetBitmapFontName( const char *pName, const char *pFontFilename )` | sets a symbol for the bitmap font |
| 129 | 129 | `const char *GetBitmapFontName( const char *pName )` | gets the bitmap font filename |
| 130 | 130 | `void ClearTemporaryFontCache( void )` |  |
| 131 | 131 | `IImage *GetIconImageForFullPath( char const *pFullPath )` |  |
| 132 | 132 | `void DrawUnicodeString( const wchar_t *pwString, FontDrawType_t drawType = FONT_DRAW_DEFAULT )` |  |
| 133 | 133 | `void PrecacheFontCharacters(HFont font, const wchar_t *pCharacters)` |  |
| 134 | 134 | `const char *GetResolutionKey( void ) const` | Console-only. Get the string to use for the current video mode for layout files. |
| 135 | 135 | `const char *GetFontName( HFont font )` |  |
| 136 | 136 | `const char *GetFontFamilyName( HFont font )` |  |
| 137 | 137 | `void GetKernedCharWidth( HFont font, wchar_t ch, wchar_t chBefore, wchar_t chAfter, float &wide, float &abcA )` |  |
| 138 | 138 | `bool ForceScreenSizeOverride( bool bState, int wide, int tall )` |  |
| 139 | 139 | `bool ForceScreenPosOffset( bool bState, int x, int y )` | LocalToScreen, ParentLocalToScreen fixups for explicit PaintTraverse calls on Panels not at 0, 0 position |
| 140 | 140 | `void OffsetAbsPos( int &x, int &y )` |  |
| 141 | 141 | `void ResetFontCaches()` | Causes fonts to get reloaded, etc. |
| 142 | 142 | `int GetTextureNumFrames( int id )` |  |
| 143 | 143 | `void DrawSetTextureFrame( int id, int nFrame, unsigned int *pFrameCache )` |  |
| 144 | 144 | `bool IsScreenSizeOverrideActive( void )` |  |
| 145 | 145 | `bool IsScreenPosOverrideActive( void )` |  |
| 146 | 146 | `void DestroyTextureID( int id )` |  |
| 147 | 147 | `void DrawUpdateRegionTextureRGBA( int nTextureID, int x, int y, const unsigned char *pchData, int wide, int tall, ImageFormat imageFormat )` |  |
| 148 | 148 | `bool BHTMLWindowNeedsPaint(IHTML *htmlwin)` |  |
| 149 | 149 | `const char *GetWebkitHTMLUserAgentString()` |  |
| 150 | 150 | `void *Deprecated_AccessChromeHTMLController()` | **Not in the SP SDK.** |
| 151 | 151 | `void SetFullscreenViewport( int x, int y, int w, int h )` | this uses NULL for the render target. |
| 152 | 152 | `void GetFullscreenViewport( int & x, int & y, int & w, int & h )` |  |
| 153 | 153 | `void PushFullscreenViewport()` |  |
| 154 | 154 | `void PopFullscreenViewport()` |  |
| 155 | 155 | `void SetSoftwareCursor( bool bUseSoftwareCursor )` | handles support for software cursors |
| 156 | 156 | `void PaintSoftwareCursor()` |  |
