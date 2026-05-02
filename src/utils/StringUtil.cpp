#include "StringUtil.h"

#include <QRegularExpression>
#include <QStringBuilder>

namespace LocalMind {
namespace Utils {

// ============================================================================
// 大小写转换
// ============================================================================

QString StringUtil::toLower(const QString& str)
{
    return str.toLower();
}

QString StringUtil::toUpper(const QString& str)
{
    return str.toUpper();
}

// ============================================================================
// 搜索匹配
// ============================================================================

bool StringUtil::containsIgnoreCase(const QString& str, const QString& needle)
{
    return str.indexOf(needle, 0, Qt::CaseInsensitive) >= 0;
}

bool StringUtil::startsWithIgnoreCase(const QString& str, const QString& prefix)
{
    return str.startsWith(prefix, Qt::CaseInsensitive);
}

bool StringUtil::endsWithIgnoreCase(const QString& str, const QString& suffix)
{
    return str.endsWith(suffix, Qt::CaseInsensitive);
}

// ============================================================================
// 分割与合并
// ============================================================================

QStringList StringUtil::split(const QString& str, const QString& separator, bool skipEmptyParts)
{
    QString::SplitBehavior behavior = skipEmptyParts
        ? QString::SkipEmptyParts
        : QString::KeepEmptyParts;
    return str.split(separator, behavior);
}

QString StringUtil::trim(const QString& str)
{
    return str.trimmed();
}

QString StringUtil::join(const QStringList& list, const QString& separator)
{
    return list.join(separator);
}

// ============================================================================
// 字符类型判断
// ============================================================================

bool StringUtil::isChineseChar(QChar ch)
{
    ushort code = ch.unicode();
    return (code >= 0x4E00 && code <= 0x9FFF);
}

bool StringUtil::isEnglishChar(QChar ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

bool StringUtil::isDigitChar(QChar ch)
{
    return (ch >= '0' && ch <= '9');
}

bool StringUtil::isPunctuation(QChar ch)
{
    ushort code = ch.unicode();
    // 英文标点
    if ((code >= 0x21 && code <= 0x2F) ||
        (code >= 0x3A && code <= 0x40) ||
        (code >= 0x5B && code <= 0x60) ||
        (code >= 0x7B && code <= 0x7E)) {
        return true;
    }
    // 中文标点（常用范围）
    // 0x3000-0x303F: CJK 标点符号
    // 0xFF01-0xFF5E: 全角形式
    // 0x2018-0x201F: 引号类
    if ((code >= 0x3000 && code <= 0x303F) ||
        (code >= 0xFF01 && code <= 0xFF5E) ||
        (code >= 0x2018 && code <= 0x201F) ||
        code == 0x3001 || // 、
        code == 0x3002 || // 。
        code == 0xFF0C || // ，
        code == 0xFF1A || // ：
        code == 0xFF1B || // ；
        code == 0xFF1F || // ？
        code == 0xFF01 || // ！
        code == 0x2014 || // —
        code == 0x201C || // "
        code == 0x201D || // "
        code == 0x2018 || // '
        code == 0x2019) { // '
        return true;
    }
    return false;
}

// ============================================================================
// 停用词
// ============================================================================

const QSet<QString>& StringUtil::englishStopWords()
{
    static const QSet<QString> words = {
        "a", "an", "the", "is", "are", "was", "were", "be", "been", "being",
        "have", "has", "had", "do", "does", "did", "will", "would", "can",
        "could", "may", "might", "must", "shall", "should",
        "i", "me", "my", "myself", "we", "our", "ours", "ourselves",
        "you", "your", "yours", "yourself", "yourselves",
        "he", "him", "his", "himself", "she", "her", "hers", "herself",
        "it", "its", "itself", "they", "them", "their", "theirs", "themselves",
        "this", "that", "these", "those",
        "and", "or", "but", "not", "no", "nor",
        "if", "so", "in", "on", "at", "to", "of", "for", "from", "with",
        "by", "as", "up", "about", "into", "through", "during", "before",
        "after", "above", "below", "between", "out", "off", "over", "under",
        "again", "then", "once", "here", "there", "when", "where", "why",
        "how", "all", "each", "both", "few", "more", "most", "other",
        "some", "such", "than", "too", "very"
    };
    return words;
}

const QSet<QString>& StringUtil::chineseStopWords()
{
    static const QSet<QString> words = {
        "的", "了", "在", "是", "我", "有", "和", "就", "不", "都",
        "一", "上", "也", "很", "到", "说", "要", "去", "你", "会",
        "着", "没有", "看", "好", "自己", "这", "他", "她", "它", "们",
        "那", "个", "又", "与", "但", "被", "从", "把", "让", "用",
        "对", "而", "其", "可以", "已经", "还", "将", "才", "则",
        "中", "为", "以", "之", "等", "所", "及", "或",
        "啊", "吗", "吧", "呢", "嗯", "哦", "呀",
        "什么", "怎么", "哪", "哪里", "为什么", "多少",
        "没", "来", "过", "能", "得", "地", "更"
    };
    return words;
}

bool StringUtil::isStopWord(const QString& word)
{
    if (word.isEmpty()) {
        return true;
    }

    // 先尝试中文停用词（精确匹配）
    if (chineseStopWords().contains(word)) {
        return true;
    }

    // 再尝试英文停用词（大小写不敏感）
    QString lower = word.toLower();
    if (englishStopWords().contains(lower)) {
        return true;
    }

    return false;
}

// ============================================================================
// 文本截断
// ============================================================================

QString StringUtil::truncate(const QString& str, int maxLen, const QString& ellipsis)
{
    if (maxLen <= 0) {
        return QString();
    }
    if (str.length() <= maxLen) {
        return str;
    }

    int ellipsisLen = ellipsis.length();
    int cutLen = maxLen - ellipsisLen;
    if (cutLen <= 0) {
        return ellipsis.left(maxLen);
    }

    return str.left(cutLen) + ellipsis;
}

QString StringUtil::truncateMiddle(const QString& str, int maxLen, const QString& ellipsis)
{
    if (maxLen <= 0) {
        return QString();
    }
    if (str.length() <= maxLen) {
        return str;
    }

    int ellipsisLen = ellipsis.length();
    int remaining = maxLen - ellipsisLen;
    if (remaining <= 0) {
        return ellipsis.left(maxLen);
    }

    // 首尾各保留一半
    int headLen = remaining / 2;
    int tailLen = remaining - headLen;

    return str.left(headLen) + ellipsis + str.right(tailLen);
}

// ============================================================================
// 关键词高亮
// ============================================================================

QString StringUtil::highlight(const QString& text, const QStringList& keywords,
                              const QString& beforeTag, const QString& afterTag)
{
    if (keywords.isEmpty() || text.isEmpty()) {
        return text;
    }

    QString result = text;

    for (const QString& keyword : keywords) {
        if (keyword.isEmpty()) {
            continue;
        }

        // 转义正则特殊字符
        QString escaped = QRegularExpression::escape(keyword);
        QRegularExpression re(escaped, QRegularExpression::CaseInsensitiveOption);
        result = result.replace(re, beforeTag + "\\0" + afterTag);
    }

    return result;
}

// ============================================================================
// HTML 处理
// ============================================================================

QString StringUtil::stripHtml(const QString& html)
{
    QRegularExpression re("<[^>]*>");
    QString result = html;
    result.replace(re, "");
    // 合并连续空白
    result.replace(QRegularExpression("\\s+"), " ");
    return result.trimmed();
}

QString StringUtil::escapeHtml(const QString& str)
{
    QString result = str;
    result.replace("&", "&amp;");
    result.replace("<", "&lt;");
    result.replace(">", "&gt;");
    result.replace("\"", "&quot;");
    result.replace("'", "&#39;");
    return result;
}

} // namespace Utils
} // namespace LocalMind
