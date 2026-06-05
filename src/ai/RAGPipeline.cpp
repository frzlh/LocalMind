#include "RAGPipeline.h"
#include "Retriever.h"
#include "PromptBuilder.h"
#include "LLMClient.h"
#include "../storage/HistoryRepository.h"
#include "../utils/Logger.h"
#include "../utils/ConfigManager.h"

namespace LocalMind {
namespace AI {

RAGPipeline::RAGPipeline(Retriever& retriever,
                         PromptBuilder& promptBuilder,
                         LLMClient& llmClient,
                         Storage::HistoryRepository& historyRepo,
                         QObject* parent)
    : QObject(parent)
    , m_retriever(retriever)
    , m_promptBuilder(promptBuilder)
    , m_llmClient(llmClient)
    , m_historyRepo(historyRepo)
{
    connect(&m_llmClient, &LLMClient::streamChunkReceived,
            this, &RAGPipeline::onStreamChunk);
    connect(&m_llmClient, &LLMClient::streamCompleted,
            this, &RAGPipeline::onStreamCompleted);
    connect(&m_llmClient, &LLMClient::errorOccurred,
            this, &RAGPipeline::onLLMError);
    connect(&m_llmClient, &LLMClient::responseReceived,
            this, &RAGPipeline::onResponseReceived);
}

void RAGPipeline::ask(const QString& question) {
    if (m_busy) {
        LOG_WARN("RAGPipeline: busy, ignoring question");
        emit errorOccurred("AI 正在处理上一个问题，请等待回复完成后再提问");
        return;
    }

    if (question.trimmed().isEmpty()) return;

    m_busy = true;
    emit busyChanged(true);
    m_currentQuestion = question;
    m_accumulatedAnswer.clear();
    m_contextFiles.clear();

    LOG_INFO(QStringLiteral("RAGPipeline: processing question: %1").arg(question));

    // 1. 检索相关文档
    auto& config = Utils::ConfigManager::instance();
    int topK = config.get("ai.topK", QVariant(5)).toInt();

    auto contextDocs = m_retriever.retrieve(question, topK);

    // 收集引用的文件名
    for (const auto& doc : contextDocs) {
        m_contextFiles.append(doc.first);
    }

    emit contextFilesReady(m_contextFiles);

    // 2. 构建 Prompt（有文档时附加上下文，无文档时纯对话）
    QList<QPair<QString, QString>> contextForPrompt;
    if (!contextDocs.isEmpty()) {
        contextForPrompt = contextDocs;
        LOG_INFO(QStringLiteral("RAGPipeline: found %1 relevant documents, building RAG prompt").arg(contextDocs.size()));
    } else {
        LOG_INFO("RAGPipeline: no relevant documents found, using pure chat mode");
    }

    auto messages = m_promptBuilder.buildRAGPrompt(question, contextForPrompt, m_chatHistory);

    // 3. 保存用户问题到历史
    Model::AIMessage userMsg;
    userMsg.role = Model::MessageRole::User;
    userMsg.content = question;
    userMsg.createdAt = QDateTime::currentDateTime();
    userMsg.contextFiles = m_contextFiles;
    m_chatHistory.append(userMsg);

    // 4. 调用LLM (流式)
    bool streamEnabled = config.get("ai.streamEnabled", QVariant(true)).toBool();
    if (streamEnabled) {
        m_llmClient.chatStream(messages);
    } else {
        m_llmClient.chat(messages);
    }
}

void RAGPipeline::cancel() {
    m_llmClient.cancel();
    m_busy = false;
    emit busyChanged(false);
}

void RAGPipeline::onStreamChunk(const QString& chunk) {
    m_accumulatedAnswer.append(chunk);
    emit streamChunk(chunk);
}

void RAGPipeline::onStreamCompleted() {
    // 防重入：如果已经不是 busy 状态，说明已经处理过了
    if (!m_busy) return;

    LOG_INFO(QStringLiteral("RAGPipeline: answer completed (%1 chars)").arg(m_accumulatedAnswer.length()));

    // 空响应告警
    if (m_accumulatedAnswer.isEmpty()) {
        LOG_WARN("RAGPipeline: received empty answer from LLM - possible API URL misconfiguration");
    }

    // 保存AI回答到历史（只在有内容时保存）
    if (!m_accumulatedAnswer.isEmpty()) {
        Model::AIMessage assistantMsg;
        assistantMsg.role = Model::MessageRole::Assistant;
        assistantMsg.content = m_accumulatedAnswer;
        assistantMsg.modelName = m_llmClient.modelName();
        assistantMsg.createdAt = QDateTime::currentDateTime();
        assistantMsg.contextFiles = m_contextFiles;
        m_chatHistory.append(assistantMsg);
    }

    // 限制历史长度
    int maxHistory = 50;
    while (m_chatHistory.size() > maxHistory) {
        m_chatHistory.removeFirst();
    }

    // 保存到数据库
    saveChatToHistory();

    emit answerCompleted(m_accumulatedAnswer);

    m_busy = false;
    emit busyChanged(false);
    m_currentQuestion.clear();
    m_accumulatedAnswer.clear();
}

void RAGPipeline::onResponseReceived(const QString& content) {
    // 非流式响应
    m_accumulatedAnswer = content;
    onStreamCompleted();
}

void RAGPipeline::onLLMError(const QString& error) {
    LOG_ERROR(QStringLiteral("RAGPipeline: LLM error - %1").arg(error));
    m_busy = false;
    emit busyChanged(false);
    emit errorOccurred(error);
}

void RAGPipeline::saveChatToHistory() {
    // 保存最后一条用户消息和AI消息（跳过空内容）
    for (int i = m_chatHistory.size() - 2; i < m_chatHistory.size(); ++i) {
        if (i >= 0) {
            const auto& msg = m_chatHistory[i];
            if (msg.content.isEmpty()) continue;
            // 确保必填字段不为空
            Model::AIMessage msgToSave = msg;
            if (msgToSave.modelName.isEmpty()) {
                msgToSave.modelName = "unknown";
            }
            if (!msgToSave.createdAt.isValid()) {
                msgToSave.createdAt = QDateTime::currentDateTime();
            }
            m_historyRepo.insertChatMessage(msgToSave);
        }
    }
}

QList<Model::AIMessage> RAGPipeline::getChatHistory(int limit) {
    return m_historyRepo.getChatHistory(limit);
}

void RAGPipeline::clearChatHistory() {
    m_chatHistory.clear();
    m_historyRepo.clearChatHistory();
    LOG_INFO("RAGPipeline: chat history cleared");
}

void RAGPipeline::clearCurrentContext() {
    m_chatHistory.clear();
    LOG_INFO("RAGPipeline: current context cleared");
}

} // namespace AI
} // namespace LocalMind
