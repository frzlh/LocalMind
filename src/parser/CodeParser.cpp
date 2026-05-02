#include "CodeParser.h"
#include "../utils/Logger.h"
#include "../utils/FileUtil.h"

#include <QFileInfo>
#include <QRegularExpression>
#include <QStringList>

namespace LocalMind {
namespace Parser {

QString CodeParser::parse(const QString& filePath)
{
    QString enc = "UTF-8";
    QString content = Utils::FileUtil::readFile(filePath, &enc);
    if (content.isEmpty()) {
        enc = "GBK";
        content = Utils::FileUtil::readFile(filePath, &enc);
    }
    if (content.isEmpty()) {
        LOG_ERROR(QString("CodeParser: 无法读取文件 - %1").arg(filePath));
        return {};
    }

    LOG_DEBUG(QString("CodeParser: 读取完成，%1 字符 - %2")
              .arg(content.size()).arg(filePath));
    return content;
}

bool CodeParser::supports(const QString& suffix) const
{
    return (suffix == "cpp" || suffix == "h" || suffix == "hpp");
}

QString CodeParser::name() const
{
    return "cpp";
}

} // namespace Parser
} // namespace LocalMind
