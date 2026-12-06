#include "SortitionCore/SrtRegistry.h"

namespace srt {

void SrtRegistry::registerObject(const QString &key, const QVariant &value) {
    m_entries.insert(key, value);
}

void SrtRegistry::unregister(const QString &key) {
    m_entries.remove(key);
}

QVariant SrtRegistry::lookup(const QString &key) const {
    return m_entries.value(key);
}

QStringList SrtRegistry::keys() const {
    return m_entries.keys();
}

int SrtRegistry::count() const {
    return m_entries.count();
}

bool SrtRegistry::contains(const QString &key) const {
    return m_entries.contains(key);
}

} // namespace srt