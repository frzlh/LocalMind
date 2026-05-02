#include "Tokenizer.h"
#include "../utils/StringUtil.h"
#include "../utils/Logger.h"
#include "../utils/FileUtil.h"

#include <QFile>
#include <QTextStream>
#include <QDebug>

namespace LocalMind {
namespace Index {

Tokenizer::Tokenizer() {
    // 内置中文停用词
    static const QStringList cnStopWords = {
        "的","了","在","是","我","有","和","就","不","人","都","一","上","也","很","到",
        "说","要","去","你","会","着","没有","看","好","自己","这","他","她","它","们",
        "那","个","又","与","但","被","从","把","让","用","对","而","其","可以","已经",
        "还","将","才","则","每","各","该","本","某","此","些","什么","怎么","如何",
        "为","中","等","更","之","或","及","等","做","使","能","所","以","于","下",
        "无","没","只","因","如","却","又","呢","吧","啊","吗","哦","嗯","么"
    };
    for (const auto& w : cnStopWords) {
        m_stopWords.insert(w);
    }

    // 内置英文停用词
    static const QStringList enStopWords = {
        "a","an","the","is","are","was","were","be","been","being","have","has","had",
        "do","does","did","will","would","shall","should","can","could","may","might",
        "must","need","dare","i","me","my","we","our","you","your","he","him","his",
        "she","her","it","its","they","them","their","this","that","these","those",
        "what","which","who","whom","whose","and","or","but","not","no","nor","so",
        "if","then","than","too","very","just","about","above","after","again",
        "all","also","any","because","before","between","both","each","few","for",
        "from","how","in","into","more","most","of","on","only","other","out","over",
        "some","such","there","through","under","up","when","where","while","with",
        "to","at","by","as","of","am","an","s","t","re","ve","ll","d","m"
    };
    for (const auto& w : enStopWords) {
        m_stopWords.insert(w.toLower());
    }

    // 内置C++关键字作为词典
    static const QStringList cppKeywords = {
        "alignas","alignof","and","and_eq","asm","auto","bitand","bitor","bool","break",
        "case","catch","char","char8_t","char16_t","char32_t","class","compl","concept",
        "const","consteval","constexpr","constinit","const_cast","continue","co_await",
        "co_return","co_yield","decltype","default","delete","do","double","dynamic_cast",
        "else","enum","explicit","export","extern","false","float","for","friend","goto",
        "if","inline","int","long","mutable","namespace","new","noexcept","not","not_eq",
        "nullptr","operator","or","or_eq","private","protected","public","register",
        "reinterpret_cast","requires","return","short","signed","sizeof","static",
        "static_assert","static_cast","struct","switch","template","this","thread_local",
        "throw","true","try","typedef","typeid","typename","union","unsigned","using",
        "virtual","void","volatile","while","xor","xor_eq","override","final",
        "include","define","ifdef","ifndef","endif","pragma","Q_OBJECT","signals","slots",
        "emit","connect","disconnect","SIGNAL","SLOT","QObject","QWidget","QString",
        "QByteArray","QList","QMap","QVector","QSet","QStringList","QTimer","QThread",
        "QFile","QDir","QSqlDatabase","QSqlQuery","QNetworkAccessManager","QNetworkReply",
        "QMainWindow","QDialog","QVBoxLayout","QHBoxLayout","QSplitter","QLabel",
        "QPushButton","QLineEdit","QTextEdit","QTreeView","QListView","QMenuBar",
        "QToolBar","QStatusBar","QAction","QIcon","QPixmap","QImage","QFont","QColor",
        "QDateTime","QDate","QTime","QFileInfo","QDebug","QMutex","QMutexLocker"
    };
    for (const auto& w : cppKeywords) {
        m_dictionary.insert(w.toLower());
    }
}

QStringList Tokenizer::tokenize(const QString& text) const {
    QStringList result;
    auto pairs = tokenizeWithPositions(text);
    result.reserve(pairs.size());
    for (const auto& p : pairs) {
        result.append(p.first);
    }
    return result;
}

QList<QPair<QString, int>> Tokenizer::segmentChinese(const QString& text, bool withPositions) const {
    QList<QPair<QString, int>> result;

    int pos = 0;
    int len = text.length();

    while (pos < len) {
        // 跳过非中文字符
        QChar c = text[pos];
        if (!Utils::StringUtil::isChineseChar(c)) {
            pos++;
            continue;
        }

        // 收集连续中文字符段
        int segStart = pos;
        while (pos < len && Utils::StringUtil::isChineseChar(text[pos])) {
            pos++;
        }
        QString seg = text.mid(segStart, pos - segStart);

        // 如果有词典，优先使用词典匹配
        if (!m_dictionary.isEmpty()) {
            int segPos = 0;
            while (segPos < seg.length()) {
                // 正向最大匹配
                int matchedLen = 0;
                for (int l = m_maxWordLength; l >= 1; --l) {
                    if (segPos + l > seg.length()) continue;
                    QString word = seg.mid(segPos, l);
                    if (m_dictionary.contains(word.toLower())) {
                        matchedLen = l;
                        break;
                    }
                }
                if (matchedLen == 0) {
                    matchedLen = 1;
                }
                QString word = seg.mid(segPos, matchedLen);
                if (static_cast<int>(word.length()) >= m_minTokenLength) {
                    if (!m_enableStopWords || !isStopWord(word)) {
                        result.append(qMakePair(word.toLower(), withPositions ? segStart + segPos : -1));
                    }
                }
                segPos += matchedLen;
            }
        } else {
            // 无词典：使用 bigram + unigram 混合分词
            // bigram（相邻双字）对中文检索质量提升巨大：
            // "线程池" → bigram "线程","程池" + unigram "线","程","池"
            // BM25 中 bigram 的 IDF 远高于 unigram，自然把相关文档排到前面

            // 1. 先添加 bigram
            if (seg.length() >= 2) {
                for (int i = 0; i < seg.length() - 1; ++i) {
                    QString bigram = seg.mid(i, 2);
                    if (!m_enableStopWords || !isStopWord(bigram)) {
                        result.append(qMakePair(bigram, withPositions ? segStart + i : -1));
                    }
                }
            }

            // 2. 再添加 unigram（保持召回率）
            for (int i = 0; i < seg.length(); ++i) {
                QString unigram = seg.mid(i, 1);
                if (static_cast<int>(unigram.length()) >= m_minTokenLength) {
                    if (!m_enableStopWords || !isStopWord(unigram)) {
                        result.append(qMakePair(unigram, withPositions ? segStart + i : -1));
                    }
                }
            }
        }
    }

    return result;
}

QStringList Tokenizer::segmentEnglish(const QString& text, bool /*withPositions*/) const {
    QStringList result;
    QString currentWord;

    for (int i = 0; i < text.length(); ++i) {
        QChar c = text[i];
        if (Utils::StringUtil::isEnglishChar(c) || Utils::StringUtil::isDigitChar(c) || c == '_' || c == ':') {
            currentWord.append(c.toLower());
        } else {
            if (!currentWord.isEmpty()) {
                if (static_cast<int>(currentWord.length()) >= m_minTokenLength) {
                    if (!m_enableStopWords || !isStopWord(currentWord)) {
                        result.append(currentWord);
                    }
                }
                currentWord.clear();
            }
        }
    }

    if (!currentWord.isEmpty()) {
        if (static_cast<int>(currentWord.length()) >= m_minTokenLength) {
            if (!m_enableStopWords || !isStopWord(currentWord)) {
                result.append(currentWord);
            }
        }
    }

    return result;
}

QList<QPair<QString, int>> Tokenizer::tokenizeWithPositions(const QString& text) const {
    QList<QPair<QString, int>> result;

    // 分离中文段和英文段
    int pos = 0;
    int len = text.length();

    while (pos < len) {
        QChar c = text[pos];

        if (Utils::StringUtil::isChineseChar(c)) {
            // 找到中文段的结束位置
            int segStart = pos;
            while (pos < len && Utils::StringUtil::isChineseChar(text[pos])) {
                pos++;
            }
            QString seg = text.mid(segStart, pos - segStart);
            auto cnTokens = segmentChinese(seg, true);
            for (auto& token : cnTokens) {
                token.second += segStart; // 调整为全文中的位置
                result.append(token);
            }
        } else if (Utils::StringUtil::isEnglishChar(c) || Utils::StringUtil::isDigitChar(c)) {
            // 英文/数字段
            int segStart = pos;
            while (pos < len && (Utils::StringUtil::isEnglishChar(text[pos]) || Utils::StringUtil::isDigitChar(text[pos]) || text[pos] == '_' || text[pos] == ':')) {
                pos++;
            }
            QString seg = text.mid(segStart, pos - segStart);
            auto enTokens = segmentEnglish(seg, true);
            for (const auto& token : enTokens) {
                result.append(qMakePair(token, segStart));
            }
        } else {
            // 标点、空格等分隔符，跳过
            pos++;
        }
    }

    return result;
}

QMap<QString, int> Tokenizer::computeFrequency(const QString& text) const {
    QMap<QString, int> freq;
    auto tokens = tokenize(text);
    for (const auto& t : tokens) {
        freq[t]++;
    }
    return freq;
}

void Tokenizer::loadDictionary(const QString& dictPath) {
    QFile file(dictPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        LOG_WARN(QStringLiteral("Tokenizer: cannot open dictionary file '%1'").arg(dictPath));
        return;
    }

    QTextStream in(&file);
    in.setCodec("UTF-8");
    int count = 0;
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (!line.isEmpty()) {
            m_dictionary.insert(line.toLower());
            if (line.length() > m_maxWordLength) {
                m_maxWordLength = line.length();
            }
            count++;
        }
    }

