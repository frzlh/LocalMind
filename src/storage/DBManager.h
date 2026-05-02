#ifndef LOCALMIND_STORAGE_DBMANAGER_H
#define LOCALMIND_STORAGE_DBMANAGER_H

#include <QString>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QMutex>

namespace LocalMind {
namespace Storage {

/**
 * @brief 单例数据库管理器
 *
 * 负责SQLite数据库的初始化、连接管理、事务控制等。
 * 使用WAL模式提升并发性能，自动创建所需的数据表和索引。
 */
class DBManager {
public:
    /// 获取单例实例
    static DBManager& instance();

    /// 禁止拷贝和赋值
    DBManager(const DBManager&) = delete;
    DBManager& operator=(const DBManager&) = delete;

    /**
     * @brief 初始化数据库连接
     * @param dbPath SQLite数据库文件路径
     * @return 成功返回true
     */
    bool initialize(const QString& dbPath);

    /// 关闭数据库连接
    void shutdown();

    /// 数据库是否处于打开状态
    bool isOpen() const;

    /// 返回默认数据库连接
    QSqlDatabase database();

    /**
     * @brief 执行无返回结果的SQL语句
     * @param sql SQL语句
     * @return 成功返回true
     */
    bool execute(const QString& sql);

    /**
     * @brief 执行查询SQL语句
     * @param sql SQL语句
     * @return QSqlQuery对象（调用方需检查isActive()）
     */
    QSqlQuery query(const QString& sql);

    /**
     * @brief 准备预处理语句
     * @param sql 带占位符的SQL语句
     * @return QSqlQuery对象（调用方需检查isActive()）
     */
    QSqlQuery prepare(const QString& sql);

    /// 开始事务
    bool transaction();

    /// 提交事务
    bool commit();

    /// 回滚事务
    bool rollback();

    /// 执行VACUUM优化
    void vacuum();

    /// 获取数据库文件大小（字节）
    qint64 databaseSize() const;

    /// 执行完整性检查
    bool integrityCheck() const;

    /// 获取数据库版本号
    int version() const;

    /// 设置数据库版本号
    void setVersion(int v);

    /// 构造函数（供 unique_ptr 使用），使用递归锁避免内部重入死锁
    DBManager() : m_mutex(QMutex::Recursive) {}

private:

    /// 创建所有数据表和索引
    bool createTables();

    /// 配置PRAGMA设置
    void configurePragmas();

    QSqlDatabase m_db;
    mutable QMutex m_mutex;  // 递归锁，允许同一线程重入（initialize → configurePragmas → execute）
    QString m_dbPath;
};

} // namespace Storage
} // namespace LocalMind

#endif // LOCALMIND_STORAGE_DBMANAGER_H
