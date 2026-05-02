#include "JsonParser.h"
#include "../utils/Logger.h"
#include "../utils/FileUtil.h"

#include <QJsonDocument>
#include <QJsonParseError>

namespace LocalMind {
namespace Parser {

QString JsonParser::parse(const QString& filePath)
{
    QString enc = "UTF-8";
    QString content = Utils::FileUtil::readFile(filePath, &enc);
    if (content.isEmpty()) {
        enc = "GBK";
        content = Utils::FileUtil::readFile(filePath, &enc);
    }
    if (content.isEmpty()) {
        LOG_ERROR(QString("JsonParser: 无法读取文件 - %1").arg(filePath));
        return {};
    }

    // 验证 JSON 格式有效性
    QJsonParseError parseError;
    QJsonDocument::fromJson(content.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        LOG_WARN(QString("JsonParser: JSON 格式无效 (行%1: %2) - %3")
                 .arg(parseError.offset)
                 .arg(parseError.errorString())
                 .arg(filePath));
        // 仍然返回原始文本
        return content;
    }

    LOG_DEBUG(QString("JsonParser: JSON 格式验证通过 - %1").arg(filePath));
    return content;
}

bool JsonParser::supports(const QString& suffix) const
{
    return (suffix == "json");
}

QString JsonParser::name() const
{
    return "json";
}

} // namespace Parser
} // namespace LocalMind
