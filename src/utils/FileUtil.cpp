#include "FileUtil.h"

#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QTextCodec>
#include <QTextStream>
#include <QDirIterator>

namespace LocalMind {
namespace Utils {

// ============================================================================
// 文件状态查询
// ============================================================================

bool FileUtil::exists(const QString& path)
{
    return QFile::exists(path);
}

bool FileUtil::isReadable(const QString& path)
{
    QFileInfo fi(path);
    return fi.exists() && fi.isReadable();
}

bool FileUtil::isDirectory(const QString& path)
{
    QFileInfo fi(path);
    return fi.exists() && fi.isDir();
}

bool FileUtil::isFile(const QString& path)
{
    QFileInfo fi(path);
    return fi.exists() && fi.isFile();
}

bool FileUtil::isHidden(const QString& path)
{
    QFileInfo fi(path);
    return fi.exists() && fi.isHidden();
}

// ============================================================================
// 文件信息
// ============================================================================

qint64 FileUtil::fileSize(const QString& path)
{
    QFileInfo fi(path);
    if (!fi.exists() || !fi.isFile()) {
        return -1;
    }
    return fi.size();
}

QDateTime FileUtil::lastModified(const QString& path)
{
    QFileInfo fi(path);
    if (!fi.exists()) {
        return QDateTime();
    }
    return fi.lastModified();
}

// ============================================================================
// 文件读写
// ============================================================================

QString FileUtil::readFile(const QString& path, QString* encoding)
{
    QByteArray data = readFileBytes(path);
    if (data.isEmpty()) {
        return QString();
    }

    QString enc = detectEncoding(data);
    if (encoding) {
        *encoding = enc;
    }

    QTextCodec* codec = QTextCodec::codecForName(enc.toUtf8().constData());
    if (!codec) {
        codec = QTextCodec::codecForName("UTF-8");
    }
    return codec->toUnicode(data);
}

bool FileUtil::writeFile(const QString& path, const QString& content, bool append)
{
    QIODevice::OpenMode mode = QIODevice::WriteOnly | QIODevice::Text;
    if (append) {
        mode |= QIODevice::Append;
    }

    QFile file(path);
    if (!file.open(mode)) {
        return false;
    }

    QTextStream stream(&file);
    stream.setCodec("UTF-8");
    stream << content;
    stream.flush();

    file.close();
    return true;
}

QByteArray FileUtil::readFileBytes(const QString& path)
{
    QFile file(path);
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
        return QByteArray();
    }

