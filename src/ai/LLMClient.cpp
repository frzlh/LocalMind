#include "LLMClient.h"
#include "../utils/Logger.h"
#include "../utils/ConfigManager.h"

#include <QUrl>
#include <QNetworkRequest>
#include <QSslConfiguration>
#include <QTimer>

namespace LocalMind {
namespace AI {

LLMClient::LLMClient(QObject* parent)
    : QObject(parent)
    , m_networkMgr(new QNetworkAccessManager(this))
{
    // 从配置加载
    auto& config = Utils::ConfigManager::instance();
    m_apiUrl = config.get("ai.apiUrl", QVariant("https://api.openai.com/v1/chat/completions")).toString();
    m_apiKey = config.get("ai.apiKey", QVariant("")).toString();
    m_model = config.get("ai.modelName", QVariant("gpt-3.5-turbo")).toString();
    m_timeout = config.get("ai.timeout", QVariant(60)).toInt();
}

LLMClient::~LLMClient() {
    cancel();
}

QJsonArray LLMClient::buildMessages(const QList<Model::AIMessage>& msgs) {
    QJsonArray arr;
    for (const auto& msg : msgs) {
        QJsonObject obj;
        if (msg.isSystem()) {
            obj["role"] = "system";
        } else if (msg.isUser()) {
            obj["role"] = "user";
        } else {
            obj["role"] = "assistant";
        }
        obj["content"] = msg.content;
        arr.append(obj);
    }
    return arr;
}

QNetworkReply* LLMClient::createPostRequest(const QJsonObject& body) {
    QUrl url(m_apiUrl);
    if (!url.isValid()) {
        LOG_ERROR(QStringLiteral("LLMClient: invalid API URL '%1'").arg(m_apiUrl));
        return nullptr;
    }

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", QString("Bearer %1").arg(m_apiKey).toUtf8());

    // Qt 5.12 不支持 setTransferTimeout，使用 QTimer 实现超时
    QSslConfiguration ssl = QSslConfiguration::defaultConfiguration();
    ssl.setPeerVerifyMode(QSslSocket::AutoVerifyPeer);
    request.setSslConfiguration(ssl);

    QJsonDocument doc(body);
    QByteArray data = doc.toJson(QJsonDocument::Compact);

    LOG_INFO(QStringLiteral("LLMClient: sending request to %1 (model=%2, body_size=%3)")
             .arg(m_apiUrl, m_model).arg(data.size()));

    return m_networkMgr->post(request, data);
}

void LLMClient::chat(const QList<Model::AIMessage>& messages) {
    performRequest(messages, false);
}

void LLMClient::chatStream(const QList<Model::AIMessage>& messages) {
    performRequest(messages, true);
}

void LLMClient::performRequest(const QList<Model::AIMessage>& messages, bool stream) {
    if (m_busy) {
        LOG_WARN("LLMClient: already busy, ignoring request");
        emit errorOccurred("AI 正在处理上一个请求，请稍后再试");
        return;
    }

    if (m_apiKey.isEmpty()) {
        emit errorOccurred("API Key 未配置，请在设置中填写");
        return;
    }

    m_busy = true;
    m_timedOut = false;
    m_retrying = false;

    // 保存请求参数，用于 429 重试
    m_lastMessages = messages;
    m_lastStream = stream;

    QJsonObject body;
    body["model"] = m_model;
    body["messages"] = buildMessages(messages);
    body["stream"] = stream;

    auto& config = Utils::ConfigManager::instance();
    double temperature = config.get("ai.temperature", QVariant(0.7)).toDouble();
    body["temperature"] = temperature;

    int maxTokens = config.get("ai.maxTokens", QVariant(2048)).toInt();
    if (maxTokens > 0) {
        body["max_tokens"] = maxTokens;
    }

    QNetworkReply* reply = createPostRequest(body);
    if (!reply) {
        m_busy = false;
        emit errorOccurred("无法创建网络请求，请检查API地址");
        return;
    }

    m_currentReply = reply;

    // 超时保护：防止 m_busy 永久为 true
    QPointer<QNetworkReply> safeReply(reply);
    QTimer::singleShot((m_timeout + 10) * 1000, this, [this, safeReply]() {
        if (safeReply && safeReply->isRunning()) {
            LOG_WARN("LLMClient: request timed out, aborting");
            m_timedOut = true;
            safeReply->abort();
            m_busy = false;
            emit errorOccurred("请求超时，请检查网络连接或增加超时时间");
        }
    });

    if (stream) {
        handleStreamResponse(reply);
    } else {
        handleNormalResponse(reply);
    }
}

void LLMClient::handleNormalResponse(QNetworkReply* reply) {
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        // 超时取消：已由超时 timer 触发了 errorOccurred，不再重复
        if (m_timedOut) {
            m_timedOut = false;
            return;
        }

        if (reply->error() != QNetworkReply::NoError) {
            int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            QString errorMsg;

            if (statusCode == 401) {
                errorMsg = "API Key 无效，请在设置中检查";
            } else if (statusCode == 429) {
                errorMsg = "请求频率过高，请稍后重试";
            } else if (statusCode >= 500) {
                errorMsg = QString("服务器错误 (HTTP %1)").arg(statusCode);
            } else if (reply->error() == QNetworkReply::OperationCanceledError) {
                if (!m_busy) return; // 超时 handler 已处理
                errorMsg = "请求已取消";
            } else if (reply->error() == QNetworkReply::TimeoutError) {
                errorMsg = "请求超时，请检查网络连接";
            } else {
                errorMsg = QString("网络错误: %1").arg(reply->errorString());
            }

            LOG_ERROR(QStringLiteral("LLMClient: request failed - %1 (HTTP %2)")
                     .arg(reply->errorString()).arg(statusCode));

            // 429 单次延迟重试
            if (statusCode == 429 && !m_retrying) {
                m_busy = false;
                m_retrying = true;
                LOG_INFO("LLMClient: received 429, retrying after 3 seconds...");
                QTimer::singleShot(3000, this, [this]() {
                    LOG_INFO("LLMClient: retrying request now");
                    performRequest(m_lastMessages, m_lastStream);
                });
                return;
            }

            m_busy = false;
            emit errorOccurred(errorMsg);
            return;
        }

        QByteArray responseData = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(responseData);

        if (!doc.isObject()) {
            m_busy = false;
            emit errorOccurred("无效的响应格式");
            return;
        }

        auto choices = doc["choices"].toArray();
        if (!choices.isEmpty()) {
            auto message = choices[0].toObject()["message"].toObject();
            QString content = message["content"].toString();
            LOG_DEBUG(QStringLiteral("LLMClient: received response (%1 chars)").arg(content.length()));
            m_busy = false;
            emit responseReceived(content);
        } else {
            m_busy = false;
            emit errorOccurred("响应中没有有效内容");
        }
    });
}