    LOG_INFO(QStringLiteral("Tokenizer: loaded %1 words from dictionary '%2'").arg(count).arg(dictPath));
}

void Tokenizer::loadStopWords(const QString& stopWordsPath) {
    QFile file(stopWordsPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        LOG_WARN(QStringLiteral("Tokenizer: cannot open stop words file '%1'").arg(stopWordsPath));
        return;
    }

    QTextStream in(&file);
    in.setCodec("UTF-8");
    int count = 0;
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (!line.isEmpty()) {
            m_stopWords.insert(line.toLower());
            count++;
        }
    }

    LOG_INFO(QStringLiteral("Tokenizer: loaded %1 stop words from '%2'").arg(count).arg(stopWordsPath));
}

void Tokenizer::setEnableStopWords(bool enable) {
    m_enableStopWords = enable;
}

void Tokenizer::setMinTokenLength(int length) {
    m_minTokenLength = length;
}

int Tokenizer::findMaxMatch(const QString& text, int pos, int maxLen) const {
    Q_UNUSED(text);
    Q_UNUSED(pos);
    Q_UNUSED(maxLen);
    // 已在segmentChinese中内联实现
    return 0;
}

bool Tokenizer::isStopWord(const QString& word) const {
    return m_stopWords.contains(word.toLower());
}

} // namespace Index
} // namespace LocalMind
