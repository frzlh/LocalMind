#ifndef LOCALMIND_PARSER_SQLPARSER_H
#define LOCALMIND_PARSER_SQLPARSER_H

#include "IParser.h"

namespace LocalMind {
namespace Parser {

/**
 * @brief SQL 文件解析器
 *
 * 直接读取 SQL 文本内容，不做额外处理。
 */
class SqlParser : public IParser
{
public:
    QString parse(const QString& filePath) override;
    bool supports(const QString& suffix) const override;
    QString name() const override;
};

} // namespace Parser
} // namespace LocalMind

#endif // LOCALMIND_PARSER_SQLPARSER_H
