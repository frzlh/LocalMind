#include "MessageBus.h"
#include "../utils/Logger.h"

namespace LocalMind {
namespace Core {

MessageBus& MessageBus::instance() {
    static MessageBus instance;
    return instance;
}

void MessageBus::publish(MessageType type, const QVariantMap& data) {
    LOG_DEBUG(QStringLiteral("MessageBus: publishing message type=%1").arg(static_cast<int>(type)));
    emit messagePublished(type, data);
}

} // namespace Core
} // namespace LocalMind
