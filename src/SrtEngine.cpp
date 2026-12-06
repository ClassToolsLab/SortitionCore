#include "SortitionCore/SrtEngine.h"
#include "SortitionCore/SrtPortion.h"

#include <QRandomGenerator>

#include <algorithm>

namespace srt {

SrtDrawResult SrtEngine::draw(const SrtRoster &roster, const SrtDrawOptions &options) {
    switch (options.mode) {
    case SrtMode::Random:
        // 「加权」不再是独立模式，而是随机/公平页里的开关
        return options.weighted ? drawWeighted(roster, options)
                                : drawRandom(roster, options);
    case SrtMode::Fair:
        return drawFair(roster, options);
    case SrtMode::Weighted:
        return drawWeighted(roster, options);
    case SrtMode::Group:
        return drawGroups(roster, options);
    case SrtMode::Inventory:
    case SrtMode::Portion: {
        SrtDrawResult r;
        r.error = QStringLiteral("该模式请使用 drawPrizes / splitPortion");
        return r;
    }
    }
    SrtDrawResult r;
    r.error = QStringLiteral("未知抽取模式");
    return r;
}

SrtPortionResult SrtEngine::splitPortion(double total, int count, double minUnit) {
    return srt::splitPortion(total, count, minUnit);
}

SrtPortionResult SrtEngine::splitPortionRandom(double total, int count, double minPart,
                                               double maxPart, double minUnit) {
    return srt::splitPortionRandom(total, count, minPart, maxPart, minUnit);
}

void SrtEngine::resetFairness(const QString &rosterId) {
    m_fairRemaining.remove(rosterId);
}

QStringList SrtEngine::fairRemaining(const QString &rosterId) const {
    return m_fairRemaining.value(rosterId);
}

void SrtEngine::setFairRemaining(const QString &rosterId, const QStringList &ids) {
    if (ids.isEmpty())
        m_fairRemaining.remove(rosterId);
    else
        m_fairRemaining.insert(rosterId, ids);
}

double SrtEngine::fairnessWeight(int drawCount) const {
    // 动态公平权重：抽取次数越多，后续参与权重越低（软公平）
    return 1.0 / (1.0 + static_cast<double>(drawCount));
}

double SrtEngine::finalWeight(const SrtEntrant &entrant, int drawCount) const {
    return entrant.baseWeight * fairnessWeight(drawCount);
}

void SrtEngine::addItem(SrtDrawResult &result, const SrtEntrant &entrant, bool dynamicWeight) {
    const int prev = m_drawCounts.value(entrant.id, 0);
    m_drawCounts.insert(entrant.id, prev + 1);

    SrtDrawItem item;
    item.entrantId = entrant.id;
    item.entrantName = entrant.name;
    item.group = entrant.group;
    // 固定权重（关闭动态衰减）时最终权重即基准权重
    item.finalWeight = dynamicWeight ? finalWeight(entrant, prev) : entrant.baseWeight;
    result.items.append(item);
}

SrtDrawResult SrtEngine::drawRandom(const SrtRoster &roster, const SrtDrawOptions &o) {
    SrtDrawResult r;
    const int n = roster.entrants.size();
    if (n == 0) {
        r.error = QStringLiteral("名单为空");
        return r;
    }
    if (o.count < 1) {
        r.error = QStringLiteral("抽取人数必须 >= 1");
        return r;
    }
    if (!o.withReplacement && o.count > n) {
        r.error = QStringLiteral("名单人数不足（无放回）");
        return r;
    }

    auto *rng = QRandomGenerator::global();
    // 有放回时不需要候选池，每次直接从全部名单里随机取下标
    QList<int> pool;
    if (!o.withReplacement) {
        pool.reserve(n);
        for (int i = 0; i < n; ++i)
            pool.append(i);
    }

    for (int k = 0; k < o.count; ++k) {
        const int idx = o.withReplacement ? rng->bounded(n)
                                          : pool.takeAt(rng->bounded(pool.size()));
        addItem(r, roster.entrants.at(idx), o.dynamicWeight);
    }

    r.ok = true;
    return r;
}

SrtDrawResult SrtEngine::drawWeighted(const SrtRoster &roster, const SrtDrawOptions &o) {
    SrtDrawResult r;
    const int n = roster.entrants.size();
    if (n == 0) {
        r.error = QStringLiteral("名单为空");
        return r;
    }
    if (o.count < 1) {
        r.error = QStringLiteral("抽取人数必须 >= 1");
        return r;
    }
    if (!o.withReplacement && o.count > n) {
        r.error = QStringLiteral("名单人数不足（无放回）");
        return r;
    }

    auto *rng = QRandomGenerator::global();
    QList<int> idxs;
    idxs.reserve(n);
    for (int i = 0; i < n; ++i)
        idxs.append(i);

    for (int k = 0; k < o.count; ++k) {
        // 每轮用当前权重（反映本轮已累计的抽取次数）重算
        QList<double> ws;
        ws.reserve(idxs.size());
        double total = 0.0;
        for (int i : idxs) {
            const SrtEntrant &e = roster.entrants.at(i);
            const double w = o.dynamicWeight
                                 ? finalWeight(e, m_drawCounts.value(e.id, 0))
                                 : e.baseWeight;
            ws.append(w);
            total += w;
        }
        if (total <= 0.0) {
            // 中途失败时清空已抽结果，避免调用方误用半成品
            r.items.clear();
            r.error = QStringLiteral("所有权重为 0，无法抽取");
            return r;
        }

        const double t = rng->generateDouble() * total;
        int pick = idxs.last();
        double acc = 0.0;
        for (int i = 0; i < idxs.size(); ++i) {
            acc += ws[i];
            if (t < acc) {
                pick = idxs[i];
                break;
            }
        }

        addItem(r, roster.entrants.at(pick), o.dynamicWeight);
        if (!o.withReplacement) {
            const int pos = idxs.indexOf(pick);
            if (pos >= 0)
                idxs.removeAt(pos);
        }
    }

    r.ok = true;
    return r;
}

SrtDrawResult SrtEngine::drawFair(const SrtRoster &roster, const SrtDrawOptions &o) {
    SrtDrawResult r;
    const int n = roster.entrants.size();
    if (n == 0) {
        r.error = QStringLiteral("名单为空");
        return r;
    }
    if (o.count < 1) {
        r.error = QStringLiteral("抽取人数必须 >= 1");
        return r;
    }

    const QList<int> order = fairOrder(roster, o.count, o.weighted, o.dynamicWeight);
    if (order.size() < o.count) {
        // 名单里的记录 id 失效（例如名单在抽取前被外部修改）时无法凑够人数
        r.error = QStringLiteral("可抽取人数不足（需要 %1 人，实际 %2 人）")
                      .arg(o.count)
                      .arg(order.size());
        return r;
    }
    for (int idx : order)
        addItem(r, roster.entrants.at(idx), o.dynamicWeight);

    r.ok = true;
    return r;
}

QList<int> SrtEngine::fairOrder(const SrtRoster &roster, int count, bool weighted,
                               bool dynamicWeight) {
    QList<int> order;
    order.reserve(count);
    const int n = roster.entrants.size();
    if (n == 0 || count < 1)
        return order;

    QHash<QString, int> idToIndex;
    for (int i = 0; i < n; ++i)
        idToIndex.insert(roster.entrants.at(i).id, i);

    auto *rng = QRandomGenerator::global();
    QStringList &remaining = m_fairRemaining[roster.id];

    // 从本轮剩余中取一人：加权时按权重选取，否则按打乱后的顺序取首个
    auto takeOne = [&]() -> QString {
        if (!weighted || remaining.size() < 2)
            return remaining.takeFirst();
        QList<double> ws;
        ws.reserve(remaining.size());
        double totalW = 0.0;
        for (const QString &id : remaining) {
            double w = 0.0;
            if (idToIndex.contains(id)) {
                const SrtEntrant &e = roster.entrants.at(idToIndex.value(id));
                w = dynamicWeight ? finalWeight(e, m_drawCounts.value(id, 0)) : e.baseWeight;
            }
            ws.append(w);
            totalW += w;
        }
        if (totalW <= 0.0)
            return remaining.takeFirst();
        const double t = rng->generateDouble() * totalW;
        double acc = 0.0;
        for (int i = 0; i < remaining.size(); ++i) {
            acc += ws.at(i);
            if (t < acc)
                return remaining.takeAt(i);
        }
        return remaining.takeLast();
    };

    int guard = count + n + 32;
    while (order.size() < count && guard-- > 0) {
        if (remaining.isEmpty()) {
            // 新一轮：全部参与人打乱后依次抽取
            QStringList ids;
            ids.reserve(n);
            for (const SrtEntrant &e : roster.entrants)
                ids.append(e.id);
            for (int i = ids.size() - 1; i > 0; --i)
                ids.swapItemsAt(i, rng->bounded(i + 1));
            remaining = ids;
        }

        const QString id = takeOne();
        if (idToIndex.contains(id))
            order.append(idToIndex.value(id));
        // 失效 id 直接丢弃，不占名额
    }
    return order;
}

SrtDrawResult SrtEngine::drawGroups(const SrtRoster &roster, const SrtDrawOptions &o) {
    SrtDrawResult r;
    const int n = roster.entrants.size();
    if (n == 0) {
        r.error = QStringLiteral("名单为空");
        return r;
    }
    if (o.perGroup < 1) {
        r.error = QStringLiteral("每组人数必须 >= 1");
        return r;
    }

    const int total = o.count;
    if (total < 1) {
        r.error = QStringLiteral("抽取人数必须 >= 1");
        return r;
    }
    if (total > n) {
        r.error = QStringLiteral("名单人数不足以分组抽取（需要 %1 人，实际 %2 人）")
                      .arg(total)
                      .arg(n);
        return r;
    }

    // 组数向上取整：最后一组是多出来的人组成的不足额小组，避免被丢弃
    const int groupCount = (total + o.perGroup - 1) / o.perGroup;

    QList<int> order;
    if (o.roundBased) {
        // 轮次去重：复用公平轮转状态，各组间不重复
        order = fairOrder(roster, total, false, o.dynamicWeight);
    } else {
        // 一次性打乱：整体打乱后取前 total 人，再按组切分
        auto *rng = QRandomGenerator::global();
        QList<int> pool;
        pool.reserve(n);
        for (int i = 0; i < n; ++i)
            pool.append(i);
        for (int i = n - 1; i > 0; --i)
            pool.swapItemsAt(i, rng->bounded(i + 1));
        order = pool.mid(0, total);
    }
    if (order.size() < total) {
        // 轮次去重时若名单内存在失效 id，可抽取人数会少于所需人数
        r.error = QStringLiteral("可抽取人数不足（需要 %1 人，实际 %2 人）")
                      .arg(total)
                      .arg(order.size());
        return r;
    }

    int cursor = 0;
    for (int g = 0; g < groupCount; ++g) {
        const int take = std::min(o.perGroup, total - cursor);
        QStringList names;
        for (int p = 0; p < take; ++p) {
            const SrtEntrant &e = roster.entrants.at(order.at(cursor++));
            addItem(r, e, o.dynamicWeight);
            names.append(e.name);
        }
        r.groups.append(names);
    }

    r.ok = true;
    return r;
}

SrtDrawResult SrtEngine::drawPrizes(QList<SrtPrize> &prizes, const SrtDrawOptions &o) {
    SrtDrawResult r;
    if (o.count < 1) {
        r.error = QStringLiteral("抽取数量必须 >= 1");
        return r;
    }

    int totalStock = 0;
    for (const SrtPrize &p : prizes)
        totalStock += p.remainingStock;
    if (o.count > totalStock) {
        r.error = QStringLiteral("库存不足（需要 %1 件，剩余 %2 件）").arg(o.count).arg(totalStock);
        return r;
    }

    auto *rng = QRandomGenerator::global();
    for (int k = 0; k < o.count; ++k) {
        QList<int> avail;
        for (int i = 0; i < prizes.size(); ++i)
            if (prizes[i].remainingStock > 0)
                avail.append(i);
        if (avail.isEmpty()) {
            r.items.clear();
            r.error = QStringLiteral("库存不足");
            return r;
        }

        double total = 0.0;
        for (int i : avail)
            total += prizes[i].weight;
        if (total <= 0.0) {
            // 所有剩余奖品的权重都是 0：按权重无法分配，直接报错而不是随机兜底
            r.items.clear();
            r.error = QStringLiteral("剩余奖品的权重均为 0，无法抽取");
            return r;
        }

        const double t = rng->generateDouble() * total;
        int pick = avail.last();
        double acc = 0.0;
        for (int i : avail) {
            acc += prizes[i].weight;
            if (t < acc) {
                pick = i;
                break;
            }
        }

        SrtPrize &p = prizes[pick];
        p.remainingStock--;

        SrtDrawItem item;
        item.entrantId = p.id;
        item.entrantName = p.name;
        item.finalWeight = p.weight;
        r.items.append(item);
    }

    r.ok = true;
    return r;
}

} // namespace srt