#ifndef LOCALMIND_SCANNER_DIRECTORY_WATCHER_H
#define LOCALMIND_SCANNER_DIRECTORY_WATCHER_H

#include <QObject>
#include <QFileSystemWatcher>
#include <QTimer>
#include <QStringList>
#include <QMap>
#include <QDateTime>

namespace LocalMind {
namespace Scanner {
class FileScanner;
}

namespace Scanner {

class DirectoryWatcher : public QObject {
    Q_OBJECT
public:
    explicit DirectoryWatcher(FileScanner& scanner, QObject* parent = nullptr);

    void watch(const QString& directory);
    void unwatch(const QString& directory);
    void unwatchAll();
    QStringList watchedDirectories() const;

signals:
    void fileChanged(const QString& path);
    void directoryChanged(const QString& path);

private slots:
    void onFileChanged(const QString& path);
    void onDirectoryChanged(const QString& path);
    void processPendingChanges();

private:
    QFileSystemWatcher m_watcher;
    FileScanner& m_scanner;
    QTimer m_debounceTimer;
    QStringList m_pendingChanges;
    QMap<QString, QDateTime> m_lastProcessed;
    static const int DEBOUNCE_INTERVAL_MS = 2000;
};

} // namespace Scanner
} // namespace LocalMind

#endif // LOCALMIND_SCANNER_DIRECTORY_WATCHER_H
