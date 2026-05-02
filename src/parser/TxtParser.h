#ifndef LOCALMIND_PARSER_TXTPARSER_H
#define LOCALMIND_PARSER_TXTPARSER_H

#include "IParser.h"

namespace LocalMind {
namespace Parser {

/**
 * @brief 纯文本解析器
 *
 * 读取 UTF-8 文本，失败时回退 GBK 编码。
 */
class TxtParser : public IParser
{
public:
    QString parse(const QString& filePath) override;
    bool supports(const QString& suffix) const override;
    QString name() const override;
};

} // namespace Parser
} // namespace LocalMind

#endif // LOCALMIND_PARSER_TXTPARSER_H