void LLMClient::handleStreamResponse(QNetworkReply* reply) {
    // 标记是否已经在 readyRead 中处理了 [DONE]
    bool* streamDone = new bool(false);

    connect(reply, &QNetworkReply::readyRead, this, [this, reply, streamDone]() {
        if (!reply) return;

        while (reply->canReadLine()) {
            QByteArray line = reply->readLine().trimmed();
            if (line.isEmpty()) continue;

            QString lineStr = QString::fromUtf8(line);

            if (lineStr == "data: [DONE]") {
                *streamDone = true;
                emit streamCompleted();
                return;
            }

            if (lineStr.startsWith("data: ")) {
                lineStr = lineStr.mid(6).trimmed();
                QJsonDocument doc = QJsonDocument::fromJson(lineStr.toUtf8());
                if (!doc.isObject()) continue;

                auto choices = doc["choices"].toArray();
                if (choices.isEmpty()) continue;

                auto delta = choices[0].toObject()["delta"].toObject();
                QString content = delta["content"].toString();
                if (!content.isEmpty()) {
                    emit streamChunkReceived(content);
                }
            }
        }
    });

    connect(reply, &QNetworkReply::finished, this, [this, reply, streamDone]() {
        reply->deleteLater();

        // 如果 readyRead 已经通过 data:[DONE] 触发了 streamCompleted，这里不再重复触发
        bool wasStreamDone = *streamDone;
        delete streamDone;

        // 超时取消：已由超时 timer 触发了 errorOccurred，不再重复
        if (m_timedOut) {
            m_timedOut = false;
            m_busy = false; // 确保重置
            return;
        }

        if (reply->error() != QNetworkReply::NoError &&
            reply->error() != QNetworkReply::OperationCanceledError) {
            int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            QString errorMsg;

            if (statusCode == 401) {
                errorMsg = "API Key 无效";
            } else if (statusCode == 429) {
                errorMsg = "请求频率过高，请稍后重试";
            } else if (reply->error() == QNetworkReply::TimeoutError) {
                errorMsg = "请求超时";
            } else {
                errorMsg = QString("网络错误: %1").arg(reply->errorString());
            }

            LOG_ERROR(QStringLiteral("LLMClient: stream error - %1").arg(errorMsg));

            // 429 单次延迟重试
            if (statusCode == 429 && !m_retrying) {
                m_busy = false;
                m_retrying = true;
                LOG_INFO("LLMClient: received 429 on stream, retrying after 3 seconds...");
                QTimer::singleShot(3000, this, [this]() {
                    LOG_INFO("LLMClient: retrying request now");
                    performRequest(m_lastMessages, m_lastStream);
                });
                return;
            }

            m_busy = false;
            emit errorOccurred(errorMsg);
        } else if (!wasStreamDone) {
            // 正常结束但 readyRead 未收到 [DONE]
            m_busy = false;
            emit streamCompleted();
        } else {
            // readyRead 已经通过 data:[DONE] 触发了 streamCompleted，确保 m_busy 重置
            m_busy = false;
        }
    });
}

