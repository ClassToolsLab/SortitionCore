#ifndef SRTALGORITHM_H
#define SRTALGORITHM_H

#include <QMetaType>
#include <QString>

namespace srt {

// 所有可插件化算法的纯虚基类。
// 刻意不继承 QObject：SortitionCore 会被多个插件 DLL 静态链接，
// 若使用 Q_OBJECT 会导致元对象跨 DLL 重复实例，qobject_cast 失效。
// 跨插件通过 SrtAlgorithm* 指针传递（见 Q_DECLARE_METATYPE）。
class SrtAlgorithm {
public:
    virtual ~SrtAlgorithm() = default;

    virtual QString name() const = 0;
    virtual QString description() const { return QString(); }
};

} // namespace srt

Q_DECLARE_METATYPE(srt::SrtAlgorithm *)

#endif // SRTALGORITHM_H