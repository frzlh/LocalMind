#ifndef LOCALMIND_FILE_DOCUMENT_H
#define LOCALMIND_FILE_DOCUMENT_H

#include <QString>
#include <QDateTime>
#include <QObject>

namespace LocalMind {
namespace Model {

struct FileDocument {
    int id = -1;
    QString filePath;
    QString fileName;
    qint64 fileSize = 0;
    QString fileHash;
    QString fileType;
    int directoryId = -1;
    QString content;
    int contentLength = 0;
    QDateTime createdAt;
    QDateTime modifiedAt;
    QDateTime scannedAt;
    int status = 0;

    enum Status { Normal = 0, Deleted = 1, PendingUpdate = 2 };

    bool isValid() const { return id > 0; }
    bool isEmpty() const { return content.isEmpty(); }
};

} // namespace Model
} // namespace LocalMind

#endif // LOCALMIND_FILE_DOCUMENT_H
