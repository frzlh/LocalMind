#include "FileRepository.h"
#include "DBManager.h"
#include "../utils/Logger.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

namespace LocalMind {
namespace Storage {

FileRepository::FileRepository(DBManager& db)
    : m_db(db)
{
}

int FileRepository::insert(const Model::FileDocument& doc)
{
    QSqlQuery q = m_db.prepare(
        "INSERT INTO file_meta "
        "(file_path, file_name, file_size, file_hash, file_type, "
        "directory_id, created_at, modified_at, scanned_at, status) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?);"
    );

    q.addBindValue(doc.filePath);
    q.addBindValue(doc.fileName);
    q.addBindValue(doc.fileSize);
    q.addBindValue(doc.fileHash);
    q.addBindValue(doc.fileType);
    q.addBindValue(doc.directoryId);
    q.addBindValue(doc.createdAt.toString("yyyy-MM-dd HH:mm:ss"));
    q.addBindValue(doc.modifiedAt.toString("yyyy-MM-dd HH:mm:ss"));
    q.addBindValue(doc.scannedAt.toString("yyyy-MM-dd HH:mm:ss"));
    q.addBindValue(doc.status);

    if (!q.exec()) {
        LOG_ERROR(QString("插入文件元信息失败: %1").arg(q.lastError().text()));
        return -1;
    }

    int fileMetaId = q.lastInsertId().toInt();

    // 插入文件内容
    QSqlQuery cq = m_db.prepare(
        "INSERT INTO file_content (file_id, content, content_length, created_at) "
        "VALUES (?, ?, ?, ?);"
    );
    cq.addBindValue(fileMetaId);
    cq.addBindValue(doc.content);
    cq.addBindValue(doc.contentLength);
    cq.addBindValue(doc.createdAt.toString("yyyy-MM-dd HH:mm:ss"));

    if (!cq.exec()) {
        LOG_ERROR(QString("插入文件内容失败: %1").arg(cq.lastError().text()));
        return -1;
    }

    LOG_DEBUG(QString("文件插入成功: id=%1 path=%2").arg(fileMetaId).arg(doc.filePath));
    return fileMetaId;
}

bool FileRepository::update(const Model::FileDocument& doc)
{
    QSqlQuery q = m_db.prepare(
        "UPDATE file_meta SET "
        "file_path = ?, file_name = ?, file_size = ?, file_hash = ?, "
        "file_type = ?, directory_id = ?, modified_at = ?, scanned_at = ?, "
        "status = ? "
        "WHERE id = ?;"
    );

    q.addBindValue(doc.filePath);
    q.addBindValue(doc.fileName);
    q.addBindValue(doc.fileSize);
    q.addBindValue(doc.fileHash);
    q.addBindValue(doc.fileType);
    q.addBindValue(doc.directoryId);
    q.addBindValue(doc.modifiedAt.toString("yyyy-MM-dd HH:mm:ss"));
    q.addBindValue(doc.scannedAt.toString("yyyy-MM-dd HH:mm:ss"));
    q.addBindValue(doc.status);
    q.addBindValue(doc.id);

    if (!q.exec()) {
        LOG_ERROR(QString("更新文件元信息失败: %1").arg(q.lastError().text()));
        return false;
    }

    if (q.numRowsAffected() == 0) {
        LOG_WARN(QString("更新文件失败: 未找到id=%1的记录").arg(doc.id));
        return false;
    }

    // 更新文件内容
    QSqlQuery cq = m_db.prepare(
        "UPDATE file_content SET content = ?, content_length = ? WHERE file_id = ?;"
    );
    cq.addBindValue(doc.content);
    cq.addBindValue(doc.contentLength);
    cq.addBindValue(doc.id);
    cq.exec();

    if (cq.lastError().type() != QSqlError::NoError) {
        LOG_ERROR(QString("更新文件内容失败: %1").arg(cq.lastError().text()));
        return false;
    }

    LOG_DEBUG(QString("文件更新成功: id=%1 path=%2").arg(doc.id).arg(doc.filePath));
    return true;
}

bool FileRepository::remove(int id)
{
    QSqlQuery q = m_db.prepare("DELETE FROM file_meta WHERE id = ?;");
    q.addBindValue(id);

    if (!q.exec()) {
        LOG_ERROR(QString("删除文件失败(id=%1): %2").arg(id).arg(q.lastError().text()));
        return false;
    }

    if (q.numRowsAffected() == 0) {
        LOG_WARN(QString("删除文件失败: 未找到id=%1的记录").arg(id));
        return false;
    }

    // file_content通过外键ON DELETE CASCADE自动删除
    LOG_DEBUG(QString("文件已删除: id=%1").arg(id));
    return true;
}

bool FileRepository::removeByPath(const QString& path)
{
    QSqlQuery q = m_db.prepare("DELETE FROM file_meta WHERE file_path = ?;");
    q.addBindValue(path);

    if (!q.exec()) {
        LOG_ERROR(QString("按路径删除文件失败(%1): %2").arg(path).arg(q.lastError().text()));
        return false;
    }

    LOG_DEBUG(QString("按路径删除文件完成: %1, 影响行数=%2").arg(path).arg(q.numRowsAffected()));
    return q.numRowsAffected() > 0;
}

bool FileRepository::updateStatus(int id, int status)
{
    QSqlQuery q = m_db.prepare(
        "UPDATE file_meta SET status = ?, scanned_at = datetime('now','localtime') WHERE id = ?;"
    );
    q.addBindValue(status);
    q.addBindValue(id);

    if (!q.exec()) {
        LOG_ERROR(QString("更新文件状态失败(id=%1): %2").arg(id).arg(q.lastError().text()));
        return false;
    }

    return q.numRowsAffected() > 0;
}

Model::FileDocument FileRepository::findById(int id)
{
    QSqlQuery q = m_db.prepare(
        "SELECT fm.id, fm.file_path, fm.file_name, fm.file_size, fm.file_hash, "
        "fm.file_type, fm.directory_id, fm.created_at, fm.modified_at, fm.scanned_at, fm.status, "
        "fc.content, fc.content_length "
        "FROM file_meta fm "
        "LEFT JOIN file_content fc ON fc.file_id = fm.id "
        "WHERE fm.id = ?;"
    );
    q.addBindValue(id);
    q.exec();

    if (q.next()) {
        return buildDocument(q);
    }

    return Model::FileDocument();
}

Model::FileDocument FileRepository::findByPath(const QString& path)
{
    QSqlQuery q = m_db.prepare(
        "SELECT fm.id, fm.file_path, fm.file_name, fm.file_size, fm.file_hash, "
        "fm.file_type, fm.directory_id, fm.created_at, fm.modified_at, fm.scanned_at, fm.status, "
        "fc.content, fc.content_length "
        "FROM file_meta fm "
        "LEFT JOIN file_content fc ON fc.file_id = fm.id "
        "WHERE fm.file_path = ?;"
    );
    q.addBindValue(path);
    q.exec();

    if (q.next()) {
        return buildDocument(q);
    }

    return Model::FileDocument();
}

QList<Model::FileDocument> FileRepository::findAll()
{
    QSqlQuery q = m_db.query(
        "SELECT fm.id, fm.file_path, fm.file_name, fm.file_size, fm.file_hash, "
        "fm.file_type, fm.directory_id, fm.created_at, fm.modified_at, fm.scanned_at, fm.status, "
        "fc.content, fc.content_length "
        "FROM file_meta fm "
        "LEFT JOIN file_content fc ON fc.file_id = fm.id "
        "WHERE fm.status = 0 "
        "ORDER BY fm.id;"
    );

    QList<Model::FileDocument> docs;
    while (q.next()) {
        docs.append(buildDocument(q));
    }
    return docs;
}

QList<Model::FileDocument> FileRepository::findByDirectory(int dirId)
{
    QSqlQuery q = m_db.prepare(
        "SELECT fm.id, fm.file_path, fm.file_name, fm.file_size, fm.file_hash, "
        "fm.file_type, fm.directory_id, fm.created_at, fm.modified_at, fm.scanned_at, fm.status, "
        "fc.content, fc.content_length "
        "FROM file_meta fm "
        "LEFT JOIN file_content fc ON fc.file_id = fm.id "
        "WHERE fm.directory_id = ? AND fm.status = 0 "
        "ORDER BY fm.id;"
    );
    q.addBindValue(dirId);
    q.exec();

    QList<Model::FileDocument> docs;
    while (q.next()) {
        docs.append(buildDocument(q));
    }
    return docs;
}

QList<Model::FileDocument> FileRepository::findDeleted()
{
    QSqlQuery q = m_db.query(
        "SELECT fm.id, fm.file_path, fm.file_name, fm.file_size, fm.file_hash, "
        "fm.file_type, fm.directory_id, fm.created_at, fm.modified_at, fm.scanned_at, fm.status, "
        "fc.content, fc.content_length "
        "FROM file_meta fm "
        "LEFT JOIN file_content fc ON fc.file_id = fm.id "
        "WHERE fm.status = 1 "
        "ORDER BY fm.id;"
    );

    QList<Model::FileDocument> docs;
    while (q.next()) {
        docs.append(buildDocument(q));
    }
    return docs;
}

QList<Model::FileDocument> FileRepository::findModifiedSince(const QDateTime& since)
{
    QSqlQuery q = m_db.prepare(
        "SELECT fm.id, fm.file_path, fm.file_name, fm.file_size, fm.file_hash, "
        "fm.file_type, fm.directory_id, fm.created_at, fm.modified_at, fm.scanned_at, fm.status, "
        "fc.content, fc.content_length "
        "FROM file_meta fm "
        "LEFT JOIN file_content fc ON fc.file_id = fm.id "
        "WHERE fm.modified_at > ? AND fm.status = 0 "
        "ORDER BY fm.modifiedAt;"
    );
    q.addBindValue(since.toString("yyyy-MM-dd HH:mm:ss"));
    q.exec();

    QList<Model::FileDocument> docs;
    while (q.next()) {
        docs.append(buildDocument(q));
    }
    return docs;
}

QList<Model::FileDocument> FileRepository::findByStatus(int status)
{
    QSqlQuery q = m_db.prepare(
        "SELECT fm.id, fm.file_path, fm.file_name, fm.file_size, fm.file_hash, "
        "fm.file_type, fm.directory_id, fm.created_at, fm.modified_at, fm.scanned_at, fm.status, "
        "fc.content, fc.content_length "
        "FROM file_meta fm "
        "LEFT JOIN file_content fc ON fc.file_id = fm.id "
        "WHERE fm.status = ? "
        "ORDER BY fm.id;"
    );
    q.addBindValue(status);
    q.exec();

    QList<Model::FileDocument> docs;
    while (q.next()) {
        docs.append(buildDocument(q));
    }
    return docs;
}

int FileRepository::insertBatch(const QList<Model::FileDocument>& docs)
{
    if (docs.isEmpty()) {
        return 0;
    }

    if (!m_db.transaction()) {
        LOG_ERROR("批量插入文件: 开始事务失败");
        return 0;
    }

    int successCount = 0;

    for (const Model::FileDocument& doc : docs) {
        int id = insert(doc);
        if (id > 0) {
            ++successCount;
        }
    }

    if (successCount == docs.size()) {
        m_db.commit();
        LOG_INFO(QString("批量插入文件完成: %1条").arg(successCount));
    } else {
        m_db.rollback();
        LOG_ERROR(QString("批量插入文件部分失败: 成功%1/总共%2").arg(successCount).arg(docs.size()));
        return 0;
    }

    return successCount;
}

int FileRepository::totalCount()
{
    QSqlQuery q = m_db.query("SELECT COUNT(*) FROM file_meta WHERE status = 0;");
    if (q.next()) {
        return q.value(0).toInt();
    }
    return 0;
}

int FileRepository::countByDirectory(int dirId)
{
    QSqlQuery q = m_db.prepare(
        "SELECT COUNT(*) FROM file_meta WHERE directory_id = ? AND status = 0;"
    );
    q.addBindValue(dirId);
    q.exec();

    if (q.next()) {
        return q.value(0).toInt();
    }
    return 0;
}

int FileRepository::countByType(const QString& type)
{
    QSqlQuery q = m_db.prepare(
        "SELECT COUNT(*) FROM file_meta WHERE file_type = ? AND status = 0;"
    );
    q.addBindValue(type);
    q.exec();

    if (q.next()) {
        return q.value(0).toInt();
    }
    return 0;
}

qint64 FileRepository::totalSize()
{
    QSqlQuery q = m_db.query(
        "SELECT COALESCE(SUM(file_size), 0) FROM file_meta WHERE status = 0;"
    );
    if (q.next()) {
        return q.value(0).toLongLong();
    }
    return 0;
}

Model::FileDocument FileRepository::buildDocument(const QSqlQuery& q)
{
    Model::FileDocument doc;
    doc.id            = q.value(0).toInt();
    doc.filePath      = q.value(1).toString();
    doc.fileName      = q.value(2).toString();
    doc.fileSize      = q.value(3).toLongLong();
    doc.fileHash      = q.value(4).toString();
    doc.fileType      = q.value(5).toString();
    doc.directoryId   = q.value(6).toInt();
    doc.createdAt     = QDateTime::fromString(q.value(7).toString(), "yyyy-MM-dd HH:mm:ss");
    doc.modifiedAt    = QDateTime::fromString(q.value(8).toString(), "yyyy-MM-dd HH:mm:ss");
    doc.scannedAt     = QDateTime::fromString(q.value(9).toString(), "yyyy-MM-dd HH:mm:ss");
    doc.status        = q.value(10).toInt();
    doc.content       = q.value(11).toString();
    doc.contentLength = q.value(12).toInt();
    return doc;
}

} // namespace Storage
} // namespace LocalMind
