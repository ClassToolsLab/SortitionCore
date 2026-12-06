#ifndef SRTREGISTRY_H
#define SRTREGISTRY_H

#include "SrtExports.h"

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVariant>

namespace srt {

// 命名注册表：Sortition 的 7 个静态扩展点统一容器。
// 插件注册扩展 → 核心查询扩展。值以 QVariant 承载，
// 约定存指针类型（如 SrtAlgorithm*），跨 DLL 安全。
class SRT_EXPORT SrtRegistry {
public:
    SrtRegistry() = default;

    void registerObject(const QString &key, const QVariant &value);
    void unregister(const QString &key);

    QVariant lookup(const QString &key) const;
    QStringList keys() const;
    int count() const;
    bool contains(const QString &key) const;

private:
    QHash<QString, QVariant> m_entries;
};

} // namespace srt

#endif // SRTREGISTRY_H