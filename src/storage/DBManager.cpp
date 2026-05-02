#include "DBManager.h"
#include "../utils/Logger.h"

#include <QFileInfo>
#include <QDir>
#include <QSqlQuery>
#include <QSqlError>
#include <QMutexLocker>
#include <QDebug>

namespace LocalMind {
namespace Storage {

DBManager& DBManager::instance()
{
    static DBManager inst;
    return inst;
}

bool DBManager::initialize(const QString& dbPath)
{
    QMutexLocker locker(&m_mutex);

    if (m_db.isOpen()) {
        LOG_WARN("数据库已经打开，忽略重复初始化请求");
        return true;
    }

    m_dbPath = dbPath;

    // 确保父目录存在
    QString dir = QFileInfo(dbPath).absolutePath();
    if (!QDir().mkpath(dir)) {
        LOG_ERROR(QString("无法创建数据库目录: %1").arg(dir));
        return false;
    }

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        LOG_ERROR(QString("无法打开数据库: %1").arg(m_db.lastError().text()));
        return false;
    }

    LOG_INFO(QString("数据库已打开: %1").arg(dbPath));

    // 配置PRAGMA
    configurePragmas();

    // 创建表
    if (!createTables()) {
        LOG_ERROR("创建数据表失败");
        m_db.close();
        return false;
    }

    LOG_INFO("数据库初始化完成");
    return true;
}

void DBManager::shutdown()
{
    QMutexLocker locker(&m_mutex);

    if (m_db.isOpen()) {
        LOG_INFO("正在关闭数据库连接...");
        m_db.close();
        QSqlDatabase::removeDatabase(m_db.connectionName());
        LOG_INFO("数据库连接已关闭");
    }
}

bool DBManager::isOpen() const
{
    return m_db.isOpen();
}

QSqlDatabase DBManager::database()
{
    return m_db;
}

bool DBManager::execute(const QString& sql)
{
    QMutexLocker locker(&m_mutex);

    if (!m_db.isOpen()) {
        LOG_ERROR("数据库未打开，无法执行SQL");
        return false;
    }

    QSqlQuery q(m_db);
    if (!q.exec(sql)) {
        LOG_ERROR(QString("SQL执行失败: %1 | 错误: %2").arg(sql).arg(q.lastError().text()));
        return false;
    }
    return true;
}

QSqlQuery DBManager::query(const QString& sql)
{
    QMutexLocker locker(&m_mutex);

    QSqlQuery q(m_db);
    q.exec(sql);

    if (!q.isActive()) {
        LOG_ERROR(QString("查询执行失败: %1 | 错误: %2").arg(sql).arg(q.lastError().text()));
    }

    return q;
}

QSqlQuery DBManager::prepare(const QString& sql)
{
    QMutexLocker locker(&m_mutex);

    QSqlQuery q(m_db);
    q.prepare(sql);

    if (!q.lastError().text().isEmpty() && q.lastError().type() != QSqlError::NoError) {
        LOG_ERROR(QString("预处理语句失败: %1 | 错误: %2").arg(sql).arg(q.lastError().text()));
    }

    return q;
}

bool DBManager::transaction()
{
    QMutexLocker locker(&m_mutex);
    if (!m_db.transaction()) {
        LOG_ERROR(QString("开始事务失败: %1").arg(m_db.lastError().text()));
        return false;
    }
    return true;
}

bool DBManager::commit()
{
    QMutexLocker locker(&m_mutex);
    if (!m_db.commit()) {
        LOG_ERROR(QString("提交事务失败: %1").arg(m_db.lastError().text()));
        return false;
    }
    return true;
}

bool DBManager::rollback()
{
    QMutexLocker locker(&m_mutex);
    if (!m_db.rollback()) {
        LOG_ERROR(QString("回滚事务失败: %1").arg(m_db.lastError().text()));
        return false;
    }
    return true;
}

void DBManager::vacuum()
{
    LOG_INFO("正在执行VACUUM优化...");
    execute("VACUUM;");
    LOG_INFO("VACUUM优化完成");
}

qint64 DBManager::databaseSize() const
{
    return QFileInfo(m_dbPath).size();
}

bool DBManager::integrityCheck() const
{
    QSqlQuery q(m_db);
    q.exec("PRAGMA integrity_check;");

    if (q.next()) {
        QString result = q.value(0).toString();
        if (result == "ok") {
            LOG_INFO("数据库完整性检查通过");
            return true;
        } else {
            LOG_ERROR(QString("数据库完整性检查失败: %1").arg(result));
            return false;
        }
    }

    LOG_ERROR("数据库完整性检查无法执行");
    return false;
}

int DBManager::version() const
{
    QSqlQuery q(m_db);
    q.exec("SELECT version FROM db_version WHERE id = 1;");

    if (q.next()) {
        return q.value(0).toInt();
    }
    return 0;
}

void DBManager::setVersion(int v)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT OR REPLACE INTO db_version (id, version, updated_at) VALUES (1, ?, datetime('now','localtime'));");
    q.addBindValue(v);
    q.exec();

    if (q.lastError().type() != QSqlError::NoError) {
        LOG_ERROR(QString("设置数据库版本失败: %1").arg(q.lastError().text()));
    } else {
        LOG_INFO(QString("数据库版本已设置为: %1").arg(v));
    }
}

