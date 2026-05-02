#ifndef LOCALMIND_PARSER_LOGPARSER_H
#define LOCALMIND_PARSER_LOGPARSER_H

#include "IParser.h"

namespace LocalMind {
namespace Parser {

/**
 * @brief 日志文件解析器
 *
 * 读取日志文件文本内容。文件超过 50MB 时仅读取前 50MB。
 */
class LogParser : public IParser
{
public:
    QString parse(const QString& filePath) override;
    bool supports(const QString& suffix) const override;
    QString name() const override;

private:
    static constexpr qint64 MAX_READ_SIZE = 50 * 1024 * 1024; // 50MB
};

} // namespace Parser
} // namespace LocalMind

#endif // LOCALMIND_PARSER_LOGPARSER_H
