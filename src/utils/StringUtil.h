#ifndef LOCALMIND_UTILS_STRINGUTIL_H
#define LOCALMIND_UTILS_STRINGUTIL_H

#include <QString>
#include <QStringList>
#include <QSet>

namespace LocalMind {
namespace Utils {

/**
 * @brief 纯静态字符串工具类
 *
 * 提供大小写转换、搜索、分割、字符类型判断、
 * 停用词过滤、文本截断、关键词高亮和 HTML 处理等功能。
 */
class StringUtil
{
public:
    StringUtil() = delete;
    ~StringUtil() = delete;
    StringUtil(const StringUtil&) = delete;
    StringUtil& operator=(const StringUtil&) = delete;

    // ========================================================================
    // 大小写转换
    // ========================================================================

    static QString toLower(const QString& str);
    static QString toUpper(const QString& str);

    // ========================================================================
    // 搜索匹配
    // ========================================================================

    /**
     * @brief 大小写不敏感的包含检查
     */
    static bool containsIgnoreCase(const QString& str, const QString& needle);

    /**
     * @brief 大小写不敏感的前缀检查
     */
    static bool startsWithIgnoreCase(const QString& str, const QString& prefix);

    /**
     * @brief 大小写不敏感的后缀检查
     */
    static bool endsWithIgnoreCase(const QString& str, const QString& suffix);

    // ========================================================================
    // 分割与合并
    // ========================================================================

    /**
     * @brief 分割字符串
     * @param str 源字符串
     * @param separator 分隔符
     * @param skipEmptyParts 是否跳过空字符串
     */
    static QStringList split(const QString& str, const QString& separator,
                             bool skipEmptyParts = true);

    /**
     * @brief 去除字符串首尾空白
     */
    static QString trim(const QString& str);

    /**
     * @brief 用分隔符连接字符串列表
     */
    static QString join(const QStringList& list, const QString& separator);

    // ========================================================================
    // 字符类型判断
    // ========================================================================

    /**
     * @brief 判断字符是否为 CJK 统一汉字（Unicode 0x4E00 - 0x9FFF）
     */
    static bool isChineseChar(QChar ch);

    /**
     * @brief 判断字符是否为英文字母 (a-z, A-Z)
     */
    static bool isEnglishChar(QChar ch);

    /**
     * @brief 判断字符是否为数字 (0-9)
     */
    static bool isDigitChar(QChar ch);

    /**
     * @brief 判断字符是否为标点符号（中英文标点）
     */
    static bool isPunctuation(QChar ch);

    // ========================================================================
    // 停用词
    // ========================================================================

    /**
     * @brief 判断是否为停用词（内置中英文停用词集合）
     */
    static bool isStopWord(const QString& word);

    // ========================================================================
    // 文本截断
    // ========================================================================

    /**
     * @brief 从末尾截断文本并添加省略号
     * @param maxLen 最大字符数（包含省略号）
     * @param ellipsis 省略号字符串，默认 "..."
     */
    static QString truncate(const QString& str, int maxLen,
                            const QString& ellipsis = "...");

    /**
     * @brief 从中间截断文本，保留首尾部分
     * @param maxLen 最大字符数（包含省略号）
     * @param ellipsis 中间省略号字符串，默认 "..."
     */
    static QString truncateMiddle(const QString& str, int maxLen,
                                  const QString& ellipsis = "...");

    // ========================================================================
    // 关键词高亮
    // ========================================================================

    /**
     * @brief 对文本中所有关键词用 HTML 标签包裹
     * @param text 原始文本
     * @param keywords 关键词列表
     * @param beforeTag 开始标签，默认 "<b>"
     * @param afterTag 结束标签，默认 "</b>"
     * @return 包裹标签后的文本
     */
    static QString highlight(const QString& text, const QStringList& keywords,
                             const QString& beforeTag = "<b>",
                             const QString& afterTag = "</b>");

    // ========================================================================
    // HTML 处理
    // ========================================================================

    /**
     * @brief 去除文本中的 HTML 标签
     */
    static QString stripHtml(const QString& html);

    /**
     * @brief 将 HTML 特殊字符转义为实体
     * & -> &amp;  < -> &lt;  > -> &gt;  " -> &quot;  ' -> &#39;
     */
    static QString escapeHtml(const QString& str);

private:
    /**
     * @brief 初始化英文停用词集合
     */
    static const QSet<QString>& englishStopWords();

    /**
     * @brief 初始化中文停用词集合
     */
    static const QSet<QString>& chineseStopWords();
};

} // namespace Utils
} // namespace LocalMind

#endif // LOCALMIND_UTILS_STRINGUTIL_H
