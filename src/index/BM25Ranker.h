#ifndef LOCALMIND_INDEX_BM25_RANKER_H
#define LOCALMIND_INDEX_BM25_RANKER_H

#include <QString>
#include <QStringList>
#include <QList>
#include <QMap>
#include <cmath>

#include "../model/SearchResult.h"
#include "InvertedIndex.h"

namespace LocalMind {
namespace Index {

class BM25Ranker {
public:
    BM25Ranker();

    void setK1(double k1);
    void setB(double b);
    double k1() const { return m_k1; }
    double b() const { return m_b; }

    double score(int docId, const QStringList& queryTerms,
                 const InvertedIndex& index) const;

    QList<Model::SearchResult> rank(
        const QMap<int, Posting>& postings,
        const QStringList& queryTerms,
        const InvertedIndex& index,
        int maxResults = 100) const;

private:
    double calculateIDF(const QString& term, const InvertedIndex& index) const;

    double m_k1 = 1.2;
    double m_b = 0.75;
};

} // namespace Index
} // namespace LocalMind

#endif // LOCALMIND_INDEX_BM25_RANKER_H
