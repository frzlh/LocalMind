#include "LogParser.h"
#include "../utils/Logger.h"
#include "../utils/FileUtil.h"

#include <QFile>
#include <QFileInfo>
#include <QTextStream>

namespace LocalMind {
namespace Parser {

QString LogParser::parse(const QString& filePath)
{
    QFileInfo fi(filePath);
    if (!fi.exists()) {
        LOG_ERROR(QString("LogParser: 文件不存在 - %1").arg(filePath));
        return {};
    }

    qint64 fileSize = fi.size();
    qint64 readSize = fileSize;

    if (fileSize > MAX_READ_SIZE) {
        readSize = MAX_READ_SIZE;
        LOG_WARN(QString("LogParser: 文件大小 %1 超过 50MB 限制，仅读取前 50MB - %2")
                 .arg(Utils::FileUtil::formatFileSize(fileSize)).arg(filePath));
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        LOG_ERROR(QString("LogParser: 无法打开文件 - %1").arg(filePath));
        return {};
    }

    QByteArray data = file.read(readSize);
    file.close();

    if (data.isEmpty()) {
        LOG_ERROR(QString("LogParser: 读取文件内容为空 - %1").arg(filePath));
        return {};
    }

    QTextStream stream(data);
    stream.setCodec("UTF-8");
    QString content = stream.readAll();

    LOG_DEBUG(QString("LogParser: 读取完成，%1/%2 字符 - %3")
              .arg(content.size()).arg(fileSize).arg(filePath));
    return content;
}

bool LogParser::supports(const QString& suffix) const
{
    return (suffix == "log");
}

QString LogParser::name() const
{
    return "log";
}

} // namespace Parser
} // namespace LocalMind
