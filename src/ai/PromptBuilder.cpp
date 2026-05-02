#include "PromptBuilder.h"
#include "../model/AIMessage.h"
#include "../utils/Logger.h"

namespace LocalMind {
namespace AI {

PromptBuilder::PromptBuilder(QObject* parent)
    : QObject(parent)
    , m_systemPrompt("你是 LocalMind 知识库助手。根据提供的上下文文档回答用户问题。"
                     "如果上下文中没有相关信息，请如实告知。")
{
}

QList<Model::AIMessage> PromptBuilder::buildRAGPrompt(
    const QString& question,
    const QList<QPair<QString, QString>>& context,
    const QList<Model::AIMessage>& chatHistory)
{
    QList<Model::AIMessage> messages;

    // 系统提示
    Model::AIMessage systemMsg;
    systemMsg.role = Model::MessageRole::System;
    QString sysPrompt = m_systemPrompt;
    if (!context.isEmpty()) {
        sysPrompt += "\n\n参考文档：\n";

        // 限制总 context 长度，避免 prompt 过大导致 API 超时
        // 免费模型对大 prompt 很敏感，严格控制上下文量
        const int maxTotalContextChars = 3000;
        const int maxPerDocChars = 800;
        int usedChars = 0;

        for (int i = 0; i < context.size() && i < 10; ++i) {
            int remaining = maxTotalContextChars - usedChars;
            if (remaining <= 100) break; // 留 100 字符余量

            int excerptLen = qMin(maxPerDocChars, remaining);
            QString content = context[i].second.left(excerptLen);

            // 标记截断
            if (context[i].second.length() > excerptLen) {
                content += "...(内容已截断)";
            }

            QString entry = QString("---\n%1:\n%2\n").arg(context[i].first).arg(content);
            sysPrompt += entry;
            usedChars += entry.length();
        }
    }
    systemMsg.content = sysPrompt;
    messages.append(systemMsg);

    // 聊天历史（最近5轮）
    int start = qMax(0, chatHistory.size() - 10);
    for (int i = start; i < chatHistory.size(); ++i) {
        messages.append(chatHistory[i]);
    }

    // 用户问题
    Model::AIMessage userMsg;
    userMsg.role = Model::MessageRole::User;
    userMsg.content = question;
    messages.append(userMsg);

    LOG_INFO(QString("PromptBuilder: built prompt with %1 context docs, %2 history messages")
             .arg(context.size()).arg(chatHistory.size()));
    return messages;
}

QString PromptBuilder::buildSystemPrompt() const
{
    return m_systemPrompt;
}

void PromptBuilder::setSystemPrompt(const QString& prompt)
{
    m_systemPrompt = prompt;
}

} // namespace AI
} // namespace LocalMind
