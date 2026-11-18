// BlackMesaUINetworkReply: skeleton generated from retail BlackMesaUI.so (build 26713286) by
// devtools/bytematch/bms/ui/bmui_skeleton.py. Return types are unknown (Itanium names omit them).
// sizeof 144 (operator new), bases: QNetworkReply @0

class BlackMesaUINetworkReply : public QNetworkReply
{
	Q_OBJECT
public:
	// vtable 0 (offset_to_top 0), 34 slots
	//  [0] BlackMesaUINetworkReply::metaObject() const
	//  [1] BlackMesaUINetworkReply::qt_metacast(char const*)
	//  [2] BlackMesaUINetworkReply::qt_metacall(QMetaObject::Call, int, void**)
	//  [3] BlackMesaUINetworkReply::~BlackMesaUINetworkReply()
	//  [4] BlackMesaUINetworkReply::~BlackMesaUINetworkReply()
	//  [5] import
	//  [6] import
	//  [7] import
	//  [8] import
	//  [9] import
	//  [10] import
	//  [11] import
	//  [12] BlackMesaUINetworkReply::isSequential() const
	//  [13] import
	//  [14] BlackMesaUINetworkReply::close()
	//  [15] import
	//  [16] BlackMesaUINetworkReply::size() const
	//  [17] import
	//  [18] import
	//  [19] import
	//  [20] BlackMesaUINetworkReply::bytesAvailable() const
	//  [21] import
	//  [22] import
	//  [23] import
	//  [24] import
	//  [25] BlackMesaUINetworkReply::readData(char*, long long)
	//  [26] import
	//  [27] import
	//  [28] import
	//  [29] BlackMesaUINetworkReply::abort()
	//  [30] import
	//  [31] import
	//  [32] import
	//  [33] import
	virtual /*ret*/ abort();	// 0x1df90 19 B
	virtual /*ret*/ size() const;	// 0x1dfb0 11 B
	virtual /*ret*/ isSequential() const;	// 0x1dfc0 6 B
	virtual /*ret*/ readData(char*, long long);	// 0x1dfd0 329 B
	/*ret*/ doFinished();	// 0x1e120 247 B
	/*ret*/ BlackMesaUINetworkReply(QNetworkRequest const&, BlackMesaUIInstance*);	// 0x1e220 2332 B
	virtual /*ret*/ close();	// 0x1ec00 78 B
	virtual /*ret*/ bytesAvailable() const;	// 0x1ec50 104 B
	virtual /*ret*/ ~BlackMesaUINetworkReply();	// 0x2f810 43 B
	virtual /*ret*/ ~BlackMesaUINetworkReply();	// 0x2f840 53 B
};
