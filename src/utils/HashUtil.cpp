#include "HashUtil.h"

#include <QFile>
#include <QCryptographicHash>

namespace LocalMind {
namespace Utils {

// ============================================================================
// SHA-256
// ============================================================================

QString HashUtil::sha256(const QString& filePath)
{
    return sha256Chunked(filePath, 8 * 1024 * 1024);
}

QString HashUtil::sha256(const QByteArray& data)
{
    QByteArray hash = QCryptographicHash::hash(data, QCryptographicHash::Sha256);
    return QString::fromLatin1(hash.toHex());
}

QString HashUtil::sha256Chunked(const QString& filePath, qint64 chunkSize)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }

    QCryptographicHash hash(QCryptographicHash::Sha256);

    while (!file.atEnd()) {
        QByteArray chunk = file.read(chunkSize);
        if (chunk.isEmpty() && !file.atEnd()) {
            // 读取错误
            return QString();
        }
        hash.addData(chunk);
    }

    file.close();
    return QString::fromLatin1(hash.result().toHex());
}

// ============================================================================
// MD5
// ============================================================================

QString HashUtil::md5(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }

    QCryptographicHash hash(QCryptographicHash::Md5);

    const qint64 chunkSize = 8 * 1024 * 1024; // 8MB
    while (!file.atEnd()) {
        QByteArray chunk = file.read(chunkSize);
        if (chunk.isEmpty() && !file.atEnd()) {
            return QString();
        }
        hash.addData(chunk);
    }

    file.close();
    return QString::fromLatin1(hash.result().toHex());
}

QString HashUtil::md5(const QByteArray& data)
{
    QByteArray hash = QCryptographicHash::hash(data, QCryptographicHash::Md5);
    return QString::fromLatin1(hash.toHex());
}

} // namespace Utils
} // namespace LocalMind
