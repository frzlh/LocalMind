#include "DocxParser.h"
#include "../utils/Logger.h"

#include <QFile>
#include <QFileInfo>
#include <QByteArray>
#include <QDataStream>
#include <QXmlStreamReader>
#include <QBuffer>
#include <QTextStream>
#include <QRegularExpression>
#include <zlib.h>

namespace LocalMind {
namespace Parser {

// ============================================================================
// ZIP 格式常量
// ============================================================================
static constexpr quint32 ZIP_LOCAL_FILE_HEADER_SIG   = 0x04034b50;
static constexpr quint32 ZIP_LOCAL_DIR_HEADER_SIG     = 0x02014b50;
static constexpr quint32 ZIP_END_OF_CENTRAL_DIR_SIG   = 0x06054b50;
static constexpr quint32 ZIP_LOCAL_HEADER_SIZE        = 30; // 最小本地文件头大小

// ============================================================================
// 辅助：读取小端序整数
// ============================================================================
static quint16 readUInt16LE(const char *data)
{
    const auto *p = reinterpret_cast<const unsigned char *>(data);
    return static_cast<quint16>(p[0] | (p[1] << 8));
}

static quint32 readUInt32LE(const char *data)
{
    const auto *p = reinterpret_cast<const unsigned char *>(data);
    return static_cast<quint32>(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24));
}

// ============================================================================
// extractFromZip: 直接解析 ZIP 本地文件头，提取指定条目
// ============================================================================
QByteArray DocxParser::extractFromZip(const QString& zipPath, const QString& entryName)
{
    QFile file(zipPath);
    if (!file.open(QIODevice::ReadOnly)) {
        LOG_ERROR(QString("DocxParser: 无法打开 ZIP 文件 - %1").arg(zipPath));
        return {};
    }

    QByteArray zipData = file.readAll();
    file.close();

    if (zipData.size() < ZIP_LOCAL_HEADER_SIZE) {
        LOG_ERROR("DocxParser: 文件太小，不是有效的 ZIP");
        return {};
    }

    // 验证 ZIP 头部签名
    quint32 sig = readUInt32LE(zipData.constData());
    if (sig != ZIP_LOCAL_FILE_HEADER_SIG) {
        LOG_ERROR("DocxParser: 无效的 ZIP 文件头签名");
        return {};
    }

    const char *data = zipData.constData();
    qint64 pos = 0;
    qint64 fileSize = zipData.size();

    while (pos < fileSize - 4) {
        sig = readUInt32LE(data + pos);
        if (sig != ZIP_LOCAL_FILE_HEADER_SIG) {
            // 不再是本地文件头，可能到了中央目录
            break;
        }

        if (pos + ZIP_LOCAL_HEADER_SIZE > fileSize) {
            break;
        }

        quint16 fnameLen   = readUInt16LE(data + pos + 26);
        quint16 extraLen   = readUInt16LE(data + pos + 28);
        quint16 compMethod = readUInt16LE(data + pos + 8);
        quint32 compSize   = readUInt32LE(data + pos + 18);
        quint32 uncompSize = readUInt32LE(data + pos + 22);

        qint64 headerEnd = pos + ZIP_LOCAL_HEADER_SIZE + fnameLen + extraLen;
        if (headerEnd + static_cast<qint64>(compSize) > fileSize) {
            pos++;
            continue;
        }

        QString fileName = QString::fromUtf8(data + pos + ZIP_LOCAL_HEADER_SIZE, fnameLen);
        fileName.replace('\\', '/'); // 统一路径分隔符

        if (fileName.compare(entryName, Qt::CaseInsensitive) == 0) {
            QByteArray compressedData(data + headerEnd, static_cast<int>(compSize));

            if (compMethod == 0) {
                // Store（无压缩），直接返回
                LOG_INFO(QString("DocxParser: 找到条目 '%1' (无压缩, %2 字节)")
                         .arg(entryName).arg(uncompSize));
                return compressedData;
            } else if (compMethod == 8) {
                // Deflate 压缩，使用 zlib 的 inflate 解压 raw Deflate (RFC 1951)
                z_stream strm;
                memset(&strm, 0, sizeof(strm));
                strm.next_in = reinterpret_cast<Bytef*>(compressedData.data());
                strm.avail_in = static_cast<uInt>(compressedData.size());

                // windowBits = -15 表示 raw deflate（无 zlib/gzip 头）
                if (inflateInit2(&strm, -MAX_WBITS) != Z_OK) {
                    LOG_ERROR(QString("DocxParser: inflateInit2 失败 - %1").arg(entryName));
                    return {};
                }

                QByteArray decompressed;
                decompressed.resize(static_cast<int>(uncompSize));
                strm.next_out = reinterpret_cast<Bytef*>(decompressed.data());
                strm.avail_out = static_cast<uInt>(decompressed.size());

                int ret = inflate(&strm, Z_FINISH);
                inflateEnd(&strm);

                if (ret == Z_STREAM_END || ret == Z_OK) {
                    decompressed.resize(strm.total_out);
                    LOG_INFO(QString("DocxParser: 找到条目 '%1' (Deflate, 解压后 %2 字节)")
                             .arg(entryName).arg(decompressed.size()));
                    return decompressed;
                } else {
                    LOG_ERROR(QString("DocxParser: inflate 失败 (ret=%1) - %2").arg(ret).arg(entryName));
                    return {};
                }
            } else {
                LOG_ERROR(QString("DocxParser: 不支持的压缩方法 %1 (条目: %2)")
                          .arg(compMethod).arg(entryName));
                return {};
            }
        }

        // 移动到下一个本地文件头
        pos = headerEnd + static_cast<qint64>(compSize);
    }

    LOG_WARN(QString("DocxParser: 在 ZIP 中未找到条目 '%1'").arg(entryName));
    return {};
}

// ============================================================================
// parseDocumentXml: 解析 word/document.xml 提取文本
// ============================================================================
QString DocxParser::parseDocumentXml(const QByteArray& xmlData)
{
    QBuffer buffer;
    buffer.setData(xmlData);
    buffer.open(QIODevice::ReadOnly);

    QXmlStreamReader xml(&buffer);
    QString text;
    QString currentPara;

    while (!xml.atEnd()) {
        xml.readNext();

        if (xml.isStartElement()) {
            // <w:p> 段落开始
            if (xml.qualifiedName() == QLatin1String("w:p")) {
                currentPara.clear();
            }
            // <w:br> 或 <w:br/> 换行
            else if (xml.qualifiedName() == QLatin1String("w:br")) {
                currentPara.append('\n');
            }
            // <w:tab/> 制表符
            else if (xml.qualifiedName() == QLatin1String("w:tab")) {
                currentPara.append('\t');
            }
        }
        else if (xml.isCharacters()) {
            // 文本节点
            currentPara.append(xml.text().toString());
        }
        else if (xml.isEndElement()) {
            if (xml.qualifiedName() == QLatin1String("w:p")) {
                // 段落结束，添加到结果
                QString trimmed = currentPara.trimmed();
                if (!trimmed.isEmpty()) {
                    if (!text.isEmpty()) {
                        text.append('\n');
                    }
                    text.append(trimmed);
                }
                currentPara.clear();
            }
        }
    }

    if (xml.hasError()) {
        LOG_WARN(QString("DocxParser: XML 解析警告: %1").arg(xml.errorString()));
    }

    return text;
}

// ============================================================================
// IParser 接口实现
// ============================================================================
QString DocxParser::parse(const QString& filePath)
{
    QFileInfo fi(filePath);
    if (!fi.exists()) {
        LOG_ERROR(QString("DocxParser: 文件不存在 - %1").arg(filePath));
        return {};
    }

    // 验证 ZIP 头部
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly) || file.size() < 4) {
        LOG_ERROR(QString("DocxParser: 无法打开文件 - %1").arg(filePath));
        return {};
    }
    QByteArray header = file.read(4);
    file.close();

    quint32 sig = readUInt32LE(header.constData());
    if (sig != ZIP_LOCAL_FILE_HEADER_SIG) {
        LOG_ERROR(QString("DocxParser: 文件不是有效的 ZIP/DOCX 格式 - %1").arg(filePath));
        return {};
    }

    // 从 ZIP 中提取 word/document.xml
    QByteArray xmlData = extractFromZip(filePath, "word/document.xml");
    if (xmlData.isEmpty()) {
        LOG_ERROR(QString("DocxParser: 无法从 DOCX 中提取 document.xml - %1").arg(filePath));
        return {};
    }

    // 解析 XML 提取文本
    QString result = parseDocumentXml(xmlData);
    LOG_INFO(QString("DocxParser: 解析完成，提取 %1 字符 - %2")
             .arg(result.size()).arg(filePath));
    return result;
}

bool DocxParser::supports(const QString& suffix) const
{
    return (suffix == "docx");
}

QString DocxParser::name() const
{
    return "docx";
}

} // namespace Parser
} // namespace LocalMind
