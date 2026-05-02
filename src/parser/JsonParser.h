#ifndef LOCALMIND_PARSER_JSONPARSER_H
#define LOCALMIND_PARSER_JSONPARSER_H

#include "IParser.h"

namespace LocalMind {
namespace Parser {

/**
 * @brief JSON 文件解析器
 *
 * 读取原始文本并验证 JSON 格式有效性。
 * 即使 JSON 无效，仍返回原始文本内容。
 */
class JsonParser : public IParser
{
public:
    QString parse(const QString& filePath) override;
    bool supports(const QString& suffix) const override;
    QString name() const override;
};

} // namespace Parser
} // namespace LocalMind

#endif // LOCALMIND_PARSER_JSONPARSER_H
