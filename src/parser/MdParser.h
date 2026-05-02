#ifndef LOCALMIND_PARSER_MDPARSER_H
#define LOCALMIND_PARSER_MDPARSER_H

#include "IParser.h"

namespace LocalMind {
namespace Parser {

/**
 * @brief Markdown 解析器
 *
 * 读取 Markdown 文件并去除语法标记，保留纯文本内容。
 */
class MdParser : public IParser
{
public:
    QString parse(const QString& filePath) override;
    bool supports(const QString& suffix) const override;
    QString name() const override;

private:
    /**
     * @brief 去除 Markdown 语法标记，保留纯文本
     */
    static QString stripMarkdown(const QString& raw);
};

} // namespace Parser
} // namespace LocalMind

#endif // LOCALMIND_PARSER_MDPARSER_H
