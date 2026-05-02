#ifndef LOCALMIND_STORAGE_HISTORYREPOSITORY_H
#define LOCALMIND_STORAGE_HISTORYREPOSITORY_H

#include <QList>
#include <QSqlQuery>
#include "../model/AIMessage.h"
#include "../model/SearchHistory.h"

namespace LocalMind {
namespace Storage {

// 前向声明
class DBManager;

/**
 * @brief 历史记录数据访问层
 *
 * 管理搜索历史和AI聊天历史的持久化存储与查询。
 */
class HistoryRepository {
public:
    /// 构造函数，依赖DBManager实例
    explicit HistoryRepository(DBManager& db);

    /**
     * @brief 插入搜索历史记录
     * @param history 搜索历史对象
     * @return 新插入的记录ID，失败返回-1
     */
    int insertSearch(const Model::SearchHistory& history);

    /**
     * @brief 获取最近的搜索记录
     * @param limit 最大返回数量，默认20
     * @return 搜索历史列表（按时间倒序）
     */
    QList<Model::SearchHistory> getRecentSearches(int limit = 20);

    /// 清空搜索历史
    void clearSearchHistory();

    /**
     * @brief 插入AI聊天消息
     * @param msg AI消息对象
     * @return 新插入的记录ID，失败返回-1
     */
    int insertChatMessage(const Model::AIMessage& msg);

    /**
     * @brief 获取聊天历史记录
     * @param limit 最大返回数量，默认100
     * @return AI消息列表（按时间正序）
     */
    QList<Model::AIMessage> getChatHistory(int limit = 100);

    /// 清空聊天历史
    void clearChatHistory();

private:
    /// 从当前QSqlQuery行构建SearchHistory对象
    Model::SearchHistory buildSearchHistory(const QSqlQuery& q);

    /// 从当前QSqlQuery行构建AIMessage对象
    Model::AIMessage buildChatMessage(const QSqlQuery& q);

    DBManager& m_db;
};

} // namespace Storage
} // namespace LocalMind

#endif // LOCALMIND_STORAGE_HISTORYREPOSITORY_H
