#include "MdParser.h"
#include "../utils/Logger.h"
#include "../utils/FileUtil.h"

#include <QRegularExpression>
#include <QStringList>

namespace LocalMind {
namespace Parser {

QString MdParser::parse(const QString& filePath)
{
    QString enc = "UTF-8";
    QString raw = Utils::FileUtil::readFile(filePath, &enc);
    if (raw.isEmpty()) {
        enc = "GBK";
        raw = Utils::FileUtil::readFile(filePath, &enc);
    }
    if (raw.isEmpty()) {
        LOG_ERROR(QString("MdParser: 无法读取文件 - %1").arg(filePath));
        return {};
    }
    return stripMarkdown(raw);
}

bool MdParser::supports(const QString& suffix) const
{
    return (suffix == "md");
}

QString MdParser::name() const
{
    return "md";
}

QString MdParser::stripMarkdown(const QString& raw)
{
    QString text = raw;

    // 1. 去除代码块 (```...```)
    QRegularExpression codeBlockRe("```[\\s\\S]*?```");
    text.replace(codeBlockRe, "\n");

    // 2. 去除行内代码 `code`
    QRegularExpression inlineCodeRe("`[^`]+`");
    text.replace(inlineCodeRe, "");

    // 3. 去除图片语法 ![alt](src)
    QRegularExpression imageRe("!\\[[^\\]]*\\]\\([^)]+\\)");
    text.replace(imageRe, "");

    // 4. 去除链接语法 [text](url)，保留 text
    QRegularExpression linkRe("\\[([^\\]]*)\\]\\([^)]+\\)");
    text.replace(linkRe, "\\1");

    // 5. 去除标题标记 (# ## ### 等)，保留标题文本
    QRegularExpression headingRe("^#{1,6}\\s+(.*)$", QRegularExpression::MultilineOption);
    text.replace(headingRe, "\\1");

    // 6. 去除分隔线 (--- ***, ___)（必须是独立一行）
    QRegularExpression hrRe("^\\s*([-*_])\\s*\\1\\s*\\1[\\s\\-_]*\\s*$", QRegularExpression::MultilineOption);
    text.replace(hrRe, "");

    // 7. 去除粗体/斜体标记
    // 先处理 **bold** 和 __bold__
    QRegularExpression boldRe("\\*\\*(.+?)\\*\\*");
    text.replace(boldRe, "\\1");
    QRegularExpression boldUnderscoreRe("__(.+?)__");
    text.replace(boldUnderscoreRe, "\\1");

    // 再处理 *italic* 和 _italic_（避免误匹配已去除粗体残留的下划线）
    QRegularExpression italicRe("\\*(.+?)\\*");
    text.replace(italicRe, "\\1");
    QRegularExpression italicUnderscoreRe("(?<!\\w)_(.+?)_(?!\\w)");
    text.replace(italicUnderscoreRe, "\\1");

    // 8. 去除列表标记 (-, *, +, 数字.)
    QRegularExpression ulistRe("^\\s*[-*+]\\s+", QRegularExpression::MultilineOption);
    text.replace(ulistRe, "");
    QRegularExpression olistRe("^\\s*\\d+\\.\\s+", QRegularExpression::MultilineOption);
    text.replace(olistRe, "");

    // 9. 去除引用标记 (>)
    QRegularExpression blockquoteRe("^\\s*>\\s?", QRegularExpression::MultilineOption);
    text.replace(blockquoteRe, "");

    // 10. 清理多余空行（连续3个以上换行变为2个）
    QRegularExpression multiNewlineRe("\n{3,}");
    text.replace(multiNewlineRe, "\n\n");

    return text.trimmed();
}

} // namespace Parser
} // namespace LocalMind