void DBManager::configurePragmas()
{
    execute("PRAGMA journal_mode = WAL;");
    execute("PRAGMA synchronous = NORMAL;");
    execute("PRAGMA cache_size = -64000;");
    execute("PRAGMA temp_store = MEMORY;");
    execute("PRAGMA mmap_size = 268435456;");
    execute("PRAGMA foreign_keys = ON;");

    LOG_DEBUG("PRAGMA配置完成 (WAL, NORMAL, cache=64MB, temp=MEMORY, mmap=256MB, FK=ON)");
}

bool DBManager::createTables()
{
    QStringList statements = {
        // 知识目录表
        "CREATE TABLE IF NOT EXISTS knowledge_directories ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    dir_path TEXT NOT NULL UNIQUE,"
        "    dir_name TEXT NOT NULL,"
        "    enabled INTEGER NOT NULL DEFAULT 1,"
        "    file_count INTEGER NOT NULL DEFAULT 0,"
        "    created_at TEXT NOT NULL DEFAULT (datetime('now','localtime'))"
        ");",

        // 文件元信息表
        "CREATE TABLE IF NOT EXISTS file_meta ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    file_path TEXT NOT NULL UNIQUE,"
        "    file_name TEXT NOT NULL,"
        "    file_size INTEGER NOT NULL DEFAULT 0,"
        "    file_hash TEXT NOT NULL DEFAULT '',"
        "    file_type TEXT NOT NULL DEFAULT '',"
        "    directory_id INTEGER NOT NULL,"
        "    created_at TEXT NOT NULL DEFAULT (datetime('now','localtime')),"
        "    modified_at TEXT NOT NULL DEFAULT '',"
        "    scanned_at TEXT NOT NULL DEFAULT (datetime('now','localtime')),"
        "    status INTEGER NOT NULL DEFAULT 0,"
        "    FOREIGN KEY (directory_id) REFERENCES knowledge_directories(id) ON DELETE CASCADE"
        ");",

        // 文件内容表
        "CREATE TABLE IF NOT EXISTS file_content ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    file_id INTEGER NOT NULL UNIQUE,"
        "    content TEXT NOT NULL DEFAULT '',"
        "    content_length INTEGER NOT NULL DEFAULT 0,"
        "    created_at TEXT NOT NULL DEFAULT (datetime('now','localtime')),"
        "    FOREIGN KEY (file_id) REFERENCES file_meta(id) ON DELETE CASCADE"
        ");",

        // 索引词项表
        "CREATE TABLE IF NOT EXISTS index_terms ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    term TEXT NOT NULL,"
        "    doc_id INTEGER NOT NULL,"
        "    term_freq INTEGER NOT NULL DEFAULT 1,"
        "    positions BLOB NOT NULL DEFAULT '',"
        "    FOREIGN KEY (doc_id) REFERENCES file_meta(id) ON DELETE CASCADE"
        ");",

        // 搜索历史表
        "CREATE TABLE IF NOT EXISTS search_history ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    keyword TEXT NOT NULL,"
        "    result_count INTEGER NOT NULL DEFAULT 0,"
        "    searched_at TEXT NOT NULL DEFAULT (datetime('now','localtime'))"
        ");",

        // AI聊天历史表
        "CREATE TABLE IF NOT EXISTS ai_chat_history ("
        "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    role INTEGER NOT NULL DEFAULT 0,"
        "    content TEXT NOT NULL DEFAULT '',"
        "    context_files TEXT NOT NULL DEFAULT '[]',"
        "    model_name TEXT NOT NULL DEFAULT '',"
        "    created_at TEXT NOT NULL DEFAULT (datetime('now','localtime'))"
        ");",

        // 系统配置表
        "CREATE TABLE IF NOT EXISTS system_config ("
        "    key TEXT PRIMARY KEY,"
        "    value TEXT NOT NULL DEFAULT '',"
        "    updated_at TEXT NOT NULL DEFAULT (datetime('now','localtime'))"
        ");",

        // 数据库版本表
        "CREATE TABLE IF NOT EXISTS db_version ("
        "    id INTEGER PRIMARY KEY CHECK (id = 1),"
        "    version INTEGER NOT NULL DEFAULT 1,"
        "    updated_at TEXT NOT NULL DEFAULT (datetime('now','localtime'))"
        ");",

        // ===== 索引 =====
        "CREATE INDEX IF NOT EXISTS idx_fm_path ON file_meta(file_path);",
        "CREATE INDEX IF NOT EXISTS idx_fm_directory ON file_meta(directory_id);",
        "CREATE INDEX IF NOT EXISTS idx_fm_status ON file_meta(status);",
        "CREATE INDEX IF NOT EXISTS idx_fm_hash ON file_meta(file_hash);",
        "CREATE INDEX IF NOT EXISTS idx_it_term ON index_terms(term);",
        "CREATE UNIQUE INDEX IF NOT EXISTS idx_it_term_doc ON index_terms(term, doc_id);",
        "CREATE INDEX IF NOT EXISTS idx_it_doc ON index_terms(doc_id);",
        "CREATE INDEX IF NOT EXISTS idx_sh_time ON search_history(searched_at DESC);",
        "CREATE INDEX IF NOT EXISTS idx_ach_time ON ai_chat_history(created_at DESC);"
    };

    for (const QString& sql : statements) {
        if (!execute(sql)) {
            LOG_ERROR(QString("执行建表SQL失败: %1").arg(sql.left(80)));
            return false;
        }
    }

    // 初始化版本记录
    QSqlQuery q(m_db);
    q.exec("INSERT OR IGNORE INTO db_version (id, version) VALUES (1, 1);");

    LOG_DEBUG("所有数据表和索引创建完成");
    return true;
}

} // namespace Storage
} // namespace LocalMind
