#ifndef SRTCONSTS_H
#define SRTCONSTS_H

namespace srt {
namespace Consts {

// init 消息中用于传递 ISortitionKernel* 的键
inline constexpr const char *Kernel = "Sortition.Kernel";

// 分份算法在 portionStrategies 注册表中使用的默认键名
inline constexpr const char *DefaultPortionAlgorithm = "defaultPortion";

} // namespace Consts
} // namespace srt

#endif // SRTCONSTS_H