#ifndef SRTENGINE_H
#define SRTENGINE_H

#include "SrtExports.h"
#include "SrtDomain.h"
#include "SrtPortion.h"

#include <QHash>
#include <QStringList>

namespace srt {

// 抽取引擎：Sortition 的核心业务实现（纯 QtCore，无 Q_OBJECT）。
//
// 覆盖下列能力：
//   - 抽取人员：随机 / 公平（draw）。加权、分组已降级为 SrtDrawOptions 上的开关：
//       随机 + 加权 -> drawWeighted；公平 + 加权 -> fairOrder(weighted=true)；
//       分组仅影响结果呈现（界面侧切分），引擎侧仍保留 Group 模式兼容旧数据。
//   - 抽取奖品：库存模式（drawPrizes，按权重抽取并扣减 remainingStock）
//   - 权重调整：最终权重 = baseWeight × 动态公平权重（抽取次数越多权重越低）
//   - 分份数：splitPortion / splitPortionRandom（见 SrtPortion）
//
// 公平轮次进度与动态公平权重状态由引擎实例持有，属于会话级状态。
class SRT_EXPORT SrtEngine {
public:
    SrtEngine() = default;

    // 人员抽取：按 options.mode 从名单中抽取（Random / Fair / Weighted / Group）
    SrtDrawResult draw(const SrtRoster &roster, const SrtDrawOptions &options);

    // 奖品抽取：按权重从 prizes 中抽取 count 件，扣减 remainingStock
    SrtDrawResult drawPrizes(QList<SrtPrize> &prizes, const SrtDrawOptions &options);

    // 分份（平均）：把总数按最小单位整数倍均分为 count 份（委托 splitPortion）
    static SrtPortionResult splitPortion(double total, int count, double minUnit);

    // 分份（随机）：份数固定为 count，每份在 [minPart, maxPart] 内随机（委托 splitPortionRandom）
    static SrtPortionResult splitPortionRandom(double total, int count, double minPart,
                                               double maxPart, double minUnit);

    // 重置公平轮次（名单切换或清空动态权重时调用）
    void resetFairness(const QString &rosterId);

    // --- 状态快照读写（供会话持久化，重启后恢复公平轮次与动态权重）---
    QStringList fairRemaining(const QString &rosterId) const;
    void setFairRemaining(const QString &rosterId, const QStringList &ids);
    QHash<QString, int> drawCounts() const { return m_drawCounts; }
    void setDrawCounts(const QHash<QString, int> &counts) { m_drawCounts = counts; }
    int drawCount(const QString &entrantId) const { return m_drawCounts.value(entrantId, 0); }

    // 动态公平权重 1/(1+抽取次数)：供界面展示权重明细
    double fairnessWeight(int drawCount) const;

private:
    SrtDrawResult drawRandom(const SrtRoster &, const SrtDrawOptions &);
    SrtDrawResult drawWeighted(const SrtRoster &, const SrtDrawOptions &);
    SrtDrawResult drawFair(const SrtRoster &, const SrtDrawOptions &);
    SrtDrawResult drawGroups(const SrtRoster &, const SrtDrawOptions &);

    void addItem(SrtDrawResult &result, const SrtEntrant &entrant, bool dynamicWeight);
    // 公平轮转顺序：按「每人被抽中一次后才进入下一轮」返回 count 个参与人下标。
    // weighted 为真时，在每一轮剩余人选中按权重（baseWeight × 动态公平权重）选取，
    // 仍然保证同一轮内不重复。
    QList<int> fairOrder(const SrtRoster &roster, int count, bool weighted = false,
                         bool dynamicWeight = true);
    double finalWeight(const SrtEntrant &entrant, int drawCount) const;

    QHash<QString, QStringList> m_fairRemaining; // 名单 id -> 本轮尚未抽取的参与人 id
    QHash<QString, int> m_drawCounts;            // 参与人 id -> 累计抽取次数
};

} // namespace srt

#endif // SRTENGINE_H