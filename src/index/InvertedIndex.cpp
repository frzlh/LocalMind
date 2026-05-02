#include "InvertedIndex.h"
#include "../storage/IndexRepository.h"
#include "../utils/Logger.h"

#include <QMap>
#include <QDataStream>
#include <QByteArray>

namespace LocalMind {
namespace Index {

InvertedIndex::InvertedIndex() {
}

void InvertedIndex::addDocument(int docId, const QString& text) {
    QMutexLocker locker(&m_mutex);

    // 如果文档已存在，先移除旧索引
    if (m_docLengths.contains(docId)) {
        removeFromIndex(docId);
    }

    // 分词并带位置
    auto tokens = m_tokenizer.tokenizeWithPositions(text);

    // 统计词频
    QMap<QString, int> termFreqs;
    QMap<QString, QList<int>> termPositions;
    for (const auto& pair : tokens) {
        const QString& term = pair.first;
        int pos = pair.second;
        termFreqs[term]++;
        termPositions[term].append(pos);
    }

    // 添加到倒排索引
    for (auto it = termFreqs.begin(); it != termFreqs.end(); ++it) {
        const QString& term = it.key();
        int tf = it.value();

        if (!m_index.contains(term)) {
            PostingList pl;
            pl.term = term;
            m_index.insert(term, pl);
        }

        m_index[term].addPosting(docId, tf, termPositions[term]);
    }

    // 记录文档长度
    qint64 docLen = tokens.size();
    m_docLengths[docId] = docLen;
    m_totalDocLength += docLen;
}

void InvertedIndex::removeDocument(int docId) {
    QMutexLocker locker(&m_mutex);
    removeFromIndex(docId);
}

void InvertedIndex::updateDocument(int docId, const QString& text) {
    QMutexLocker locker(&m_mutex);
    removeFromIndex(docId);

    // 重新添加
    auto tokens = m_tokenizer.tokenizeWithPositions(text);
    QMap<QString, int> termFreqs;
    QMap<QString, QList<int>> termPositions;
    for (const auto& pair : tokens) {
        termFreqs[pair.first]++;
        termPositions[pair.first].append(pair.second);
    }

    for (auto it = termFreqs.begin(); it != termFreqs.end(); ++it) {
        const QString& term = it.key();
        if (!m_index.contains(term)) {
            PostingList pl;
            pl.term = term;
            m_index.insert(term, pl);
        }
        m_index[term].addPosting(docId, it.value(), termPositions[term]);
    }

    m_docLengths[docId] = tokens.size();
    m_totalDocLength += tokens.size();
}

void InvertedIndex::clear() {
    QMutexLocker locker(&m_mutex);
    m_index.clear();
    m_docLengths.clear();
    m_totalDocLength = 0;
}

PostingList InvertedIndex::getPostingList(const QString& term) const {
    QMutexLocker locker(&m_mutex);
    QString lowerTerm = term.toLower();
    if (m_index.contains(lowerTerm)) {
        return m_index[lowerTerm];
    }
    return PostingList();
}

QMap<int, Posting> InvertedIndex::intersectPostings(const QStringList& terms) const {
    QMutexLocker locker(&m_mutex);

    if (terms.isEmpty()) return QMap<int, Posting>();

    // 获取第一个词项的posting list
    QString firstTerm = terms.first().toLower();
    if (!m_index.contains(firstTerm)) {
        return QMap<int, Posting>();
    }

    QMap<int, Posting> result = m_index[firstTerm].postings;

    // 与后续词项取交集
    for (int i = 1; i < terms.size(); ++i) {
        QString term = terms[i].toLower();
        if (!m_index.contains(term)) {
            return QMap<int, Posting>(); // 一个词项不存在则为空
        }

        const auto& currentPostings = m_index[term].postings;
        QMap<int, Posting> intersection;

        for (auto it = result.begin(); it != result.end(); ++it) {
            if (currentPostings.contains(it.key())) {
                intersection.insert(it.key(), it.value());
            }
        }

        result = intersection;
        if (result.isEmpty()) break;
    }

    return result;
}

QMap<int, Posting> InvertedIndex::unionPostings(const QStringList& terms) const {
    QMutexLocker locker(&m_mutex);

    QMap<int, Posting> result;

    for (const auto& term : terms) {
        QString lowerTerm = term.toLower();
        if (m_index.contains(lowerTerm)) {
            const auto& postings = m_index[lowerTerm].postings;
            for (auto it = postings.begin(); it != postings.end(); ++it) {
                if (!result.contains(it.key())) {
                    result.insert(it.key(), it.value());
                }
            }
        }
    }

    return result;
}

int InvertedIndex::documentCount() const {
    QMutexLocker locker(&m_mutex);
    return m_docLengths.size();
}

int InvertedIndex::termCount() const {
    QMutexLocker locker(&m_mutex);
    return m_index.size();
}

int InvertedIndex::postingCount() const {
    QMutexLocker locker(&m_mutex);
    int count = 0;
    for (auto it = m_index.begin(); it != m_index.end(); ++it) {
        count += it.value().documentFrequency;
    }
    return count;
}

QSet<QString> InvertedIndex::allTerms() const {
    QMutexLocker locker(&m_mutex);
    return m_index.keys().toSet();
}

bool InvertedIndex::containsTerm(const QString& term) const {
    QMutexLocker locker(&m_mutex);
    return m_index.contains(term.toLower());
}

qint64 InvertedIndex::averageDocumentLength() const {
    QMutexLocker locker(&m_mutex);
    if (m_docLengths.isEmpty()) return 0;
    return m_totalDocLength / m_docLengths.size();
}

qint64 InvertedIndex::documentLength(int docId) const {
    QMutexLocker locker(&m_mutex);
    return m_docLengths.value(docId, 0);
}

qint64 InvertedIndex::totalDocumentLength() const {
    QMutexLocker locker(&m_mutex);
    return m_totalDocLength;
}

void InvertedIndex::removeFromIndex(int docId) {
    m_totalDocLength -= m_docLengths.value(docId, 0);
    m_docLengths.remove(docId);

    // 从所有PostingList中移除该文档
    for (auto it = m_index.begin(); it != m_index.end(); ) {
        it.value().removePosting(docId);
        if (it.value().isEmpty()) {
            it = m_index.erase(it);
        } else {
            ++it;
        }
    }
}

void InvertedIndex::loadFromDatabase(Storage::IndexRepository& repo) {
    QMutexLocker locker(&m_mutex);

    // 先清空内存索引
    m_index.clear();
    m_docLengths.clear();
    m_totalDocLength = 0;

    // 完整恢复索引：从 index_terms 表加载所有 posting lists
    auto allTerms = repo.getAllIndexTerms();

    for (const auto& termData : allTerms) {
        // 重建 PostingList
        if (!m_index.contains(termData.term)) {
            PostingList pl;
            pl.term = termData.term;
            m_index.insert(termData.term, pl);
        }

        Posting posting;
        posting.docId = termData.docId;
        posting.termFrequency = termData.termFreq;
        // positions 仅用于高亮，不影响 BM25 搜索评分，加载时跳过

        m_index[termData.term].postings.insert(posting.docId, posting);
        m_index[termData.term].documentFrequency = m_index[termData.term].postings.size();
    }

    // 加载文档长度
    m_docLengths = repo.getAllDocLengths();
    for (auto it = m_docLengths.begin(); it != m_docLengths.end(); ++it) {
        m_totalDocLength += it.value();
    }

    LOG_INFO(QStringLiteral("InvertedIndex: loaded %1 terms, %2 documents from database")
             .arg(m_index.size()).arg(m_docLengths.size()));
}

void InvertedIndex::saveToDatabase(Storage::IndexRepository& repo) const {
    QMutexLocker locker(&m_mutex);

    LOG_INFO(QStringLiteral("InvertedIndex: saving %1 terms to database...").arg(m_index.size()));

    QList<Storage::IndexRepository::IndexTerm> terms;
    for (auto it = m_index.begin(); it != m_index.end(); ++it) {
        const auto& pl = it.value();
        for (auto pit = pl.postings.begin(); pit != pl.postings.end(); ++pit) {
            Storage::IndexRepository::IndexTerm term;
            term.term = it.key();
            term.docId = pit.key();
            term.termFreq = pit.value().termFrequency;

            // 序列化positions为QByteArray
            QByteArray ba;
            QDataStream ds(&ba, QIODevice::WriteOnly);
            ds << pit.value().positions;
            term.positions = ba;

            terms.append(term);
        }
    }

    bool ok = repo.saveBatch(terms);
    if (ok) {
        LOG_INFO(QStringLiteral("InvertedIndex: saved %1 index entries").arg(terms.size()));
    } else {
        LOG_ERROR("InvertedIndex: failed to save index to database");
    }
}

void InvertedIndex::lock() const { m_mutex.lock(); }
void InvertedIndex::unlock() const { m_mutex.unlock(); }

} // namespace Index
} // namespace LocalMind
