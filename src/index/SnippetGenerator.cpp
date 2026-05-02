#include "SnippetGenerator.h"
#include "../utils/StringUtil.h"

#include <QRegularExpression>
#include <algorithm>

namespace LocalMind {
namespace Index {

SnippetGenerator::SnippetGenerator() = default;

QStringList SnippetGenerator::generate(const QString& text,
                                        const QStringList& keywords,
                                        int contextChars,
                                        int maxSnippets) const {
    if (text.isEmpty() || keywords.isEmpty()) {
        return QStringList();
    }

    if (text.length() <= contextChars * 2 + maxSnippets * 20) {
        // 文本足够短，直接返回全文
        return QStringList(text);
    }

    // 找到所有关键词在文本中的位置
    QList<Window> windows = findBestWindows(text, keywords);
    if (windows.isEmpty()) {
        // 没有匹配，返回文本开头
        return QStringList(Utils::StringUtil::truncate(text, contextChars * 2, "..."));
    }

    // 排序窗口（按匹配数降序）
    std::sort(windows.begin(), windows.end(),
              [](const Window& a, const Window& b) {
                  return a.matchCount > b.matchCount;
              });

    // 合并重叠窗口
    QList<Window> merged;
    for (const auto& w : windows) {
        bool overlapped = false;
        for (auto& m : merged) {
            if (w.start <= m.end + contextChars && w.end >= m.start - contextChars) {
                m.start = std::min(m.start, w.start);
                m.end = std::max(m.end, w.end);
                m.matchCount += w.matchCount;
                overlapped = true;
                break;
            }
        }
        if (!overlapped) {
            merged.append(w);
        }
    }

    // 取前maxSnippets个
    if (merged.size() > maxSnippets) {
        merged = merged.mid(0, maxSnippets);
    }

    // 提取片段
    QStringList snippets;
    for (const auto& w : merged) {
        snippets.append(extractSnippet(text, w));
    }

    return snippets;
}

QList<SnippetGenerator::Window> SnippetGenerator::findBestWindows(
    const QString& text, const QStringList& keywords) const {

    QList<Window> windows;
    QString lowerText = text.toLower();

    for (const auto& keyword : keywords) {
        QString lowerKw = keyword.toLower();
        if (lowerKw.isEmpty()) continue;

        int searchPos = 0;
        while (true) {
            int idx = lowerText.indexOf(lowerKw, searchPos);
            if (idx < 0) break;

            Window w;
            w.start = std::max(0, idx - m_contextChars);
            w.end = std::min(text.length(), idx + lowerKw.length() + m_contextChars);
            w.matchCount = 1;
            w.totalLength = w.end - w.start;

            windows.append(w);
            searchPos = idx + 1;
        }
    }

    return windows;
}

QString SnippetGenerator::extractSnippet(const QString& text, const Window& window) const {
    QString snippet = text.mid(window.start, window.end - window.start);

    // 不在单词/字符中间截断
    if (window.start > 0 && !snippet.startsWith(' ') && !snippet.startsWith('\n')) {
        // 尝试找到前一个空格
        int spaceIdx = snippet.indexOf(' ');
        if (spaceIdx > 0 && spaceIdx < 30) {
            snippet = snippet.mid(spaceIdx + 1);
        } else {
            snippet.prepend("...");
        }
    }

    if (window.end < text.length() && !snippet.endsWith(' ') && !snippet.endsWith('\n')) {
        int spaceIdx = snippet.lastIndexOf(' ');
        if (spaceIdx > 0 && spaceIdx > snippet.length() - 30) {
            snippet = snippet.left(spaceIdx);
        }
        snippet.append("...");
    }

    if (window.start > 0 && !snippet.startsWith("...")) {
        snippet.prepend("...");
    }
    if (window.end < text.length() && !snippet.endsWith("...")) {
        snippet.append("...");
    }

    return snippet.trimmed();
}

} // namespace Index
} // namespace LocalMind
