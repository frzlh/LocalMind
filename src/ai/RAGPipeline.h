#ifndef LOCALMIND_AI_RAG_PIPELINE_H
#define LOCALMIND_AI_RAG_PIPELINE_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>

#include "../model/AIMessage.h"

namespace LocalMind {
namespace AI {
class Retriever;
class PromptBuilder;
class LLMClient;
}
namespace Storage { class HistoryRepository; }

namespace AI {

class RAGPipeline : public QObject {
    Q_OBJECT
public:
    RAGPipeline(Retriever& retriever,
                PromptBuilder& promptBuilder,
                LLMClient& llmClient,
                Storage::HistoryRepository& historyRepo,
                QObject* parent = nullptr);

    void ask(const QString& question);
    void cancel();

    QList<Model::AIMessage> getChatHistory(int limit = 50);
    void clearChatHistory();
    void clearCurrentContext();

    bool isBusy() const { return m_busy; }

signals:
    void streamChunk(const QString& chunk);
    void answerCompleted(const QString& fullAnswer);
    void contextFilesReady(const QStringList& files);
    void errorOccurred(const QString& message);
    void busyChanged(bool busy);

private slots:
    void onStreamChunk(const QString& chunk);
    void onStreamCompleted();
    void onLLMError(const QString& error);
    void onResponseReceived(const QString& content);

private:
    void saveChatToHistory();

    Retriever& m_retriever;
    PromptBuilder& m_promptBuilder;
    LLMClient& m_llmClient;
    Storage::HistoryRepository& m_historyRepo;

    QList<Model::AIMessage> m_chatHistory;
    QString m_currentQuestion;
    QString m_accumulatedAnswer;
    QStringList m_contextFiles;
    bool m_busy = false;
};

} // namespace AI
} // namespace LocalMind

#endif // LOCALMIND_AI_RAG_PIPELINE_H
