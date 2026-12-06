#ifndef SRTDOMAIN_H
#define SRTDOMAIN_H

#include <QString>
#include <QStringList>
#include <QList>
#include <QHash>

namespace srt {

// 参与人（名单中的一条记录）
struct SrtEntrant {
    QString id;              // 稳定唯一标识（RecordId）
    QString name;            // 显示名
    QString group;           // 分组标识（用于分组抽取的视觉划分）
    QStringList tags;        // 标签（性别 / 部门等，预留给名单过滤与分组）
    double baseWeight = 1.0; // 手动基准权重（默认 1.0）
};

// 名单档案（独立于会话存储，可被多个会话引用）
struct SrtRoster {
    QString id;
    QString name;
    QList<SrtEntrant> entrants;
};

// 奖品（库存抽取）：带初始库存与剩余库存，按权重抽取并扣减
struct SrtPrize {
    QString id;
    QString name;
    double weight = 1.0;      // 抽取权重
    int initialStock = 1;     // 初始库存
    int remainingStock = 1;   // 剩余库存（抽取时递减）
};

// 奖品清单档案（独立于会话全局共享；可多份，类似名单档案）
struct SrtPrizeList {
    QString id;
    QString name;
    QList<SrtPrize> prizes;
};

// 抽取模式
enum class SrtMode {
    Random,     // 随机（可重复抽取）
    Fair,       // 公平（每人被抽中一次后才进入下一轮，自动重置）
    Weighted,   // 加权（按 baseWeight × 动态公平权重）
    Inventory,  // 库存（抽取奖品，扣减库存）
    Group,      // 分组（抽取 count 人后按 perGroup 切分为若干组）
    Portion     // 分份（总数按最小单位均分，不使用名单）
};

// 视图模式（会话级）：简洁 / 正常 / 高级
enum class SrtViewMode {
    Simple,   // 仅结果区
    Normal,   // + 左侧名单栏
    Advanced  // + 底部历史/统计
};

inline QString modeToString(SrtMode m) {
    switch (m) {
    case SrtMode::Random:    return QStringLiteral("random");
    case SrtMode::Fair:      return QStringLiteral("fair");
    case SrtMode::Weighted:  return QStringLiteral("weighted");
    case SrtMode::Inventory: return QStringLiteral("inventory");
    case SrtMode::Group:     return QStringLiteral("group");
    case SrtMode::Portion:   return QStringLiteral("portion");
    }
    return QStringLiteral("random");
}

inline SrtMode modeFromString(const QString &s, SrtMode dflt = SrtMode::Random) {
    if (s == QLatin1String("random"))    return SrtMode::Random;
    if (s == QLatin1String("fair"))      return SrtMode::Fair;
    if (s == QLatin1String("weighted"))  return SrtMode::Weighted;
    if (s == QLatin1String("inventory")) return SrtMode::Inventory;
    if (s == QLatin1String("group"))     return SrtMode::Group;
    if (s == QLatin1String("portion"))   return SrtMode::Portion;
    return dflt;
}

inline QString modeDisplayName(SrtMode m) {
    switch (m) {
    case SrtMode::Random:    return QStringLiteral("随机");
    case SrtMode::Fair:      return QStringLiteral("公平");
    case SrtMode::Weighted:  return QStringLiteral("加权");
    case SrtMode::Inventory: return QStringLiteral("库存");
    case SrtMode::Group:     return QStringLiteral("分组");
    case SrtMode::Portion:   return QStringLiteral("分份");
    }
    return QStringLiteral("随机");
}

inline QString viewModeToString(SrtViewMode m) {
    switch (m) {
    case SrtViewMode::Simple:   return QStringLiteral("simple");
    case SrtViewMode::Advanced: return QStringLiteral("advanced");
    case SrtViewMode::Normal:   break;
    }
    return QStringLiteral("normal");
}

inline SrtViewMode viewModeFromString(const QString &s, SrtViewMode dflt = SrtViewMode::Normal) {
    if (s == QLatin1String("simple"))   return SrtViewMode::Simple;
    if (s == QLatin1String("normal"))   return SrtViewMode::Normal;
    if (s == QLatin1String("advanced")) return SrtViewMode::Advanced;
    return dflt;
}

// 抽取选项（一次抽取的输入参数）
struct SrtDrawOptions {
    SrtMode mode = SrtMode::Random;
    int count = 1;                 // 抽取人数 / 奖品数量
    bool withReplacement = false;  // 有放回（随机 / 加权模式有效）
    // 加权开关（随机 / 公平两个模式的共同参数，不再是独立模式）：
    //   随机 + 加权 -> 按权重抽取（等价于原 Weighted 模式）
    //   公平 + 加权 -> 轮次去重的前提下，在本轮剩余人选中按权重选取
    bool weighted = false;
    // 加权是否叠加动态公平衰减：true = 动态权重（baseWeight × 1/(1+中签次数)），
    // false = 固定权重（仅用 baseWeight，不随中签次数变化）
    bool dynamicWeight = true;
    // 分组抽取：perGroup 为每组人数上限，共抽 count 人；组数 = ceil(count/perGroup)，
    // 最后一组是多出来的人组成的不足额小组
    int perGroup = 0;
    bool roundBased = false;         // 分组抽取按轮次去重（公平轮转），否则一次性打乱切分
};

// 抽取产生的一条结果
struct SrtDrawItem {
    QString entrantId;
    QString entrantName;
    QString group;
    double finalWeight = 0.0; // 最终参与权重 = baseWeight × 动态公平权重
};

// 一次抽取的结果
struct SrtDrawResult {
    bool ok = false;
    QString error;
    QList<SrtDrawItem> items;   // 平铺结果（按抽取顺序）
    QList<QStringList> groups;  // 分组抽取：每个子表为同组参与者姓名
};

// 会话：管理一组名单与抽取模式，数据独立持久化
struct SrtSession {
    QString id;
    QString name;
    QStringList rosterIds;    // 引用的名单档案（当前仅使用首个为主名单）
    QString mode;             // 抽取模式：random / fair（加权、分组已降级为下面的开关）
    int drawCount = 0;        // 会话级抽取偏好：抽取人数（0=未设置，沿用界面默认）
    int perGroup = 0;         // 分组开关开启时每组人数
    bool weighted = false;    // 加权开关（随机 / 公平模式共用）
    bool grouped = false;     // 分组开关（仅影响结果呈现，抽取仍为随机 / 公平）
    bool withReplacement = false; // 加权：有放回
    bool dynamicWeight = true;    // 加权是否叠加动态公平衰减（false = 固定权重）

    // --- 会话级 UI / 引擎状态（兼容旧 JSON，缺失取默认值）---
    QString viewMode = QStringLiteral("normal"); // SrtViewMode 的字符串形式
    bool pinned = false;                          // 置顶（标签排到最前）
    QStringList fairRemaining;                    // 本轮尚未抽中的 entrantId（重启恢复公平轮次）
    QHash<QString, int> drawCounts;               // entrantId -> 累计抽取次数（动态权重）
    QString createdAt;                            // Qt::ISODateWithMs
    QString updatedAt;                            // Qt::ISODateWithMs
};

// 历史记录：一次抽取一条（同一批次的参与人合并到列表中），
// 相比“每人一条”大幅压缩体积，但仍不限制批次数量。
struct SrtHistoryEntry {
    QString id;                 // 一次抽取的批次号
    QString sessionId;          // 所属会话（空串=旧数据/全局条目）
    QString rosterId;           // 所属名单（RecordId）
    QStringList entrantIds;     // 本批参与人（RecordId，与名字一一对应）
    QStringList entrantNames;   // 本批显示名快照（来源已删时仍可读）
    QString mode;               // 抽取模式
    QString when;               // 时间戳快照
};

} // namespace srt

#endif // SRTDOMAIN_H