#ifndef LOCALMIND_AI_MESSAGE_H
#define LOCALMIND_AI_MESSAGE_H

#include <QString>
#include <QStringList>
#include <QDateTime>

namespace LocalMind {
namespace Model {

enum class MessageRole { System = 0, User = 1, Assistant = 2 };

struct AIMessage {
    int id = -1;
    MessageRole role = MessageRole::User;
    QString content;
    QStringList contextFiles;
    QString modelName;
    QDateTime createdAt;
    bool isError = false; // 错误消息标记

    bool isUser() const { return role == MessageRole::User; }
    bool isAssistant() const { return role == MessageRole::Assistant; }
    bool isSystem() const { return role == MessageRole::System; }
};

} // namespace Model
} // namespace LocalMind

#endif // LOCALMIND_AI_MESSAGE_H
