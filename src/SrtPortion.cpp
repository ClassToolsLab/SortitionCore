#include "SortitionCore/SrtPortion.h"

#include <QRandomGenerator>

#include <algorithm>
#include <cmath>

namespace srt {

SrtPortionResult splitPortion(double total, int count, double minUnit) {
    SrtPortionResult r;

    if (!(total > 0.0)) {
        r.error = QStringLiteral("total must be > 0");
        return r;
    }
    if (count < 1) {
        r.error = QStringLiteral("count must be >= 1");
        return r;
    }
    if (!(minUnit > 0.0)) {
        r.error = QStringLiteral("minUnit must be > 0");
        return r;
    }

    // 单位总数（四舍五入取整，规避浮点误差）
    const long long units = static_cast<long long>(std::llround(total / minUnit));

    r.parts.reserve(count);
    if (units < count) {
        // 单位数不足以给每份至少 1 个单位：前 units 份各 1 个单位，其余为 0
        for (int i = 0; i < count; ++i)
            r.parts.append((i < units) ? minUnit : 0.0);
    } else {
        const long long base = units / count;
        const long long rem = units % count;
        for (int i = 0; i < count; ++i) {
            const long long k = base + (i < rem ? 1 : 0);
            r.parts.append(static_cast<double>(k) * minUnit);
        }
    }

    r.ok = true;
    return r;
}

SrtPortionResult splitPortionRandom(double total, int count, double minPart,
                                    double maxPart, double minUnit) {
    SrtPortionResult r;

    if (!(total > 0.0)) {
        r.error = QStringLiteral("total must be > 0");
        return r;
    }
    if (count < 1) {
        r.error = QStringLiteral("count must be >= 1");
        return r;
    }
    if (!(minUnit > 0.0)) {
        r.error = QStringLiteral("minUnit must be > 0");
        return r;
    }
    if (minPart < 0.0) {
        r.error = QStringLiteral("minPart must be >= 0");
        return r;
    }
    if (maxPart < minPart) {
        r.error = QStringLiteral("maxPart must be >= minPart");
        return r;
    }

    const long long units = static_cast<long long>(std::llround(total / minUnit));
    // 加上微小容差，避免 2.5/0.5 一类本应取整却因浮点误差偏移
    const long long umin =
        std::max(0LL, static_cast<long long>(std::ceil(minPart / minUnit - 1e-9)));
    const long long umax =
        static_cast<long long>(std::floor(maxPart / minUnit + 1e-9));
    if (umax < umin) {
        r.error = QStringLiteral("最小/最大份与最小单位不匹配");
        return r;
    }
    if (static_cast<long long>(count) * umin > units) {
        r.error = QStringLiteral("总数过小：最小份×份数 已超过总数");
        return r;
    }
    if (static_cast<long long>(count) * umax < units) {
        r.error = QStringLiteral("总数过大：最大份×份数 小于总数");
        return r;
    }

    // 二倍均值算法：剩余为 x、剩余份数为 y 时，当前份的上限取 x/y*2。
    // 为保证每份落在 [minPart, maxPart]，把它与“留足后续最小/不超过后续最大”的
    // 可行性边界一起收窄，从而既不越界又能凑满总数。
    r.parts.reserve(count);
    long long remaining = units;
    for (int i = 0; i < count; ++i) {
        const long long left = count - i; // 含当前份的剩余份数
        if (left == 1) {
            // 最后一份直接取剩余，保证总和精确等于总数
            r.parts.append(static_cast<double>(remaining) * minUnit);
            break;
        }

        // 二倍均值上限：floor(剩余 / 剩余份数 * 2)
        long long hi = static_cast<long long>(
            std::floor(static_cast<double>(remaining) / static_cast<double>(left) * 2.0));
        hi = std::min(hi, umax);                              // 不超过最大份
        hi = std::min(hi, remaining - (left - 1) * umin);     // 给后续留足最小份
        long long lo = std::max(umin, remaining - (left - 1) * umax); // 后续不超最大份
        if (hi < lo)
            hi = lo; // 边界冲突时退化为可行值

        long long pick = lo;
        if (hi > lo)
            pick = lo + static_cast<long long>(
                           QRandomGenerator::global()->bounded(
                               static_cast<quint32>(hi - lo + 1)));
        r.parts.append(static_cast<double>(pick) * minUnit);
        remaining -= pick;
    }

    // 顺序不影响均值，但会改变方差；打乱后再输出，使各份与顺序无关
    if (r.parts.size() > 1)
        std::shuffle(r.parts.begin(), r.parts.end(), *QRandomGenerator::global());

    r.ok = true;
    return r;
}

} // namespace srt