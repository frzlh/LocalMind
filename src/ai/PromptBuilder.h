#ifndef LOCALMIND_AI_PROMPT_BUILDER_H
#define LOCALMIND_AI_PROMPT_BUILDER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include <QPair>

#include "../model/AIMessage.h"

namespace LocalMind {

namespace AI {

class PromptBuilder : public QObject {
    Q_OBJECT
public:
    explicit PromptBuilder(QObject* parent = nullptr);

    QList<Model::AIMessage> buildRAGPrompt(
        const QString& question,
        const QList<QPair<QString, QString>>& context,
        const QList<Model::AIMessage>& chatHistory);

    QString buildSystemPrompt() const;
    void setSystemPrompt(const QString& prompt);

private:
    QString m_systemPrompt;
};

} // namespace AI
} // namespace LocalMind

#endif // LOCALMIND_AI_PROMPT_BUILDER_H
