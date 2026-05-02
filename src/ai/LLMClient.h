#ifndef LOCALMIND_AI_LLM_CLIENT_H
#define LOCALMIND_AI_LLM_CLIENT_H

#include <QObject>
#include <QString>
#include <QList>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QPointer>

#include "../model/AIMessage.h"

namespace LocalMind {
namespace AI {

class LLMClient : public QObject {
    Q_OBJECT
public:
    explicit LLMClient(QObject* parent = nullptr);
    ~LLMClient();

    void chat(const QList<Model::AIMessage>& messages);
    void chatStream(const QList<Model::AIMessage>& messages);
    void cancel();
    void testConnection();

    void setApiUrl(const QString& url) { m_apiUrl = url; }
    void setApiKey(const QString& key) { m_apiKey = key; }
    void setModel(const QString& model) { m_model = model; }
    void setTimeout(int seconds) { m_timeout = seconds; }

    QString apiUrl() const { return m_apiUrl; }
    QString modelName() const { return m_model; }
    bool isBusy() const { return m_busy; }

signals:
    void responseReceived(const QString& content);
    void streamChunkReceived(const QString& chunk);
    void streamCompleted();
    void errorOccurred(const QString& error);
    void connectionTestResult(bool success, const QString& message);

private:
    void performRequest(const QList<Model::AIMessage>& messages, bool stream);
    QNetworkReply* createPostRequest(const QJsonObject& body);
    QJsonArray buildMessages(const QList<Model::AIMessage>& msgs);
    void handleStreamResponse(QNetworkReply* reply);
    void handleNormalResponse(QNetworkReply* reply);
    void abortCurrentReply();

    QNetworkAccessManager* m_networkMgr;
    QString m_apiUrl;
    QString m_apiKey;
    QString m_model;
    int m_timeout = 60;
    QPointer<QNetworkReply> m_currentReply;
    bool m_busy = false;

    // 超时标记：区分超时取消和用户主动取消
    bool m_timedOut = false;

    // 429 单次延迟重试
    bool m_retrying = false;
    QList<Model::AIMessage> m_lastMessages;
    bool m_lastStream = false;
};

} // namespace AI
} // namespace LocalMind

#endif // LOCALMIND_AI_LLM_CLIENT_H
