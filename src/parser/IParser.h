#ifndef LOCALMIND_PARSER_IPARSER_H
#define LOCALMIND_PARSER_IPARSER_H

#include <QString>
#include <memory>

namespace LocalMind {
namespace Parser {

/**
 * @brief 解析器抽象接口
 *
 * 所有文件类型解析器必须实现此接口。
 * 解析器的职责是：读取指定路径的文件，将其内容提取为纯文本。
 */
class IParser
{
public:
    virtual ~IParser() = default;

    /**
     * @brief 解析指定文件，返回提取的文本内容
     * @param filePath 文件绝对路径
     * @return 提取的纯文本，失败时返回空字符串
     */
    virtual QString parse(const QString& filePath) = 0;

    /**
     * @brief 判断此解析器是否支持给定的文件后缀
     * @param suffix 文件后缀（不含点号，如 "txt"、"md"），已转为小写
     * @return 是否支持
     */
    virtual bool supports(const QString& suffix) const = 0;

    /**
     * @brief 返回解析器的名称标识
     */
    virtual QString name() const = 0;
};

} // namespace Parser
} // namespace LocalMind

#endif // LOCALMIND_PARSER_IPARSER_H
