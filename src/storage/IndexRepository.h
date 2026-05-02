#ifndef LOCALMIND_STORAGE_INDEXREPOSITORY_H
#define LOCALMIND_STORAGE_INDEXREPOSITORY_H

#include <QList>
#include <QMap>
#include <QString>
#include <QByteArray>
#include <QPair>
#include "../index/InvertedIndex.h"

namespace LocalMind {
namespace Storage {

// 前向声明
class DBManager;

/**
 * @brief 索引数据访问层
 *
 * 管理倒排索引的持久化存储，包括词项（term）的
 * posting list、文档频率和文档长度等统计信息。
 *
 * positions字段使用QDataStream序列化QList<int>为QByteArray存储。
 */
class IndexRepository {
public:
    /// 索引词项结构
    struct IndexTerm {
        QString term;
        int docId;
        int termFreq;
        QByteArray positions;
    };

    /// 构造函数，依赖DBManager实例
    explicit IndexRepository(DBManager& db);

    /**
     * @brief 保存或更新单个索引项（INSERT OR REPLACE）
     * @param term 索引词项
     * @return 成功返回true
     */
    bool saveTerm(const IndexTerm& term);

    /**
     * @brief 批量保存索引项（事务包裹）
     * @param terms 索引词项列表
     * @return 成功返回true
     */
    bool saveBatch(const QList<IndexTerm>& terms);

    /// 删除指定文档的所有索引
    bool removeByDocId(int docId);

    /// 清空所有索引
    bool clearAll();

    /**
     * @brief 获取指定词项的posting list
     * @param term 词项
     * @return posting列表
     */
    QList<Index::Posting> getPostings(const QString& term);

    /**
     * @brief 获取指定词项的文档频率
     * @param term 词项
     * @return 文档频率
     */
    int getDocFrequency(const QString& term);

    /// 获取所有词项的文档频率
    QMap<QString, int> getAllDocFrequencies();

    /// 获取总文档数
    int totalDocuments();

    /// 获取所有文档长度（doc_id -> 文档长度，即SUM(term_freq)）
    QMap<int, qint64> getAllDocLengths();

    /// 获取所有索引条目（用于内存索引完整恢复）
    QList<IndexTerm> getAllIndexTerms();

    /// 执行VACUUM优化
    void vacuum();

private:
    /// 将QList<int>序列化为QByteArray
    static QByteArray serializePositions(const QList<int>& positions);

    /// 将QByteArray反序列化为QList<int>
    static QList<int> deserializePositions(const QByteArray& data);

    DBManager& m_db;
};

} // namespace Storage
} // namespace LocalMind

#endif // LOCALMIND_STORAGE_INDEXREPOSITORY_H
