#ifndef LOCALMIND_SCANNER_FILE_SCANNER_H
#define LOCALMIND_SCANNER_FILE_SCANNER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <atomic>

#include "FileMetaCollector.h"

namespace LocalMind {
namespace Parser { class ParserFactory; }
namespace Storage { class DBManager; class FileRepository; }
namespace Index { class InvertedIndex; }
namespace Model { struct FileDocument; struct TaskInfo; }

namespace Scanner {

class FileScanner : public QObject {
    Q_OBJECT
public:
    explicit FileScanner(Parser::ParserFactory& parserFactory,
                         Storage::DBManager& dbManager,
                         Storage::FileRepository& fileRepo,
                         Index::InvertedIndex& index,
                         QObject* parent = nullptr);

    void fullScan(const QString& directory, int directoryId);
    void incrementalScan(const QString& directory, int directoryId);
    void scanAll();
    void cancel();
    bool isScanning() const;
    bool isCancelled() const;

signals:
    void progressChanged(const Model::TaskInfo& info);
    void fileDiscovered(const QString& filePath);
    void fileProcessed(const QString& filePath, bool success);
    void scanCompleted(int totalFiles, int added, int updated, int skipped);
    void scanError(const QString& error);

private:
    QStringList collectFiles(const QString& directory);
    bool shouldSkipFile(const QString& path);
    bool shouldSkipDirectory(const QString& dirPath);
    void processFile(const QString& filePath, int directoryId, bool checkExisting = true);
    bool processNewFile(const QString& filePath, int directoryId);
    bool processUpdatedFile(const Model::FileDocument& existing, const QString& filePath);
    void emitProgress(const QString& currentFile);

    Parser::ParserFactory& m_parserFactory;
    Storage::DBManager& m_dbManager;
    Storage::FileRepository& m_fileRepo;
    Index::InvertedIndex& m_index;
    FileMetaCollector m_metaCollector;

    std::atomic_bool m_cancelled{false};
    std::atomic_bool m_scanning{false};
    int m_totalFiles = 0;
    int m_processedFiles = 0;
    int m_addedFiles = 0;
    int m_updatedFiles = 0;
    int m_skippedFiles = 0;
};

} // namespace Scanner
} // namespace LocalMind

#endif // LOCALMIND_SCANNER_FILE_SCANNER_H
