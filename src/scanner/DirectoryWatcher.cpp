#include "DirectoryWatcher.h"
#include "FileScanner.h"
#include "../utils/Logger.h"
#include "../utils/FileUtil.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

namespace LocalMind {
namespace Scanner {

DirectoryWatcher::DirectoryWatcher(FileScanner& scanner, QObject* parent)
    : QObject(parent)
    , m_scanner(scanner)
{
    // 防抖定时器：文件变化后等待2秒再处理，合并短时间内的大量变更
    m_debounceTimer.setSingleShot(true);
    m_debounceTimer.setInterval(DEBOUNCE_INTERVAL_MS);

    connect(&m_debounceTimer, &QTimer::timeout, this, &DirectoryWatcher::processPendingChanges);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &DirectoryWatcher::onFileChanged);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &DirectoryWatcher::onDirectoryChanged);

    LOG_INFO("DirectoryWatcher: initialized");
}

void DirectoryWatcher::watch(const QString& directory) {
    QString normalizedDir = Utils::FileUtil::toNativeSeparators(QDir(directory).absolutePath());

    if (m_watcher.directories().contains(normalizedDir)) {
        LOG_DEBUG(QStringLiteral("DirectoryWatcher: already watching '%1'").arg(normalizedDir));
        return;
    }

    if (!m_watcher.addPath(normalizedDir)) {
        LOG_ERROR(QStringLiteral("DirectoryWatcher: failed to watch '%1'").arg(normalizedDir));
        return;
    }

    // 递归监听子目录
    QDirIterator it(normalizedDir, QDir::Dirs | QDir::NoDotAndDotDot,
                     QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QString subDir = it.next();
        if (!m_watcher.addPath(subDir)) {
            LOG_WARN(QStringLiteral("DirectoryWatcher: failed to watch subdirectory '%1'").arg(subDir));
        }
    }

    LOG_INFO(QStringLiteral("DirectoryWatcher: now watching '%1'").arg(normalizedDir));
}

void DirectoryWatcher::unwatch(const QString& directory) {
    QString normalizedDir = Utils::FileUtil::toNativeSeparators(QDir(directory).absolutePath());

    // 移除目录和所有子目录的监听
    QStringList dirsToRemove;
    for (const auto& watched : m_watcher.directories()) {
        if (watched.startsWith(normalizedDir)) {
            dirsToRemove.append(watched);
        }
    }

    for (const auto& d : dirsToRemove) {
        m_watcher.removePath(d);
    }

    // 移除文件监听
    QStringList filesToRemove;
    for (const auto& watched : m_watcher.files()) {
        if (watched.startsWith(normalizedDir)) {
            filesToRemove.append(watched);
        }
    }

    for (const auto& f : filesToRemove) {
        m_watcher.removePath(f);
    }

    LOG_INFO(QStringLiteral("DirectoryWatcher: stopped watching '%1'").arg(normalizedDir));
}

void DirectoryWatcher::unwatchAll() {
    m_watcher.removePaths(m_watcher.directories());
    m_watcher.removePaths(m_watcher.files());
    m_pendingChanges.clear();
    m_lastProcessed.clear();
    LOG_INFO("DirectoryWatcher: stopped watching all directories");
}

QStringList DirectoryWatcher::watchedDirectories() const {
    return m_watcher.directories();
}

void DirectoryWatcher::onFileChanged(const QString& path) {
    QFileInfo fi(path);
    if (!fi.exists()) {
        // 文件被删除，直接记录
        m_pendingChanges.append(path);
        emit fileChanged(path);
        if (!m_debounceTimer.isActive()) {
            m_debounceTimer.start();
        }
        return;
    }

    // 防抖：检查是否刚处理过
    auto it = m_lastProcessed.find(path);
    if (it != m_lastProcessed.end()) {
        QDateTime lastTime = it.value();
        if (lastTime.msecsTo(QDateTime::currentDateTime()) < DEBOUNCE_INTERVAL_MS) {
            return;
        }
    }

    m_pendingChanges.append(path);
    emit fileChanged(path);

    if (!m_debounceTimer.isActive()) {
        m_debounceTimer.start();
    }
}

void DirectoryWatcher::onDirectoryChanged(const QString& path) {
    // 目录变化可能意味着新文件或子目录的增删
    // 重新监听新的子目录
    QDir dir(path);
    if (dir.exists()) {
        QDirIterator it(path, QDir::Dirs | QDir::NoDotAndDotDot,
                         QDirIterator::Subdirectories);
        while (it.hasNext()) {
            QString subDir = it.next();
            if (!m_watcher.directories().contains(subDir)) {
                m_watcher.addPath(subDir);
            }
        }
    }

    emit directoryChanged(path);
}

void DirectoryWatcher::processPendingChanges() {
    if (m_pendingChanges.isEmpty()) return;

    LOG_INFO(QStringLiteral("DirectoryWatcher: processing %1 pending changes")
             .arg(m_pendingChanges.size()));

    for (const auto& path : m_pendingChanges) {
        m_lastProcessed[path] = QDateTime::currentDateTime();

        QFileInfo fi(path);
        if (!fi.exists()) {
            // 文件已删除，由增量扫描处理
            LOG_DEBUG(QStringLiteral("DirectoryWatcher: file deleted '%1'").arg(path));
        }
    }

    // 触发增量扫描（由AppController协调处理具体哪个目录）
    // 这里只通知有变化发生
    m_pendingChanges.clear();
}

} // namespace Scanner
} // namespace LocalMind
