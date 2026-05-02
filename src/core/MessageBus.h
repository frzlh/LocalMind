#ifndef LOCALMIND_CORE_MESSAGE_BUS_H
#define LOCALMIND_CORE_MESSAGE_BUS_H

#include <QObject>
#include <QVariantMap>
#include <QString>

namespace LocalMind {
namespace Core {

enum class MessageType {
    ScanStarted,
    ScanProgress,
    ScanCompleted,
    ScanFailed,
    IndexBuildStarted,
    IndexBuildProgress,
    IndexBuildCompleted,
    IndexUpdated,
    SearchStarted,
    SearchCompleted,
    AIQueryStarted,
    AIResponsePartial,
    AIResponseCompleted,
    AIError,
    DirectoryAdded,
    DirectoryRemoved,
    DirectoryUpdated,
    Error,
    Info,
    ConfigChanged
};

class MessageBus : public QObject {
    Q_OBJECT
public:
    static MessageBus& instance();

    void publish(MessageType type, const QVariantMap& data = QVariantMap());

signals:
    void messagePublished(LocalMind::Core::MessageType type, QVariantMap data);

private:
    MessageBus() = default;
    MessageBus(const MessageBus&) = delete;
    MessageBus& operator=(const MessageBus&) = delete;
};

} // namespace Core
} // namespace LocalMind

#endif // LOCALMIND_CORE_MESSAGE_BUS_H
