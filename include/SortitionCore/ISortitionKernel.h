#ifndef ISORTITIONKERNEL_H
#define ISORTITIONKERNEL_H

#include "SrtExports.h"
#include "SrtRegistry.h"

#include <QMetaType>

namespace srt {

// Sortition 核心与插件之间的桥。
// 承载 7 个静态扩展点注册表；插件在 init 时通过消息获得内核指针并注册扩展，
// 核心在运行时按名查询并调用。
// 纯 C++ 设计（无 Q_OBJECT），跨插件以指针传递。
class SRT_EXPORT ISortitionKernel {
public:
    ISortitionKernel();
    ~ISortitionKernel();

    // 静态扩展点（7 个）
    SrtRegistry *drawAlgorithms();    // 1. 抽取算法（随机 / 公平 / 加权 / 库存）
    SrtRegistry *portionStrategies(); // 2. 分份策略
    SrtRegistry *weightStrategies();  // 3. 权重策略
    SrtRegistry *entrantFilters();    // 4. 名单过滤器
    SrtRegistry *importers();         // 5. 导入导出器
    SrtRegistry *views();             // 6. 视图扩展
    SrtRegistry *resultActions();     // 7. 结果动作

private:
    SrtRegistry m_drawAlgorithms;
    SrtRegistry m_portionStrategies;
    SrtRegistry m_weightStrategies;
    SrtRegistry m_entrantFilters;
    SrtRegistry m_importers;
    SrtRegistry m_views;
    SrtRegistry m_resultActions;
};

} // namespace srt

Q_DECLARE_METATYPE(srt::ISortitionKernel *)

#endif // ISORTITIONKERNEL_H