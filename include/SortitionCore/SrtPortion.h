#ifndef SRTPORTION_H
#define SRTPORTION_H

#include "SrtExports.h"

#include <QList>
#include <QString>

namespace srt {

struct SrtPortionResult {
    QList<double> parts;   // 每份的值（均为 minUnit 的整数倍）
    bool ok = false;       // 是否成功
    QString error;         // 失败原因（ok == false 时有效）
};

// 分份抽取（平均模式）：把总数 total 均分为 count 份，每份都是 minUnit 的整数倍。
//
// 算法：取单位数 units = round(total / minUnit)；
//       基础份 base = units / count，余数 rem = units % count，前 rem 份各多 1 个单位。
// 结果和值 = units * minUnit，与 total 的偏差不超过半个 minUnit。
//
// 约束：total > 0、count >= 1、minUnit > 0；否则返回 ok=false 并给出 error。
// 说明：若 units < count，则前 units 份为 minUnit、其余为 0（0 也是 minUnit 的整数倍）。
SRT_EXPORT SrtPortionResult splitPortion(double total, int count, double minUnit);

// 分份抽取（随机模式）：份数固定为 count，每份大小在 [minPart, maxPart] 内随机，
// 且每份均为 minUnit 的整数倍、各份之和等于 total（按单位取整）。
//
// 算法（二倍均值法）：单位总数 units = round(total / minUnit)；每份单位区间
//       [umin, umax] = [ceil(minPart / minUnit), floor(maxPart / minUnit)]；
//       逐份取随机上限 = floor(剩余 / 剩余份数 * 2)（并收窄到 umax 与可行性边界），
//       在该区间内随机取值，使各份之和恰好为 units（最后一份取剩余）。
//       由于按序生成会引入顺序相关性（顺序不影响均值、但影响方差），
//       生成完毕后整体打乱再输出。
//
// 约束：total > 0、count >= 1、minUnit > 0、minPart >= 0、maxPart >= minPart，
//       且 count×umin <= units <= count×umax；否则返回 ok=false 并给出 error。
SRT_EXPORT SrtPortionResult splitPortionRandom(double total, int count,
                                               double minPart, double maxPart,
                                               double minUnit);

} // namespace srt

#endif // SRTPORTION_H