    QByteArray data = file.readAll();
    file.close();
    return data;
}

// ============================================================================
// 编码检测
// ============================================================================

QString FileUtil::detectEncoding(const QByteArray& data)
{
    // 检查 BOM (Byte Order Mark)
    if (data.size() >= 3) {
        // UTF-8 BOM: EF BB BF
        if (static_cast<unsigned char>(data[0]) == 0xEF &&
            static_cast<unsigned char>(data[1]) == 0xBB &&
            static_cast<unsigned char>(data[2]) == 0xBF) {
            return "UTF-8";
        }
        // UTF-16 LE BOM: FF FE
        if (static_cast<unsigned char>(data[0]) == 0xFF &&
            static_cast<unsigned char>(data[1]) == 0xFE) {
            return "UTF-16LE";
        }
        // UTF-16 BE BOM: FE FF
        if (static_cast<unsigned char>(data[0]) == 0xFE &&
            static_cast<unsigned char>(data[1]) == 0xFF) {
            return "UTF-16BE";
        }
    }

    // 尝试 UTF-8 有效性检测
    bool isUtf8 = true;
    int i = 0;
    while (i < data.size()) {
        unsigned char ch = static_cast<unsigned char>(data[i]);

        if (ch <= 0x7F) {
            // ASCII 范围，直接通过
            ++i;
        } else if ((ch & 0xE0) == 0xC0) {
            // 2 字节 UTF-8
            if (i + 1 >= data.size()) { isUtf8 = false; break; }
            unsigned char ch2 = static_cast<unsigned char>(data[i + 1]);
            if ((ch2 & 0xC0) != 0x80) { isUtf8 = false; break; }
            // 排除过长编码 (C0, C1)
            if (ch < 0xC2) { isUtf8 = false; break; }
            i += 2;
        } else if ((ch & 0xF0) == 0xE0) {
            // 3 字节 UTF-8
            if (i + 2 >= data.size()) { isUtf8 = false; break; }
            unsigned char ch2 = static_cast<unsigned char>(data[i + 1]);
            unsigned char ch3 = static_cast<unsigned char>(data[i + 2]);
            if ((ch2 & 0xC0) != 0x80 || (ch3 & 0xC0) != 0x80) { isUtf8 = false; break; }
            // 排除过长编码
            if (ch == 0xE0 && ch2 < 0xA0) { isUtf8 = false; break; }
            i += 3;
        } else if ((ch & 0xF8) == 0xF0) {
            // 4 字节 UTF-8
            if (i + 3 >= data.size()) { isUtf8 = false; break; }
            unsigned char ch2 = static_cast<unsigned char>(data[i + 1]);
            unsigned char ch3 = static_cast<unsigned char>(data[i + 2]);
            unsigned char ch4 = static_cast<unsigned char>(data[i + 3]);
            if ((ch2 & 0xC0) != 0x80 || (ch3 & 0xC0) != 0x80 || (ch4 & 0xC0) != 0x80) {
                isUtf8 = false; break;
            }
            // 排除过长编码
            if (ch == 0xF0 && ch2 < 0x90) { isUtf8 = false; break; }
            if (ch > 0xF4) { isUtf8 = false; break; }
            i += 4;
        } else {
            // 无效的 UTF-8 起始字节
            isUtf8 = false;
            break;
        }
    }

    return isUtf8 ? "UTF-8" : "GBK";
}

// ============================================================================
// 文件遍历
// ============================================================================

QStringList FileUtil::listFiles(const QString& dirPath,
                                const QStringList& extensions,
                                const QStringList& excludePatterns)
{
    QDir dir(dirPath);
    if (!dir.exists()) {
        return QStringList();
    }

    QStringList results;
    QDirIterator it(dirPath,
                    QDir::Files | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);

    while (it.hasNext()) {
        it.next();
        QString filePath = it.filePath();

        // 后缀过滤
        if (!extensions.isEmpty()) {
            QString ext = getFileExtension(filePath).toLower();
            bool matched = false;
            for (const QString& e : extensions) {
                if (ext == e.toLower()) {
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                continue;
            }
        }

        // 排除模式过滤
        bool excluded = false;
        for (const QString& pattern : excludePatterns) {
            // 将 glob 模式中的 * 转换为 .* 用于简单匹配
            // 使用 QDir::match 进行 glob 匹配
            if (QDir::match(pattern, filePath) ||
                QDir::match(pattern, getFileName(filePath))) {
                excluded = true;
                break;
            }
        }
        if (excluded) {
            continue;
        }

        results.append(filePath);
    }

    return results;
}

// ============================================================================
// 格式化
// ============================================================================

QString FileUtil::formatFileSize(qint64 bytes)
{
    if (bytes < 0) {
        return "0 B";
    }

    static const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    static const int unitCount = 5;
    int unitIndex = 0;
    double size = static_cast<double>(bytes);

    while (size >= 1024.0 && unitIndex < unitCount - 1) {
        size /= 1024.0;
        ++unitIndex;
    }

    // 小于 10 时保留两位小数，否则保留一位
    if (size < 10.0) {
        return QString("%1 %2").arg(size, 0, 'f', 2).arg(units[unitIndex]);
    } else {
        return QString("%1 %2").arg(size, 0, 'f', 1).arg(units[unitIndex]);
    }
}

// ============================================================================
// 路径操作
// ============================================================================

QString FileUtil::getFileName(const QString& path)
{
    return QFileInfo(path).fileName();
}

QString FileUtil::getFileExtension(const QString& path)
{
    return QFileInfo(path).suffix().toLower();
}

QString FileUtil::getFileBaseName(const QString& path)
{
    return QFileInfo(path).completeBaseName();
}

QString FileUtil::getFileDirectory(const QString& path)
{
    return QFileInfo(path).absolutePath();
}

QString FileUtil::toNativeSeparators(const QString& path)
{
    return QDir::toNativeSeparators(path);
}

QString FileUtil::toForwardSeparators(const QString& path)
{
    return QDir::fromNativeSeparators(path).replace('\\', '/');
}

// ============================================================================
// 文件操作
// ============================================================================

bool FileUtil::ensureDirectory(const QString& dirPath)
{
    QDir dir(dirPath);
    if (dir.exists()) {
        return true;
    }
    return dir.mkpath(".");
}

bool FileUtil::copyFile(const QString& srcPath, const QString& destPath)
{
    // 确保目标目录存在
    QFileInfo destInfo(destPath);
    if (!ensureDirectory(destInfo.absolutePath())) {
        return false;
    }

    // 如果目标已存在，先删除
    if (QFile::exists(destPath)) {
        QFile::remove(destPath);
    }

    return QFile::copy(srcPath, destPath);
}

bool FileUtil::removeFile(const QString& path)
{
    if (!QFile::exists(path)) {
        return true; // 文件不存在视为删除成功
    }
    return QFile::remove(path);
}

} // namespace Utils
} // namespace LocalMind
