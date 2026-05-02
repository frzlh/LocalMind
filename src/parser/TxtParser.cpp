#include "TxtParser.h"
#include "../utils/Logger.h"
#include "../utils/FileUtil.h"

#include <QFile>
#include <QTextCodec>
#include <QFileInfo>

namespace LocalMind {
namespace Parser {

QString TxtParser::parse(const QString& filePath)
{
    // 优先使用 FileUtil 读取 UTF-8
    QString enc = "UTF-8";
    QString content = Utils::FileUtil::readFile(filePath, &enc);
    if (!content.isEmpty()) {
        return content;
    }

    // UTF-8 读取失败或内容为空，尝试 GBK 回退
    LOG_WARN(QString("TxtParser: UTF-8 读取失败或内容为空，尝试 GBK 编码回退 - %1").arg(filePath));
    enc = "GBK";
    content = Utils::FileUtil::readFile(filePath, &enc);
    if (!content.isEmpty()) {
        return content;
    }

    LOG_ERROR(QString("TxtParser: 无法读取文件 - %1").arg(filePath));
    return {};
}

bool TxtParser::supports(const QString& suffix) const
{
    return (suffix == "txt");
}

QString TxtParser::name() const
{
    return "txt";
}

} // namespace Parser
} // namespace LocalMind
