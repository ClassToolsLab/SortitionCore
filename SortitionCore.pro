# SortitionCore —— Sortition 领域核心静态库（纯 QtCore，无 GUI / 无 moc）
#
# 分层说明：
#   - 仅依赖 QtCore，供多个插件 DLL 静态链接。
#   - 为避免 QObject 元对象跨 DLL 重复实例导致的 qobject_cast 失效，
#     本库内核与算法基类均采用「无 Q_OBJECT」的纯 C++ 设计，
#     跨插件以指针 + Q_DECLARE_METATYPE 传递。

QT -= gui
QT += core

CONFIG += c++20
TEMPLATE = lib
CONFIG += staticlib
TARGET = sortitioncore

DEFINES += SRT_CORE_LIBRARY

INCLUDEPATH += include

# 与 WECore 相同：产物落到 src/{debug,release}，供插件 -lwecore/-lsortitioncore 链接
win32 {
    CONFIG(debug, debug|release) {
        DESTDIR = ../../src/debug
    } else {
        DESTDIR = ../../src/release
    }
}

HEADERS += \
    include/SortitionCore/SrtExports.h \
    include/SortitionCore/SrtConsts.h \
    include/SortitionCore/SrtDomain.h \
    include/SortitionCore/SrtAlgorithm.h \
    include/SortitionCore/SrtRegistry.h \
    include/SortitionCore/ISortitionKernel.h \
    include/SortitionCore/SrtPortion.h \
    include/SortitionCore/SrtEngine.h \
    include/SortitionCore/SrtStorage.h

SOURCES += \
    src/SrtRegistry.cpp \
    src/ISortitionKernel.cpp \
    src/SrtPortion.cpp \
    src/SrtEngine.cpp \
    src/SrtStorage.cpp