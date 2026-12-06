#ifndef SRTEXPORTS_H
#define SRTEXPORTS_H

#include <QtGlobal>

// SortitionCore 是静态库（staticlib），符号随插件/可执行共同编译。
// 因此这里不产生 __declspec(dllimport/export)，仅保留宏以保证 API 声明一致，
// 避免消费者误把符号当作 DLL 引入。
#define SRT_EXPORT

#endif // SRTEXPORTS_H