#ifndef LOCALMIND_INDEX_INVERTED_INDEX_H
#define LOCALMIND_INDEX_INVERTED_INDEX_H

#include <QString>
#include <QStringList>
#include <QMap>
#include <QSet>
#include <QList>
#include <QPair>
#include <QMutex>

#include "Tokenizer.h"

namespace LocalMind {
namespace Storage { class IndexRepository; }
namespace Index {

struct Posting {
    int docId = 0;
    int termFrequency = 0;
    QList<int> positions;
};

struct PostingList {
    QString term;
    int documentFrequency = 0;
    QMap<int, Posting> postings;

    void addPosting(int docId, int tf, const QList<int>& positions) {
        Posting p;
        p.docId = docId;
        p.termFrequency = tf;
        p.positions = positions;
        postings.insert(docId, p);
        documentFrequency = postings.size();
    }

    void removePosting(int docId) {
        postings.remove(docId);
        documentFrequency = postings.size();
    }

    int totalFrequency() const {
        int total = 0;
        for (auto it = postings.begin(); it != postings.end(); ++it) {
            total += it.value().termFrequency;
        }
        return total;
    }

    bool isEmpty() const { return postings.isEmpty(); }
};

class InvertedIndex {
public:
    InvertedIndex();

    void addDocument(int docId, const QString& text);
    void removeDocument(int docId);
    void updateDocument(int docId, const QString& text);
    void clear();

    PostingList getPostingList(const QString& term) const;
    QMap<int, Posting> intersectPostings(const QStringList& terms) const;
    QMap<int, Posting> unionPostings(const QStringList& terms) const;

    int documentCount() const;
    int termCount() const;
    int postingCount() const;
    QSet<QString> allTerms() const;
    bool containsTerm(const QString& term) const;
    qint64 averageDocumentLength() const;
    qint64 documentLength(int docId) const;
    qint64 totalDocumentLength() const;

    void loadFromDatabase(Storage::IndexRepository& repo);
    void saveToDatabase(Storage::IndexRepository& repo) const;

    void lock() const;
    void unlock() const;

private:
    void removeFromIndex(int docId);

    QMap<QString, PostingList> m_index;
    QMap<int, qint64> m_docLengths;
    qint64 m_totalDocLength = 0;
    Tokenizer m_tokenizer;
    mutable QMutex m_mutex;
};

} // namespace Index
} // namespace LocalMind

#endif // LOCALMIND_INDEX_INVERTED_INDEX_H
