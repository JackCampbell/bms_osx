// BlackMesaUIRenderer: skeleton generated from retail BlackMesaUI.so (build 26713286) by
// devtools/bytematch/bms/ui/bmui_skeleton.py. Return types are unknown (Itanium names omit them).
// sizeof 60 (operator new), bases: QObject @0

class BlackMesaUIRenderer : public QObject
{
	Q_OBJECT
public:
	// vtable 0 (offset_to_top 0), 13 slots
	//  [0] BlackMesaUIRenderer::metaObject() const
	//  [1] BlackMesaUIRenderer::qt_metacast(char const*)
	//  [2] BlackMesaUIRenderer::qt_metacall(QMetaObject::Call, int, void**)
	//  [3] BlackMesaUIRenderer::~BlackMesaUIRenderer()
	//  [4] BlackMesaUIRenderer::~BlackMesaUIRenderer()
	//  [5] BlackMesaUIRenderer::event(QEvent*)
	//  [6] import
	//  [7] import
	//  [8] import
	//  [9] import
	//  [10] import
	//  [11] import
	//  [12] import
	/*ret*/ requestInitialization(IProxyUIEngineClient*);	// 0x115a0 103 B
	/*ret*/ requestRender();	// 0x11610 96 B
	/*ret*/ requestCleanup();	// 0x11670 96 B
	/*ret*/ initialize();	// 0x116d0 72 B
	/*ret*/ cleanup();	// 0x11720 723 B
	/*ret*/ ensureInternalFramebufferObject();	// 0x11a00 975 B
	/*ret*/ ensureExternalFramebufferObject();	// 0x11dd0 573 B
	/*ret*/ aboutToQuit();	// 0x12010 69 B
	/*ret*/ render(QMutexLocker*);	// 0x12060 1797 B
	virtual /*ret*/ event(QEvent*);	// 0x12770 220 B
	virtual /*ret*/ ~BlackMesaUIRenderer();	// 0x2f2f0 130 B
	virtual /*ret*/ ~BlackMesaUIRenderer();	// 0x2f380 136 B
};
