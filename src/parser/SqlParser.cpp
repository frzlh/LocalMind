#include "SqlParser.h"
#include "../utils/Logger.h"
#include "../utils/FileUtil.h"

namespace LocalMind {
namespace Parser {

QString SqlParser::parse(const QString& filePath)
{
    QString enc = "UTF-8";
    QString content = Utils::FileUtil::readFile(filePath, &enc);
    if (content.isEmpty()) {
        enc = "GBK";
        content = Utils::FileUtil::readFile(filePath, &enc);
    }
    if (content.isEmpty()) {
        LOG_ERROR(QString("SqlParser: 无法读取文件 - %1").arg(filePath));
        return {};
    }

    LOG_DEBUG(QString("SqlParser: 读取完成，%1 字符 - %2")
              .arg(content.size()).arg(filePath));
    return content;
}

bool SqlParser::supports(const QString& suffix) const
{
    return (suffix == "sql");
}

QString SqlParser::name() const
{
    return "sql";
}

} // namespace Parser
} // namespace LocalMind
