#include "SearchEngine.h"
#include "InvertedIndex.h"
#include "BM25Ranker.h"
#include "SnippetGenerator.h"
#include "Tokenizer.h"
#include "../storage/FileRepository.h"
#include "../storage/IndexRepository.h"
#include "../model/FileDocument.h"
#include "../utils/Logger.h"
#include "../utils/ConfigManager.h"

namespace LocalMind {
namespace Index {

SearchEngine::SearchEngine(InvertedIndex& index,
                           Storage::FileRepository& fileRepo,
                           Storage::IndexRepository& indexRepo,
                           QObject* parent)
    : QObject(parent)
    , m_index(index)
    , m_fileRepo(fileRepo)
    , m_indexRepo(indexRepo)
{
    // 从配置加载BM25参数
    auto& config = Utils::ConfigManager::instance();
    m_ranker.setK1(config.get("search.bm25_k1", QVariant(1.2)).toDouble());
    m_ranker.setB(config.get("search.bm25_b", QVariant(0.75)).toDouble());
    m_snippetGen.setContextChars(config.get("search.snippetLength", QVariant(80)).toInt());
    m_snippetGen.setMaxSnippets(config.get("search.maxSnippets", QVariant(3)).toInt());
}

QList<Model::SearchResult> SearchEngine::search(const QString& query, int maxResults) {
    if (query.trimmed().isEmpty()) {
        return QList<Model::SearchResult>();
    }

    auto& config = Utils::ConfigManager::instance();
    int configuredMax = config.get("search.maxResults", QVariant(100)).toInt();
    if (maxResults <= 0 || maxResults > configuredMax) {
        maxResults = configuredMax;
    }

    LOG_INFO(QStringLiteral("SearchEngine: searching for '%1' (maxResults=%2)").arg(query).arg(maxResults));

    // 1. 分词
    QStringList queryTerms = tokenizeQuery(query);
    if (queryTerms.isEmpty()) {
        LOG_WARN(QStringLiteral("SearchEngine: no valid terms in query '%1'").arg(query));
        return QList<Model::SearchResult>();
    }

    LOG_DEBUG(QStringLiteral("SearchEngine: tokenized query: [%1]").arg(queryTerms.join(", ")));

    // 2. 从倒排索引获取候选文档
    auto postings = m_index.unionPostings(queryTerms);
    if (postings.isEmpty()) {
        LOG_INFO(QStringLiteral("SearchEngine: no results for '%1'").arg(query));
        return QList<Model::SearchResult>();
    }

    LOG_DEBUG(QStringLiteral("SearchEngine: %1 candidate documents").arg(postings.size()));

    // 3. BM25排序
    auto results = m_ranker.rank(postings, queryTerms, m_index, maxResults);

    // 4. 为每个结果填充文件信息和生成摘要
    for (auto& sr : results) {
        auto doc = m_fileRepo.findById(sr.docId);
        if (doc.isValid()) {
            sr.filePath = doc.filePath;
            sr.fileName = doc.fileName;
            sr.fileType = doc.fileType;
            sr.fileSize = doc.fileSize;

            // 生成摘要
            if (!doc.content.isEmpty()) {
                sr.snippets = m_snippetGen.generate(doc.content, queryTerms);
            }
        } else {
            LOG_WARN(QStringLiteral("SearchEngine: document id=%1 not found in database").arg(sr.docId));
        }
    }

    LOG_INFO(QStringLiteral("SearchEngine: found %1 results for '%2'").arg(results.size()).arg(query));
    return results;
}

QStringList SearchEngine::tokenizeQuery(const QString& query) {
    return m_tokenizer.tokenize(query);
}

void SearchEngine::indexDocument(int docId, const QString& text) {
    m_index.addDocument(docId, text);
}

void SearchEngine::removeDocument(int docId) {
    m_index.removeDocument(docId);
}

bool SearchEngine::isReady() const {
    return m_index.documentCount() > 0;
}

int SearchEngine::indexedDocumentCount() const {
    return m_index.documentCount();
}

int SearchEngine::indexedTermCount() const {
    return m_index.termCount();
}

void SearchEngine::saveIndex() {
    LOG_INFO("SearchEngine: saving index to database...");
    m_index.saveToDatabase(m_indexRepo);
}

void SearchEngine::loadIndex() {
    LOG_INFO("SearchEngine: loading index from database...");
    m_index.loadFromDatabase(m_indexRepo);
}

} // namespace Index
} // namespace LocalMind
