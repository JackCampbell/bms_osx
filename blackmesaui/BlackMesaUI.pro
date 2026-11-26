# BlackMesaUI (bin/BlackMesaUI.so): Crowbar's Qt Quick UI, loaded by client.so through
# IProxyExternalUI (CreateInterface). Retail was built outside VPC against Qt 5.9.9
# (RPATH /workspace/src/ui/thirdparty/qt-5.9.x-linux-x86-g++-32/lib, debug link
# BlackMesaUI.so.debug), from a source tree at src/ui/. Qt is user-provided; it is
# not rebuilt.
#
# The whole-tree Linux build uses linux.mak.in and the Qt 5.9.9 SDK. For a standalone
# qmake build, set UI_RESOURCES to the directory staged by extract_resources.py.

TEMPLATE = lib
TARGET = BlackMesaUI
QT += quick qml gui network svg
CONFIG += c++11 plugin no_plugin_name_prefix

HEADERS += \
	BlackMesaUI.h \
	IProxyExternalUI.h \
	BlackMesaUIInstance.h \
	BlackMesaUIEngineClient.h \
	BlackMesaUIRenderer.h \
	BlackMesaQuickImageProvider.h \
	BlackMesaUINetworkAccessManager.h \
	IProxyUIEngineClient.h

SOURCES += \
	BlackMesaUI.cpp \
	BlackMesaUIInstance.cpp \
	BlackMesaUIEngineClient.cpp \
	BlackMesaUIRenderer.cpp \
	BlackMesaQuickImageProvider.cpp \
	BlackMesaUINetworkAccessManager.cpp \
	BlackMesaEngineKeyCodes.cpp

isEmpty(UI_RESOURCES): error("Set UI_RESOURCES to the staged Qt resource directory")
RESOURCES += $$UI_RESOURCES/BlackMesaUI.qrc
