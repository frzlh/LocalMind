#ifndef LOCALMIND_STORAGE_FILEREPOSITORY_H
#define LOCALMIND_STORAGE_FILEREPOSITORY_H

#include <QList>
#include <QDateTime>
#include <QSqlQuery>
#include "../model/FileDocument.h"

namespace LocalMind {
namespace Storage {

// 前向声明
class DBManager;

/**
 * @brief 文件元信息数据访问层
 *
 * 提供文件元信息和文件内容的CRUD操作，
 * 所有SQL使用参数绑定防止注入。
 */
class FileRepository {
public:
    /// 构造函数，依赖DBManager实例
    explicit FileRepository(DBManager& db);

    /**
     * @brief 插入文件记录（元信息 + 内容）
     * @param doc 文件文档对象
     * @return 新插入的记录ID，失败返回-1
     */
    int insert(const Model::FileDocument& doc);

    /**
     * @brief 更新文件记录（元信息 + 内容）
     * @param doc 文件文档对象（id需有效）
     * @return 成功返回true
     */
    bool update(const Model::FileDocument& doc);

    /// 删除指定ID的文件记录
    bool remove(int id);

    /// 删除指定路径的文件记录
    bool removeByPath(const QString& path);

    /// 更新文件状态
    bool updateStatus(int id, int status);

    /// 通过ID查找文件
    Model::FileDocument findById(int id);

    /// 通过文件路径查找文件
    Model::FileDocument findByPath(const QString& path);

    /// 查找所有正常文件（status=0）
    QList<Model::FileDocument> findAll();

    /// 查找指定目录下的所有文件
    QList<Model::FileDocument> findByDirectory(int dirId);

    /// 查找已删除的文件（status=1）
    QList<Model::FileDocument> findDeleted();

    /// 查找指定时间之后修改的文件
    QList<Model::FileDocument> findModifiedSince(const QDateTime& since);

    /// 按状态查找文件
    QList<Model::FileDocument> findByStatus(int status);

    /**
     * @brief 批量插入文件记录（事务包裹）
     * @param docs 文件文档列表
     * @return 成功插入的数量
     */
    int insertBatch(const QList<Model::FileDocument>& docs);

    /// 获取正常文件总数
    int totalCount();

    /// 获取指定目录下的文件数量
    int countByDirectory(int dirId);

    /// 按文件类型统计数量
    int countByType(const QString& type);

    /// 获取所有正常文件的总大小
    qint64 totalSize();

private:
    /// 从当前QSqlQuery行构建FileDocument对象
    Model::FileDocument buildDocument(const QSqlQuery& q);

    DBManager& m_db;
};

} // namespace Storage
} // namespace LocalMind

#endif // LOCALMIND_STORAGE_FILEREPOSITORY_H
