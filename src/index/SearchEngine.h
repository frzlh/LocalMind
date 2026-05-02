#ifndef LOCALMIND_INDEX_SEARCH_ENGINE_H
#define LOCALMIND_INDEX_SEARCH_ENGINE_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>

#include "../model/SearchResult.h"
#include "InvertedIndex.h"
#include "BM25Ranker.h"
#include "SnippetGenerator.h"
#include "Tokenizer.h"

namespace LocalMind {
namespace Storage { class FileRepository; class IndexRepository; }
namespace Index {

class SearchEngine : public QObject {
    Q_OBJECT
public:
    SearchEngine(InvertedIndex& index,
                 Storage::FileRepository& fileRepo,
                 Storage::IndexRepository& indexRepo,
                 QObject* parent = nullptr);

    QList<Model::SearchResult> search(const QString& query, int maxResults = 100);
    QStringList tokenizeQuery(const QString& query);

    void indexDocument(int docId, const QString& text);
    void removeDocument(int docId);

    bool isReady() const;
    int indexedDocumentCount() const;
    int indexedTermCount() const;

    void saveIndex();
    void loadIndex();

    InvertedIndex& invertedIndex() { return m_index; }

private:
    InvertedIndex& m_index;
    BM25Ranker m_ranker;
    SnippetGenerator m_snippetGen;
    Storage::FileRepository& m_fileRepo;
    Storage::IndexRepository& m_indexRepo;
    Tokenizer m_tokenizer;
};

} // namespace Index
} // namespace LocalMind

#endif // LOCALMIND_INDEX_SEARCH_ENGINE_H