void LLMClient::cancel() {
    abortCurrentReply();
}

void LLMClient::abortCurrentReply() {
    if (m_currentReply && m_currentReply->isRunning()) {
        m_currentReply->abort();
        LOG_INFO("LLMClient: request cancelled");
    }
    m_busy = false;
    m_timedOut = false;
    m_retrying = false;
}

void LLMClient::testConnection() {
    if (m_apiKey.isEmpty()) {
        emit connectionTestResult(false, "API Key 未配置");
        return;
    }

    QList<Model::AIMessage> testMsgs;
    Model::AIMessage msg;
    msg.role = Model::MessageRole::User;
    msg.content = "Hello";
    testMsgs.append(msg);

    QPointer<QNetworkReply> testReply;

    QJsonObject body;
    body["model"] = m_model;
    body["messages"] = buildMessages(testMsgs);
    body["stream"] = false;
    body["max_tokens"] = 5;

    QNetworkReply* reply = createPostRequest(body);
    if (!reply) {
        emit connectionTestResult(false, "无法创建请求");
        return;
    }

    testReply = reply;

    QPointer<QNetworkReply> safeReply(reply);
    QTimer::singleShot(m_timeout * 1000 + 5000, this, [this, safeReply]() {
        if (safeReply && safeReply->isRunning()) {
            safeReply->abort();
            emit connectionTestResult(false, "连接超时");
        }
    });

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit connectionTestResult(false, reply->errorString());
            return;
        }

        int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (statusCode == 200) {
            emit connectionTestResult(true, "连接成功");
        } else {
            emit connectionTestResult(false, QString("服务器返回 HTTP %1").arg(statusCode));
        }
    });
}

} // namespace AI
} // namespace LocalMind
