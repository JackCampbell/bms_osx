# BlackMesaUI (bin/BlackMesaUI.so): Crowbar's Qt Quick UI, loaded by client.so through
# IProxyExternalUI (CreateInterface). Retail was built outside VPC against Qt 5.9.9
# (RPATH /workspace/src/ui/thirdparty/qt-5.9.x-linux-x86-g++-32/lib, debug link
# BlackMesaUI.so.debug), from a source tree at src/ui/. Qt is user-provided; it is
# not rebuilt.
#
# Skeleton: the class headers here are generated from the retail .symtab
# (devtools/bytematch/bms/ui/bmui_skeleton.py). BlackMesaEngineKeyCodes.cpp and
# qrc_BlackMesaUI.cpp are named by retail static-initializer symbols; the other
# .cpp names are proposals by class.

TEMPLATE = lib
TARGET = BlackMesaUI
QT += quick qml gui network svg
CONFIG += c++11 plugin

HEADERS += \
	IProxyExternalUI.h \
	BlackMesaUIInstance.h \
	BlackMesaUIEngineClient.h \
	BlackMesaUIRenderer.h \
	BlackMesaQuickImageProvider.h \
	BlackMesaUINetworkAccessManager.h \
	BlackMesaUINetworkAccessManagerFactory.h \
	BlackMesaUINetworkReply.h

SOURCES += \
	BlackMesaUIInstance.cpp \
	BlackMesaUIEngineClient.cpp \
	BlackMesaUIRenderer.cpp \
	BlackMesaQuickImageProvider.cpp \
	BlackMesaUINetworkAccessManager.cpp \
	BlackMesaUINetworkReply.cpp \
	BlackMesaEngineKeyCodes.cpp

RESOURCES += BlackMesaUI.qrc
