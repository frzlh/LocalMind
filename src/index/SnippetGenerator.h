#ifndef LOCALMIND_INDEX_SNIPPET_GENERATOR_H
#define LOCALMIND_INDEX_SNIPPET_GENERATOR_H

#include <QString>
#include <QStringList>

namespace LocalMind {
namespace Index {

class SnippetGenerator {
public:
    SnippetGenerator();

    QStringList generate(const QString& text,
                         const QStringList& keywords,
                         int contextChars = 80,
                         int maxSnippets = 3) const;

    void setContextChars(int chars) { m_contextChars = chars; }
    void setMaxSnippets(int count) { m_maxSnippets = count; }
    int contextChars() const { return m_contextChars; }
    int maxSnippets() const { return m_maxSnippets; }

private:
    struct Window {
        int start = 0;
        int end = 0;
        int matchCount = 0;
        int totalLength = 0;
    };

    QList<Window> findBestWindows(const QString& text,
                                   const QStringList& keywords) const;
    QString extractSnippet(const QString& text, const Window& window) const;
    int m_contextChars = 80;
    int m_maxSnippets = 3;
};

} // namespace Index
} // namespace LocalMind

#endif // LOCALMIND_INDEX_SNIPPET_GENERATOR_H
