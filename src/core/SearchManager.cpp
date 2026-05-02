#include "SearchManager.h"
#include "../index/SearchEngine.h"
#include "../storage/HistoryRepository.h"
#include "../utils/Logger.h"

namespace LocalMind {
namespace Core {

SearchManager::SearchManager(Index::SearchEngine& engine,
                             Storage::HistoryRepository& historyRepo,
                             QObject* parent)
    : QObject(parent)
    , m_engine(engine)
    , m_historyRepo(historyRepo) {
}

void SearchManager::search(const QString& keyword) {
    if (keyword.trimmed().isEmpty()) {
        return;
    }

    LOG_INFO(QStringLiteral("SearchManager: searching for '%1'").arg(keyword));

    try {
        auto results = m_engine.search(keyword, 100);

        // 保存搜索历史
        Model::SearchHistory history;
        history.keyword = keyword;
        history.resultCount = results.size();
        m_historyRepo.insertSearch(history);

        LOG_INFO(QStringLiteral("SearchManager: found %1 results for '%2'")
                 .arg(results.size()).arg(keyword));

        emit searchCompleted(results, keyword);
    } catch (const std::exception& e) {
        QString errorMsg = QString::fromUtf8(e.what());
        LOG_ERROR(QStringLiteral("SearchManager: search error - %1").arg(errorMsg));
        emit searchError(errorMsg);
    }
}

void SearchManager::clearHistory() {
    m_historyRepo.clearSearchHistory();
    LOG_INFO("SearchManager: search history cleared");
}

QList<Model::SearchHistory> SearchManager::getRecentHistory(int limit) {
    return m_historyRepo.getRecentSearches(limit);
}

} // namespace Core
} // namespace LocalMind
