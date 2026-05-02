#ifndef LOCALMIND_PARSER_DOCXPARSER_H
#define LOCALMIND_PARSER_DOCXPARSER_H

#include "IParser.h"

namespace LocalMind {
namespace Parser {

/**
 * @brief DOCX 解析器
 *
 * DOCX 文件本质是 ZIP 压缩包，内含 word/document.xml。
 * 本解析器直接读取 ZIP 格式，提取 word/document.xml，
 * 使用 QXmlStreamReader 解析文本节点。
 */
class DocxParser : public IParser
{
public:
    QString parse(const QString& filePath) override;
    bool supports(const QString& suffix) const override;
    QString name() const override;

private:
    /**
     * @brief 从 ZIP 文件中提取指定文件的原始字节
     * @param zipPath ZIP 文件路径
     * @param entryName 要提取的条目名（如 "word/document.xml"）
     * @return 提取的字节数据，失败时返回空
     */
    static QByteArray extractFromZip(const QString& zipPath, const QString& entryName);

    /**
     * @brief 解析 word/document.xml 的字节内容，提取纯文本
     */
    static QString parseDocumentXml(const QByteArray& xmlData);
};

} // namespace Parser
} // namespace LocalMind

#endif // LOCALMIND_PARSER_DOCXPARSER_H
