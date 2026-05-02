#include "FileScanner.h"
#include "FileMetaCollector.h"
#include "../parser/ParserFactory.h"
#include "../storage/DBManager.h"
#include "../storage/FileRepository.h"
#include "../index/InvertedIndex.h"
#include "../model/FileDocument.h"
#include "../model/TaskInfo.h"
#include "../utils/Logger.h"
#include "../utils/FileUtil.h"
#include "../utils/ConfigManager.h"

#include <QSqlQuery>
#include <QSqlDatabase>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QApplication>

namespace LocalMind {
namespace Scanner {

FileScanner::FileScanner(Parser::ParserFactory& parserFactory,
                         Storage::DBManager& dbManager,
                         Storage::FileRepository& fileRepo,
                         Index::InvertedIndex& index,
                         QObject* parent)
    : QObject(parent)
    , m_parserFactory(parserFactory)
    , m_dbManager(dbManager)
    , m_fileRepo(fileRepo)
    , m_index(index)
{
}

void FileScanner::fullScan(const QString& directory, int directoryId) {
    if (m_scanning.load()) {
        LOG_WARN("FileScanner: already scanning, ignoring request");
        return;
    }

    m_scanning.store(true);
    m_cancelled.store(false);
    m_totalFiles = 0;
    m_processedFiles = 0;
    m_addedFiles = 0;
    m_updatedFiles = 0;
    m_skippedFiles = 0;

    LOG_INFO(QStringLiteral("FileScanner: starting full scan of '%1'").arg(directory));

    // 收集所有待处理文件
    auto files = collectFiles(directory);
    m_totalFiles = files.size();

    LOG_INFO(QStringLiteral("FileScanner: found %1 files to process").arg(m_totalFiles));

    Model::TaskInfo taskInfo;
    taskInfo.type = Model::TaskType::FullScan;
    taskInfo.status = Model::TaskStatus::Running;
    taskInfo.totalItems = m_totalFiles;
    taskInfo.startTime = QDateTime::currentDateTime();
    taskInfo.description = QStringLiteral("全量扫描: %1").arg(directory);

    emit progressChanged(taskInfo);

    // 逐个处理文件（每个文件在 processNewFile/processUpdatedFile 中独立管理事务）
    for (const auto& filePath : files) {
        if (m_cancelled.load()) break;

        processFile(filePath, directoryId, true);
        m_processedFiles++;
        emitProgress(filePath);

        // 定期让出事件循环，保持 UI 响应（每处理 5 个文件 pump 一次）
        if (m_processedFiles % 5 == 0) {
            QApplication::processEvents();
        }
    }

    taskInfo.status = m_cancelled.load()
        ? Model::TaskStatus::Cancelled
        : Model::TaskStatus::Completed;
    taskInfo.processedItems = m_processedFiles;
    taskInfo.endTime = QDateTime::currentDateTime();

    emit progressChanged(taskInfo);
    emit scanCompleted(m_totalFiles, m_addedFiles, m_updatedFiles, m_skippedFiles);

    LOG_INFO(QStringLiteral("FileScanner: scan completed - total=%1, added=%2, updated=%3, skipped=%4")
             .arg(m_totalFiles).arg(m_addedFiles).arg(m_updatedFiles).arg(m_skippedFiles));

    m_scanning.store(false);
}

void FileScanner::incrementalScan(const QString& directory, int directoryId) {
    if (m_scanning.load()) {
        LOG_WARN("FileScanner: already scanning, ignoring incremental request");
        return;
    }

    m_scanning.store(true);
    m_cancelled.store(false);
    m_totalFiles = 0;
    m_processedFiles = 0;
    m_addedFiles = 0;
    m_updatedFiles = 0;
    m_skippedFiles = 0;

    LOG_INFO(QStringLiteral("FileScanner: starting incremental scan of '%1'").arg(directory));

    // 1. 检查已存在的文件是否被删除或修改
    auto existingFiles = m_fileRepo.findByDirectory(directoryId);
    for (const auto& existing : existingFiles) {
        if (m_cancelled.load()) break;

        if (!Utils::FileUtil::exists(existing.filePath)) {
            // 文件已删除
            m_fileRepo.updateStatus(existing.id, Model::FileDocument::Deleted);
            m_index.removeDocument(existing.id);
            m_processedFiles++;
            m_totalFiles++;
            LOG_DEBUG(QStringLiteral("FileScanner: file deleted '%1'").arg(existing.filePath));
        } else if (m_metaCollector.hasChanged(existing, existing.filePath)) {
            // 文件已修改
            processUpdatedFile(existing, existing.filePath);
            m_processedFiles++;
            m_totalFiles++;
        } else {
            m_skippedFiles++;
            m_processedFiles++;
            m_totalFiles++;
        }

        // 定期让出事件循环
        if (m_processedFiles % 10 == 0) {
            QApplication::processEvents();
        }
    }

    // 2. 扫描新增文件
    auto allFiles = collectFiles(directory);
    QSet<QString> existingPaths;
    for (const auto& f : existingFiles) {
        existingPaths.insert(Utils::FileUtil::toForwardSeparators(f.filePath).toLower());
    }

    int newFiles = 0;
    for (const auto& filePath : allFiles) {
        if (m_cancelled.load()) break;

        QString normalized = Utils::FileUtil::toForwardSeparators(filePath).toLower();
        if (!existingPaths.contains(normalized)) {
            m_totalFiles++;
            processFile(filePath, directoryId, false);
            emitProgress(filePath);
            newFiles++;
        }

        // 定期让出事件循环
        if (m_processedFiles % 5 == 0) {
            QApplication::processEvents();
        }
    }

    LOG_INFO(QStringLiteral("FileScanner: incremental scan completed - checked=%1, new=%2, updated=%3")
             .arg(existingFiles.size()).arg(newFiles).arg(m_updatedFiles));

    emit scanCompleted(m_totalFiles, m_addedFiles, m_updatedFiles, m_skippedFiles);

    m_scanning.store(false);
}

void FileScanner::scanAll() {
    // 扫描所有已注册的目录由AppController协调
    LOG_INFO("FileScanner: scanAll requested (delegated to AppController)");
}

void FileScanner::cancel() {
    if (m_scanning.load()) {
        m_cancelled.store(true);
        LOG_INFO("FileScanner: scan cancellation requested");
    }
}

bool FileScanner::isScanning() const {
    return m_scanning.load();
}

bool FileScanner::isCancelled() const {
    return m_cancelled.load();
}

QStringList FileScanner::collectFiles(const QString& directory) {
    QStringList result;

    auto& config = Utils::ConfigManager::instance();
    QStringList extensions = config.get("general.supportedExtensions",
        QVariant(QStringList() << "txt" << "md" << "pdf" << "docx" << "cpp" << "h" << "hpp" << "json" << "log" << "sql")).toStringList();
    qint64 maxFileSize = config.get("general.maxFileSize", QVariant(100 * 1024 * 1024)).toLongLong();
    QStringList excludePatterns = config.get("scanner.excludePatterns",
        QVariant(QStringList() << ".git" << "node_modules" << "__pycache__" << ".svn" << "build")).toStringList();

    LOG_INFO(QStringLiteral("FileScanner: collectFiles from '%1', extensions=[%2], maxFileSize=%3")
             .arg(directory, extensions.join(","), Utils::FileUtil::formatFileSize(maxFileSize)));

    QDir dir(directory);
    if (!dir.exists()) {
        LOG_WARN(QStringLiteral("FileScanner: directory does not exist - %1").arg(directory));
        return result;
    }

    QDirIterator it(directory, QDir::Files | QDir::NoDotAndDotDot,
                     QDirIterator::Subdirectories | QDirIterator::FollowSymlinks);

    while (it.hasNext()) {
        if (m_cancelled.load()) break;

        QString filePath = it.next();
        QFileInfo fi(filePath);

        // 检查是否在排除目录中
        bool excluded = false;
        for (const auto& pattern : excludePatterns) {
            if (filePath.contains(pattern, Qt::CaseInsensitive)) {
                excluded = true;
                break;
            }
        }
        if (excluded) continue;

        // 检查文件后缀
        QString ext = fi.suffix().toLower();
        if (!extensions.contains(ext)) continue;

        // 检查文件大小
        if (fi.size() > maxFileSize) {
            LOG_DEBUG(QStringLiteral("FileScanner: skipping large file '%1' (%2)")
                     .arg(filePath, Utils::FileUtil::formatFileSize(fi.size())));
            continue;
        }

        // 检查文件可读性
        if (!fi.isReadable()) {
            LOG_WARN(QStringLiteral("FileScanner: skipping unreadable file '%1'").arg(filePath));
            continue;
        }

        result.append(filePath);
        emit fileDiscovered(filePath);
    }

    return result;
}

bool FileScanner::shouldSkipFile(const QString& /*path*/) {
    // 过滤逻辑已在collectFiles中处理
    return false;
}

bool FileScanner::shouldSkipDirectory(const QString& /*dirPath*/) {
    return false;
}

void FileScanner::processFile(const QString& filePath, int directoryId, bool checkExisting) {
    if (checkExisting) {
        auto existing = m_fileRepo.findByPath(filePath);
        if (existing.isValid()) {
            // 文件已存在，检查是否有变化
            if (!m_metaCollector.hasChanged(existing, filePath)) {
                m_skippedFiles++;
                return;
            }
            // 文件有变化，执行更新
            processUpdatedFile(existing, filePath);
            return;
        }
    }
    // 新文件
    processNewFile(filePath, directoryId);
}

bool FileScanner::processNewFile(const QString& filePath, int directoryId) {
    try {
        // 1. 采集元信息
        auto doc = m_metaCollector.collect(filePath, directoryId);

        // 2. 解析文件内容
        QString content = m_parserFactory.parse(filePath);
        if (content.isEmpty()) {
            LOG_WARN(QStringLiteral("FileScanner: empty content for '%1'").arg(filePath));
        }

        doc.content = content;
        doc.contentLength = content.length();

        // 3. 写入数据库（FileRepository::insert 内部完成 file_meta + file_content 插入）
        m_dbManager.transaction();
        int docId = m_fileRepo.insert(doc);
        m_dbManager.commit();

        if (docId > 0) {
            doc.id = docId;

            // 4. 构建倒排索引（文件名加入索引，提升按文件名搜索的能力）
            if (!content.isEmpty()) {
                QString indexText = doc.fileName + " " + doc.fileName + " " + doc.fileName + " " + content;
                m_index.addDocument(docId, indexText);
            }

            m_addedFiles++;
            emit fileProcessed(filePath, true);
            return true;
        } else {
            emit fileProcessed(filePath, false);
            return false;
        }
    } catch (const std::exception& e) {
        LOG_ERROR(QStringLiteral("FileScanner: failed to process new file '%1' - %2")
                 .arg(filePath, QString::fromUtf8(e.what())));
        emit fileProcessed(filePath, false);
        return false;
    }
}

bool FileScanner::processUpdatedFile(const Model::FileDocument& existing, const QString& filePath) {
    try {
        // 1. 重新采集元信息
        auto doc = m_metaCollector.collect(filePath, existing.directoryId);
        doc.id = existing.id;
        doc.createdAt = existing.createdAt;

        // 2. 重新解析文件内容
        QString content = m_parserFactory.parse(filePath);
        doc.content = content;
        doc.contentLength = content.length();

        // 3. 更新数据库（FileRepository::update 内部完成 file_meta + file_content 更新）
        m_dbManager.transaction();
        m_fileRepo.update(doc);
        m_dbManager.commit();

        // 4. 更新倒排索引（文件名加入索引）
        m_index.removeDocument(existing.id);
        if (!content.isEmpty()) {
            QString indexText = doc.fileName + " " + doc.fileName + " " + doc.fileName + " " + content;
            m_index.addDocument(existing.id, indexText);
        }

        m_updatedFiles++;
        emit fileProcessed(filePath, true);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR(QStringLiteral("FileScanner: failed to update file '%1' - %2")
                 .arg(filePath, QString::fromUtf8(e.what())));
        emit fileProcessed(filePath, false);
        return false;
    }
}

void FileScanner::emitProgress(const QString& currentFile) {
    Model::TaskInfo info;
    info.type = Model::TaskType::FullScan;
    info.status = Model::TaskStatus::Running;
    info.totalItems = m_totalFiles;
    info.processedItems = m_processedFiles;
    info.currentFile = currentFile;
    emit progressChanged(info);
}

} // namespace Scanner
} // namespace LocalMind
