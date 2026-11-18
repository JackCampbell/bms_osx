#ifndef IPROXYUIENGINECLIENT_H
#define IPROXYUIENGINECLIENT_H

// Engine side of the external UI, implemented by client.so (ProxyUIEngineClient). Slot order from the
// calls in BlackMesaUI.so; UnknownNN are slots not identified yet (NN = vtable slot).
class IProxyUIEngineClient
{
public:
	virtual void Unknown00() = 0;
	virtual void Unknown01() = 0;
	virtual void Unknown02() = 0;
	virtual void Unknown03() = 0;
	virtual void Unknown04() = 0;
	virtual void Unknown05() = 0;
	virtual void Unknown06() = 0;
	virtual void Unknown07() = 0;
	virtual void Unknown08() = 0;
	virtual void Unknown09() = 0;
	virtual void Unknown10() = 0;
	virtual void Unknown11() = 0;
	virtual void Unknown12() = 0;
	virtual void Unknown13() = 0;
	virtual void Unknown14() = 0;
	virtual void Unknown15() = 0;
	virtual void Unknown16() = 0;
	virtual void Unknown17() = 0;
	virtual void Unknown18() = 0;
	virtual void Unknown19() = 0;
	virtual void Unknown20() = 0;
	virtual void Unknown21() = 0;
	virtual void Unknown22() = 0;
	virtual void Unknown23() = 0;
	virtual void Unknown24() = 0;
	virtual void Unknown25() = 0;
	virtual void Unknown26() = 0;
	virtual void Unknown27() = 0;
	virtual void Unknown28() = 0;
	virtual void Unknown29() = 0;
	virtual void Unknown30() = 0;
	virtual void Unknown31() = 0;
	virtual void Unknown32() = 0;
	virtual void Unknown33() = 0;
	virtual void Unknown34() = 0;
	virtual void Unknown35() = 0;
	virtual void Unknown36() = 0;
	virtual void Unknown37() = 0;
	virtual void Unknown38() = 0;
	virtual void Unknown39() = 0;
	virtual void Unknown40() = 0;
	virtual void Unknown41() = 0;
	virtual void Unknown42() = 0;
	virtual int ReadFile( void *pOutput, int nSize, void *hFile ) = 0;
	virtual void Unknown44() = 0;
	virtual void Unknown45() = 0;
	virtual void CloseFile( void *hFile ) = 0;
	virtual void Unknown47() = 0;
	virtual unsigned int TellFile( void *hFile ) = 0;
};

#endif // IPROXYUIENGINECLIENT_H
