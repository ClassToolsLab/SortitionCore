#include "SortitionCore/SrtStorage.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QSaveFile>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <algorithm>

namespace srt {

SrtStore::SrtStore(QString filePath)
    : m_filePath(filePath.isEmpty() ? defaultFilePath() : std::move(filePath)) {}

QString SrtStore::defaultFilePath() {
    const QString dir =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return dir + QStringLiteral("/sortition_store.json");
}

const SrtRoster *SrtStore::rosterById(const QString &id) const {
    for (const SrtRoster &r : m_rosters)
        if (r.id == id)
            return &r;
    return nullptr;
}

int SrtStore::rosterIndexByName(const QString &name) const {
    for (int i = 0; i < m_rosters.size(); ++i)
        if (m_rosters.at(i).name == name)
            return i;
    return -1;
}

const SrtSession *SrtStore::sessionById(const QString &id) const {
    for (const SrtSession &s : m_sessions)
        if (s.id == id)
            return &s;
    return nullptr;
}

const SrtPrizeList *SrtStore::prizeListById(const QString &id) const {
    for (const SrtPrizeList &l : m_prizeLists)
        if (l.id == id)
            return &l;
    return nullptr;
}

int SrtStore::prizeListIndexByName(const QString &name) const {
    for (int i = 0; i < m_prizeLists.size(); ++i)
        if (m_prizeLists.at(i).name == name)
            return i;
    return -1;
}

QList<SrtHistoryEntry> SrtStore::historyForSession(const QString &sessionId) const {
    QList<SrtHistoryEntry> out;
    if (sessionId.isEmpty())
        return out;
    for (const SrtHistoryEntry &e : m_history)
        if (e.sessionId == sessionId)
            out.append(e);
    return out;
}

void SrtStore::clearHistoryForSession(const QString &sessionId) {
    if (sessionId.isEmpty())
        return;
    m_history.erase(std::remove_if(m_history.begin(), m_history.end(),
                                   [&](const SrtHistoryEntry &e) { return e.sessionId == sessionId; }),
                    m_history.end());
}

void SrtStore::upsertRoster(const SrtRoster &roster) {
    for (int i = 0; i < m_rosters.size(); ++i) {
        if (m_rosters[i].id == roster.id) {
            m_rosters[i] = roster;
            return;
        }
    }
    m_rosters.append(roster);
}

void SrtStore::removeRoster(const QString &id) {
    m_rosters.erase(std::remove_if(m_rosters.begin(), m_rosters.end(),
                                   [&](const SrtRoster &r) { return r.id == id; }),
                    m_rosters.end());
}

void SrtStore::upsertPrizeList(const SrtPrizeList &list) {
    for (int i = 0; i < m_prizeLists.size(); ++i) {
        if (m_prizeLists[i].id == list.id) {
            m_prizeLists[i] = list;
            return;
        }
    }
    m_prizeLists.append(list);
}

void SrtStore::removePrizeList(const QString &id) {
    m_prizeLists.erase(std::remove_if(m_prizeLists.begin(), m_prizeLists.end(),
                                      [&](const SrtPrizeList &l) { return l.id == id; }),
                       m_prizeLists.end());
}

void SrtStore::upsertSession(const SrtSession &session) {
    for (int i = 0; i < m_sessions.size(); ++i) {
        if (m_sessions[i].id == session.id) {
            m_sessions[i] = session;
            return;
        }
    }
    m_sessions.append(session);
}

void SrtStore::removeSession(const QString &id) {
    m_sessions.erase(std::remove_if(m_sessions.begin(), m_sessions.end(),
                                    [&](const SrtSession &s) { return s.id == id; }),
                     m_sessions.end());
    clearHistoryForSession(id);
}

void SrtStore::addHistory(const SrtHistoryEntry &e) {
    // 只追加、不裁剪：一次抽取只存一条（参与人合并在 entrantNames 内），
    // 批次数量不设上限，历史不会凭空消失。
    m_history.append(e);
}

void SrtStore::clearHistory() {
    m_history.clear();
}

QJsonObject entrantToJson(const SrtEntrant &e) {
    QJsonObject o;
    o[QStringLiteral("id")] = e.id;
    o[QStringLiteral("name")] = e.name;
    o[QStringLiteral("group")] = e.group;
    o[QStringLiteral("tags")] = QJsonArray::fromStringList(e.tags);
    o[QStringLiteral("weight")] = e.baseWeight;
    return o;
}

SrtEntrant entrantFromJson(const QJsonObject &o) {
    SrtEntrant e;
    e.id = o.value(QStringLiteral("id")).toString();
    e.name = o.value(QStringLiteral("name")).toString();
    e.group = o.value(QStringLiteral("group")).toString();
    for (const QJsonValue &v : o.value(QStringLiteral("tags")).toArray())
        e.tags.append(v.toString());
    e.baseWeight = o.value(QStringLiteral("weight")).toDouble(1.0);
    return e;
}

QJsonObject rosterToJson(const SrtRoster &r) {
    QJsonObject o;
    o[QStringLiteral("id")] = r.id;
    o[QStringLiteral("name")] = r.name;
    QJsonArray arr;
    for (const SrtEntrant &e : r.entrants)
        arr.append(entrantToJson(e));
    o[QStringLiteral("entrants")] = arr;
    return o;
}

SrtRoster rosterFromJson(const QJsonObject &o) {
    SrtRoster r;
    r.id = o.value(QStringLiteral("id")).toString();
    r.name = o.value(QStringLiteral("name")).toString();
    for (const QJsonValue &v : o.value(QStringLiteral("entrants")).toArray())
        r.entrants.append(entrantFromJson(v.toObject()));
    return r;
}

QJsonObject prizeToJson(const SrtPrize &p) {
    QJsonObject o;
    o[QStringLiteral("id")] = p.id;
    o[QStringLiteral("name")] = p.name;
    o[QStringLiteral("weight")] = p.weight;
    o[QStringLiteral("initialStock")] = p.initialStock;
    o[QStringLiteral("remainingStock")] = p.remainingStock;
    return o;
}

SrtPrize prizeFromJson(const QJsonObject &o) {
    SrtPrize p;
    p.id = o.value(QStringLiteral("id")).toString();
    p.name = o.value(QStringLiteral("name")).toString();
    p.weight = o.value(QStringLiteral("weight")).toDouble(1.0);
    p.initialStock = o.value(QStringLiteral("initialStock")).toInt(1);
    p.remainingStock = o.value(QStringLiteral("remainingStock")).toInt(p.initialStock);
    return p;
}

QJsonObject prizeListToJson(const SrtPrizeList &l) {
    QJsonObject o;
    o[QStringLiteral("id")] = l.id;
    o[QStringLiteral("name")] = l.name;
    QJsonArray arr;
    for (const SrtPrize &p : l.prizes)
        arr.append(prizeToJson(p));
    o[QStringLiteral("prizes")] = arr;
    return o;
}

SrtPrizeList prizeListFromJson(const QJsonObject &o) {
    SrtPrizeList l;
    l.id = o.value(QStringLiteral("id")).toString();
    l.name = o.value(QStringLiteral("name")).toString();
    for (const QJsonValue &v : o.value(QStringLiteral("prizes")).toArray())
        l.prizes.append(prizeFromJson(v.toObject()));
    return l;
}

QJsonObject sessionToJson(const SrtSession &s) {
    QJsonObject o;
    o[QStringLiteral("id")] = s.id;
    o[QStringLiteral("name")] = s.name;
    o[QStringLiteral("rosterIds")] = QJsonArray::fromStringList(s.rosterIds);
    o[QStringLiteral("mode")] = s.mode;
    o[QStringLiteral("drawCount")] = s.drawCount;
    o[QStringLiteral("perGroup")] = s.perGroup;
    o[QStringLiteral("weighted")] = s.weighted;
    o[QStringLiteral("grouped")] = s.grouped;
    o[QStringLiteral("withReplacement")] = s.withReplacement;
    o[QStringLiteral("dynamicWeight")] = s.dynamicWeight;
    o[QStringLiteral("viewMode")] = s.viewMode;
    o[QStringLiteral("pinned")] = s.pinned;
    o[QStringLiteral("fairRemaining")] = QJsonArray::fromStringList(s.fairRemaining);
    // drawCounts 按键排序后写入，保证文件 diff 稳定
    QJsonObject counts;
    QStringList ids = s.drawCounts.keys();
    std::sort(ids.begin(), ids.end());
    for (const QString &id : ids)
        counts[id] = s.drawCounts.value(id);
    o[QStringLiteral("drawCounts")] = counts;
    o[QStringLiteral("createdAt")] = s.createdAt;
    o[QStringLiteral("updatedAt")] = s.updatedAt;
    return o;
}

SrtSession sessionFromJson(const QJsonObject &o) {
    SrtSession s;
    s.id = o.value(QStringLiteral("id")).toString();
    s.name = o.value(QStringLiteral("name")).toString();
    for (const QJsonValue &v : o.value(QStringLiteral("rosterIds")).toArray())
        s.rosterIds.append(v.toString());
    s.mode = o.value(QStringLiteral("mode")).toString();
    s.drawCount = o.value(QStringLiteral("drawCount")).toInt();
    s.perGroup = o.value(QStringLiteral("perGroup")).toInt();
    s.weighted = o.value(QStringLiteral("weighted")).toBool(false);
    s.grouped = o.value(QStringLiteral("grouped")).toBool(false);
    s.withReplacement = o.value(QStringLiteral("withReplacement")).toBool(false);
    // 旧数据缺省为动态权重，保持既有行为
    s.dynamicWeight = o.value(QStringLiteral("dynamicWeight")).toBool(true);
    s.viewMode = o.value(QStringLiteral("viewMode")).toString(QStringLiteral("normal"));
    s.pinned = o.value(QStringLiteral("pinned")).toBool(false);
    for (const QJsonValue &v : o.value(QStringLiteral("fairRemaining")).toArray())
        s.fairRemaining.append(v.toString());
    const QJsonObject counts = o.value(QStringLiteral("drawCounts")).toObject();
    for (auto it = counts.constBegin(); it != counts.constEnd(); ++it)
        s.drawCounts.insert(it.key(), it.value().toInt());
    s.createdAt = o.value(QStringLiteral("createdAt")).toString();
    s.updatedAt = o.value(QStringLiteral("updatedAt")).toString();
    return s;
}

QJsonObject historyEntryToJson(const SrtHistoryEntry &e) {
    QJsonObject o;
    o[QStringLiteral("id")] = e.id;
    o[QStringLiteral("sessionId")] = e.sessionId;
    o[QStringLiteral("rosterId")] = e.rosterId;
    o[QStringLiteral("entrantIds")] = QJsonArray::fromStringList(e.entrantIds);
    o[QStringLiteral("entrantNames")] = QJsonArray::fromStringList(e.entrantNames);
    o[QStringLiteral("mode")] = e.mode;
    o[QStringLiteral("when")] = e.when;
    return o;
}

SrtHistoryEntry historyEntryFromJson(const QJsonObject &o) {
    SrtHistoryEntry e;
    e.id = o.value(QStringLiteral("id")).toString();
    e.sessionId = o.value(QStringLiteral("sessionId")).toString();
    e.rosterId = o.value(QStringLiteral("rosterId")).toString();
    for (const QJsonValue &v : o.value(QStringLiteral("entrantIds")).toArray())
        e.entrantIds.append(v.toString());
    for (const QJsonValue &v : o.value(QStringLiteral("entrantNames")).toArray())
        e.entrantNames.append(v.toString());
    e.mode = o.value(QStringLiteral("mode")).toString();
    e.when = o.value(QStringLiteral("when")).toString();
    return e;
}

bool SrtStore::load() {
    QFile f(m_filePath);
    if (!f.open(QIODevice::ReadOnly))
        return false;

    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    // 文件损坏（空文件或非法 JSON）时保留内存中的现有数据，避免下一次保存把
    // 磁盘上的旧内容彻底覆盖成空档案。
    if (doc.isNull() || !doc.isObject())
        return false;
    const QJsonObject root = doc.object();

    m_rosters.clear();
    for (const QJsonValue &v : root.value(QStringLiteral("rosters")).toArray())
        m_rosters.append(rosterFromJson(v.toObject()));

    m_prizeLists.clear();
    for (const QJsonValue &v : root.value(QStringLiteral("prizeLists")).toArray())
        m_prizeLists.append(prizeListFromJson(v.toObject()));

    m_sessions.clear();
    for (const QJsonValue &v : root.value(QStringLiteral("sessions")).toArray())
        m_sessions.append(sessionFromJson(v.toObject()));

    m_history.clear();
    for (const QJsonValue &v : root.value(QStringLiteral("history")).toArray())
        m_history.append(historyEntryFromJson(v.toObject()));
    return true;
}

bool SrtStore::save() const {
    QJsonObject root;
    QJsonArray rosters;
    for (const SrtRoster &r : m_rosters)
        rosters.append(rosterToJson(r));
    root[QStringLiteral("rosters")] = rosters;

    QJsonArray prizeLists;
    for (const SrtPrizeList &l : m_prizeLists)
        prizeLists.append(prizeListToJson(l));
    root[QStringLiteral("prizeLists")] = prizeLists;

    QJsonArray sessions;
    for (const SrtSession &s : m_sessions)
        sessions.append(sessionToJson(s));
    root[QStringLiteral("sessions")] = sessions;

    QJsonArray history;
    for (const SrtHistoryEntry &e : m_history)
        history.append(historyEntryToJson(e));
    root[QStringLiteral("history")] = history;

    QDir().mkpath(QFileInfo(m_filePath).absolutePath());
    // 原子写入：先写临时文件再整体替换，避免写到一半崩溃时把档案写坏
    QSaveFile f(m_filePath);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return f.commit();
}

} // namespace srt