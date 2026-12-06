#ifndef SRTSTORAGE_H
#define SRTSTORAGE_H

#include "SrtExports.h"
#include "SrtDomain.h"

#include <QString>
#include <QList>
#include <QJsonObject>

namespace srt {

// 会话/名单持久化（存储层）。
// 以单个 JSON 文件保存所有 Roster 档案与会话元信息，供宿主各插件共享。
// 属纯 QtCore 设计，可替换为数据库等其它后端。
class SRT_EXPORT SrtStore {
public:
    explicit SrtStore(QString filePath = QString());

    // 更换存储文件；宿主通常在 load()/save() 之前设置为插件数据目录下的文件
    void setFilePath(const QString &filePath) { m_filePath = filePath; }

    const QList<SrtRoster> &rosters() const { return m_rosters; }
    const QList<SrtSession> &sessions() const { return m_sessions; }
    const QList<SrtPrizeList> &prizeLists() const { return m_prizeLists; }
    const QList<SrtHistoryEntry> &history() const { return m_history; }

    void addHistory(const SrtHistoryEntry &e);
    void clearHistory();

    const SrtRoster *rosterById(const QString &id) const;
    const SrtSession *sessionById(const QString &id) const;
    const SrtPrizeList *prizeListById(const QString &id) const;
    // 按名字匹配档案（不存在则返回 -1）
    int rosterIndexByName(const QString &name) const;
    int prizeListIndexByName(const QString &name) const;

    // 会话历史：按 sessionId 过滤 / 清空 / 随会话删除一并清理
    QList<SrtHistoryEntry> historyForSession(const QString &sessionId) const;
    void clearHistoryForSession(const QString &sessionId);

    void upsertRoster(const SrtRoster &roster);
    void removeRoster(const QString &id);
    void upsertPrizeList(const SrtPrizeList &list);
    void removePrizeList(const QString &id);
    void upsertSession(const SrtSession &session);
    void removeSession(const QString &id);

    bool load();
    bool save() const;

    static QString defaultFilePath();

private:
    QString m_filePath;
    QList<SrtRoster> m_rosters;
    QList<SrtPrizeList> m_prizeLists;
    QList<SrtSession> m_sessions;
    QList<SrtHistoryEntry> m_history;
};

// JSON 序列化辅助（供存储层与导出共用）
SRT_EXPORT SrtEntrant entrantFromJson(const QJsonObject &obj);
SRT_EXPORT QJsonObject entrantToJson(const SrtEntrant &e);
SRT_EXPORT SrtRoster rosterFromJson(const QJsonObject &obj);
SRT_EXPORT QJsonObject rosterToJson(const SrtRoster &r);
SRT_EXPORT SrtPrize prizeFromJson(const QJsonObject &obj);
SRT_EXPORT QJsonObject prizeToJson(const SrtPrize &p);
SRT_EXPORT SrtPrizeList prizeListFromJson(const QJsonObject &obj);
SRT_EXPORT QJsonObject prizeListToJson(const SrtPrizeList &l);
SRT_EXPORT SrtSession sessionFromJson(const QJsonObject &obj);
SRT_EXPORT QJsonObject sessionToJson(const SrtSession &s);
SRT_EXPORT SrtHistoryEntry historyEntryFromJson(const QJsonObject &obj);
SRT_EXPORT QJsonObject historyEntryToJson(const SrtHistoryEntry &e);

} // namespace srt

#endif // SRTSTORAGE_H