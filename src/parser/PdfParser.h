#ifndef LOCALMIND_PARSER_PDFPARSER_H
#define LOCALMIND_PARSER_PDFPARSER_H

#include "IParser.h"

namespace LocalMind {
namespace Parser {

/**
 * @brief PDF 解析器
 *
 * Qt 5.12 没有 QPdfDocument，使用 pdftotext (Poppler) 或内置备用文本提取。
 * 推荐安装 Poppler 工具包以获得最佳 PDF 解析效果。
 */
class PdfParser : public IParser
{
public:
    QString parse(const QString& filePath) override;
    bool supports(const QString& suffix) const override;
    QString name() const override;

private:
    QString extractTextFallback(const QString& filePath);
};

} // namespace Parser
} // namespace LocalMind

#endif // LOCALMIND_PARSER_PDFPARSER_H
