#ifndef LOCALMIND_INDEX_TOKENIZER_H
#define LOCALMIND_INDEX_TOKENIZER_H

#include <QString>
#include <QStringList>
#include <QSet>
#include <QMap>
#include <QList>
#include <QPair>

namespace LocalMind {
namespace Index {

class Tokenizer {
public:
    Tokenizer();

    QStringList tokenize(const QString& text) const;
    QList<QPair<QString, int>> tokenizeWithPositions(const QString& text) const;
    QMap<QString, int> computeFrequency(const QString& text) const;

    void loadDictionary(const QString& dictPath);
    void loadStopWords(const QString& stopWordsPath);

    void setEnableStopWords(bool enable);
    void setMinTokenLength(int length);
    bool enableStopWords() const { return m_enableStopWords; }
    int minTokenLength() const { return m_minTokenLength; }
    int maxWordLength() const { return m_maxWordLength; }

private:
    QList<QPair<QString, int>> segmentChinese(const QString& text, bool withPositions) const;
    QStringList segmentEnglish(const QString& text, bool withPositions) const;
    bool isStopWord(const QString& word) const;
    int findMaxMatch(const QString& text, int pos, int maxLen) const;

    QSet<QString> m_stopWords;
    QSet<QString> m_dictionary;
    bool m_enableStopWords = true;
    int m_minTokenLength = 1;
    int m_maxWordLength = 4;
};

} // namespace Index
} // namespace LocalMind

#endif // LOCALMIND_INDEX_TOKENIZER_H
