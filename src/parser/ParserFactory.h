#ifndef LOCALMIND_PARSER_PARSERFACTORY_H
#define LOCALMIND_PARSER_PARSERFACTORY_H

#include <QString>
#include <QStringList>
#include <QMap>
#include <memory>

#include "IParser.h"

namespace LocalMind {
namespace Parser {

/**
 * @brief 解析器工厂（单例）
 *
 * 管理所有已注册的文件解析器，根据文件后缀自动选择合适的解析器。
 */
class ParserFactory
{
public:
    /**
     * @brief 获取单例实例
     */
    static ParserFactory& instance();

    // 禁止拷贝和移动
    ParserFactory(const ParserFactory&) = delete;
    ParserFactory& operator=(const ParserFactory&) = delete;
    ParserFactory(ParserFactory&&) = delete;
    ParserFactory& operator=(ParserFactory&&) = delete;

    /**
     * @brief 注册一个解析器，以 supports 的后缀为 key
     */
    void registerParser(std::shared_ptr<IParser> parser);

    /**
     * @brief 根据文件后缀获取对应的解析器
     * @param suffix 文件后缀（小写，不含点号）
     * @return 对应的解析器，未找到时返回 nullptr
     */
    std::shared_ptr<IParser> getParser(const QString& suffix) const;

    /**
     * @brief 自动选择解析器并解析文件
     * @param filePath 文件路径
     * @return 提取的文本，无合适解析器时返回空字符串
     */
    QString parse(const QString& filePath);

    /**
     * @brief 判断是否有解析器支持指定后缀
     */
    bool canParse(const QString& suffix) const;

    /**
     * @brief 返回所有已注册的文件后缀列表
     */
    QStringList supportedExtensions() const;

    /**
     * @brief 注册所有内置解析器
     */
    void registerDefaults();

    /// 构造函数（供 unique_ptr 使用）
    ParserFactory();

private:

    QMap<QString, std::shared_ptr<IParser>> m_parsers;
};

} // namespace Parser
} // namespace LocalMind

#endif // LOCALMIND_PARSER_PARSERFACTORY_H
