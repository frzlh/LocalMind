#include "BM25Ranker.h"
#include "InvertedIndex.h"
#include "../utils/Logger.h"

#include <algorithm>

namespace LocalMind {
namespace Index {

BM25Ranker::BM25Ranker() = default;

void BM25Ranker::setK1(double k1) { m_k1 = k1; }
void BM25Ranker::setB(double b) { m_b = b; }

double BM25Ranker::calculateIDF(const QString& term, const InvertedIndex& index) const {
    QString lowerTerm = term.toLower();
    auto pl = index.getPostingList(lowerTerm);
    int n = pl.documentFrequency;
    int N = index.documentCount();

    if (n == 0 || N == 0) return 0.0;

    // Robertson-Spärck Jones IDF (避免负值)
    double idf = std::log(static_cast<double>(N - n + 0.5) / static_cast<double>(n + 0.5) + 1.0);
    return idf;
}

double BM25Ranker::score(int docId, const QStringList& queryTerms,
                         const InvertedIndex& index) const {
    double totalScore = 0.0;
    qint64 docLen = index.documentLength(docId);
    double avgDocLen = static_cast<double>(index.averageDocumentLength());

    if (avgDocLen == 0.0) return 0.0;

    for (const auto& term : queryTerms) {
        auto pl = index.getPostingList(term);
        if (pl.isEmpty()) continue;

        double idf = calculateIDF(term, index);

        int tf = 0;
        if (pl.postings.contains(docId)) {
            tf = pl.postings[docId].termFrequency;
        }
        if (tf == 0) continue;

        double numerator = static_cast<double>(tf) * (m_k1 + 1.0);
        double denominator = static_cast<double>(tf)
            + m_k1 * (1.0 - m_b + m_b * static_cast<double>(docLen) / avgDocLen);

        totalScore += idf * numerator / denominator;
    }

    return totalScore;
}

QList<Model::SearchResult> BM25Ranker::rank(
    const QMap<int, Posting>& postings,
    const QStringList& queryTerms,
    const InvertedIndex& index,
    int maxResults) const {

    QList<Model::SearchResult> results;

    for (auto it = postings.begin(); it != postings.end(); ++it) {
        Model::SearchResult sr;
        sr.docId = it.key();

        // 计算BM25评分
        sr.score = score(it.key(), queryTerms, index);

        // 收集词频信息
        for (const auto& term : queryTerms) {
            auto pl = index.getPostingList(term);
            if (pl.postings.contains(it.key())) {
                sr.termFreqs[term] = pl.postings[it.key()].termFrequency;
            }
        }

        results.append(sr);
    }

    // 按BM25评分降序排序
    std::sort(results.begin(), results.end(),
              [](const Model::SearchResult& a, const Model::SearchResult& b) {
                  return a.score > b.score;
              });

    // 限制结果数量
    if (results.size() > maxResults) {
        results = results.mid(0, maxResults);
    }

    return results;
}

} // namespace Index
} // namespace LocalMind
