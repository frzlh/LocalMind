#include "Retriever.h"
#include "../index/SearchEngine.h"
#include "../storage/FileRepository.h"
#include "../model/SearchResult.h"
#include "../utils/Logger.h"

namespace LocalMind {
namespace AI {

Retriever::Retriever(Index::SearchEngine& engine,
                     Storage::FileRepository& fileRepo,
                     QObject* parent)
    : QObject(parent), m_engine(engine), m_fileRepo(fileRepo)
{
}

QList<QPair<QString, QString>> Retriever::retrieve(const QString& question, int maxDocs)
{
    m_results = m_engine.search(question, maxDocs);
    QList<QPair<QString, QString>> context;
    for (const auto& r : m_results) {
        auto doc = m_fileRepo.findById(r.docId);
        if (doc.isValid() && !doc.content.isEmpty()) {
            // 检索阶段就截断过长内容，减少传递到 PromptBuilder 的数据量
            QString content = doc.content;
            if (content.length() > 2000) {
                content = content.left(2000) + QStringLiteral("...(内容已截断)");
            }
            context.append(qMakePair(doc.fileName, content));
        }
    }
    LOG_INFO(QString("Retriever: retrieved %1 documents for question").arg(context.size()));
    return context;
}

QList<Model::SearchResult> Retriever::getSearchResults() const
{
    return m_results;
}

} // namespace AI
} // namespace LocalMind
