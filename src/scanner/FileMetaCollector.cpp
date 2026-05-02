#include "FileMetaCollector.h"
#include "../utils/FileUtil.h"
#include "../utils/HashUtil.h"
#include "../utils/Logger.h"

namespace LocalMind {
namespace Scanner {

Model::FileDocument FileMetaCollector::collect(const QString& filePath, int directoryId) {
    Model::FileDocument doc;

    doc.filePath = filePath;
    doc.fileName = Utils::FileUtil::getFileName(filePath);
    doc.fileSize = Utils::FileUtil::fileSize(filePath);
    doc.fileType = Utils::FileUtil::getFileExtension(filePath);
    doc.directoryId = directoryId;
    doc.modifiedAt = Utils::FileUtil::lastModified(filePath);
    doc.status = Model::FileDocument::Normal;

    // 计算SHA-256哈希（大文件使用分块模式）
    try {
        if (doc.fileSize > 10 * 1024 * 1024) {
            doc.fileHash = Utils::HashUtil::sha256Chunked(filePath);
        } else {
            doc.fileHash = Utils::HashUtil::sha256(filePath);
        }
    } catch (const std::exception& e) {
        LOG_WARN(QStringLiteral("FileMetaCollector: hash computation failed for '%1' - %2")
                 .arg(filePath, QString::fromUtf8(e.what())));
        doc.fileHash = "";
    }

    doc.scannedAt = QDateTime::currentDateTime();
    doc.createdAt = doc.scannedAt;

    return doc;
}

bool FileMetaCollector::hasChanged(const Model::FileDocument& existing, const QString& currentPath) {
    // 文件不存在说明已被删除
    if (!Utils::FileUtil::exists(currentPath)) {
        return true;
    }

    // 如果哈希为空，使用修改时间判断
    if (existing.fileHash.isEmpty()) {
        auto currentMtime = Utils::FileUtil::lastModified(currentPath);
        return currentMtime != existing.modifiedAt;
    }

    // 先比较修改时间（快速预筛选）
    auto currentMtime = Utils::FileUtil::lastModified(currentPath);
    if (currentMtime == existing.modifiedAt) {
        return false;
    }

    // 修改时间不同，再比较哈希（精确判断）
    QString currentHash;
    auto fileSize = Utils::FileUtil::fileSize(currentPath);
    if (fileSize > 10 * 1024 * 1024) {
        currentHash = Utils::HashUtil::sha256Chunked(currentPath);
    } else {
        currentHash = Utils::HashUtil::sha256(currentPath);
    }

    return currentHash != existing.fileHash;
}

} // namespace Scanner
} // namespace LocalMind
