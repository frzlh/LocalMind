#ifndef LOCALMIND_PARSER_CODEPARSER_H
#define LOCALMIND_PARSER_CODEPARSER_H

#include "IParser.h"

namespace LocalMind {
namespace Parser {

/**
 * @brief 源代码文件解析器
 *
 * 支持 C++ (.cpp, .h, .hpp) 文件，直接读取全部文本内容。
 * 可提取注释作为摘要前缀。
 */
class CodeParser : public IParser
{
public:
    QString parse(const QString& filePath) override;
    bool supports(const QString& suffix) const override;
    QString name() const override;
};

} // namespace Parser
} // namespace LocalMind

#endif // LOCALMIND_PARSER_CODEPARSER_H
