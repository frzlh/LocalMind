#include "HistoryRepository.h"
#include "DBManager.h"
#include "../utils/Logger.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QJsonDocument>
#include <QJsonArray>
#include <QVariant>

namespace LocalMind {
namespace Storage {

HistoryRepository::HistoryRepository(DBManager& db)
    : m_db(db)
{
}

int HistoryRepository::insertSearch(const Model::SearchHistory& history)
{
    QSqlQuery q = m_db.prepare(
        "INSERT INTO search_history (keyword, result_count, searched_at) "
        "VALUES (?, ?, ?);"
    );

    q.addBindValue(history.keyword);
    q.addBindValue(history.resultCount);
    q.addBindValue(history.searchedAt.toString("yyyy-MM-dd HH:mm:ss"));

    if (!q.exec()) {
        LOG_ERROR(QString("插入搜索历史失败: %1").arg(q.lastError().text()));
        return -1;
    }

    return q.lastInsertId().toInt();
}

QList<Model::SearchHistory> HistoryRepository::getRecentSearches(int limit)
{
    QSqlQuery q = m_db.prepare(
        "SELECT id, keyword, result_count, searched_at "
        "FROM search_history "
        "ORDER BY searched_at DESC "
        "LIMIT ?;"
    );
    q.addBindValue(limit);
    q.exec();

    QList<Model::SearchHistory> list;
    while (q.next()) {
        list.append(buildSearchHistory(q));
    }
    return list;
}

void HistoryRepository::clearSearchHistory()
{
    if (m_db.execute("DELETE FROM search_history;")) {
        LOG_INFO("搜索历史已清空");
    } else {
        LOG_ERROR("清空搜索历史失败");
    }
}

int HistoryRepository::insertChatMessage(const Model::AIMessage& msg)
{
    // 将contextFiles序列化为JSON数组字符串
    QJsonArray filesArray;
    for (const QString& file : msg.contextFiles) {
        filesArray.append(file);
    }
    QString contextFilesJson = QJsonDocument(filesArray).toJson(QJsonDocument::Compact);

    QSqlQuery q = m_db.prepare(
        "INSERT INTO ai_chat_history (role, content, context_files, model_name, created_at) "
        "VALUES (?, ?, ?, ?, ?);"
    );

    q.addBindValue(static_cast<int>(msg.role));
    q.addBindValue(msg.content);
    q.addBindValue(contextFilesJson);
    q.addBindValue(msg.modelName);
    q.addBindValue(msg.createdAt.toString("yyyy-MM-dd HH:mm:ss"));

    if (!q.exec()) {
        LOG_ERROR(QString("插入聊天消息失败: %1").arg(q.lastError().text()));
        return -1;
    }

    return q.lastInsertId().toInt();
}

QList<Model::AIMessage> HistoryRepository::getChatHistory(int limit)
{
    QSqlQuery q = m_db.prepare(
        "SELECT id, role, content, context_files, model_name, created_at "
        "FROM ai_chat_history "
        "ORDER BY created_at ASC "
        "LIMIT ?;"
    );
    q.addBindValue(limit);
    q.exec();

    QList<Model::AIMessage> list;
    while (q.next()) {
        list.append(buildChatMessage(q));
    }
    return list;
}

void HistoryRepository::clearChatHistory()
{
    if (m_db.execute("DELETE FROM ai_chat_history;")) {
        LOG_INFO("聊天历史已清空");
    } else {
        LOG_ERROR("清空聊天历史失败");
    }
}

Model::SearchHistory HistoryRepository::buildSearchHistory(const QSqlQuery& q)
{
    Model::SearchHistory history;
    history.id          = q.value(0).toInt();
    history.keyword     = q.value(1).toString();
    history.resultCount = q.value(2).toInt();
    history.searchedAt  = QDateTime::fromString(q.value(3).toString(), "yyyy-MM-dd HH:mm:ss");
    return history;
}

Model::AIMessage HistoryRepository::buildChatMessage(const QSqlQuery& q)
{
    Model::AIMessage msg;
    msg.id        = q.value(0).toInt();
    msg.role      = static_cast<Model::MessageRole>(q.value(1).toInt());
    msg.content   = q.value(2).toString();
    msg.modelName = q.value(4).toString();
    msg.createdAt = QDateTime::fromString(q.value(5).toString(), "yyyy-MM-dd HH:mm:ss");

    // 反序列化context_files JSON
    QString contextFilesJson = q.value(3).toString();
    QJsonDocument doc = QJsonDocument::fromJson(contextFilesJson.toUtf8());
    if (doc.isArray()) {
        const QJsonArray& arr = doc.array();
        for (const QJsonValue& val : arr) {
            msg.contextFiles.append(val.toString());
        }
    }

    return msg;
}

} // namespace Storage
} // namespace LocalMind
