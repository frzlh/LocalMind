#ifndef LOCALMIND_AI_RETRIEVER_H
#define LOCALMIND_AI_RETRIEVER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include <QPair>

#include "../model/SearchResult.h"

namespace LocalMind {
namespace Index { class SearchEngine; }
namespace Storage { class FileRepository; }

namespace AI {

class Retriever : public QObject {
    Q_OBJECT
public:
    Retriever(Index::SearchEngine& engine,
              Storage::FileRepository& fileRepo,
              QObject* parent = nullptr);

    // 返回 QPair<文件名, 文档内容> 列表
    QList<QPair<QString, QString>> retrieve(const QString& question, int maxDocs = 5);

    QList<Model::SearchResult> getSearchResults() const;

private:
    Index::SearchEngine& m_engine;
    Storage::FileRepository& m_fileRepo;
    QList<Model::SearchResult> m_results;
};

} // namespace AI
} // namespace LocalMind

#endif // LOCALMIND_AI_RETRIEVER_H
