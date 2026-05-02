#ifndef LOCALMIND_CORE_SEARCH_MANAGER_H
#define LOCALMIND_CORE_SEARCH_MANAGER_H

#include <QObject>
#include <QString>
#include <QList>

#include "../model/SearchResult.h"
#include "../model/SearchHistory.h"

namespace LocalMind {
namespace Index { class SearchEngine; }
namespace Storage { class HistoryRepository; }

namespace Core {

class SearchManager : public QObject {
    Q_OBJECT
public:
    explicit SearchManager(Index::SearchEngine& engine,
                           Storage::HistoryRepository& historyRepo,
                           QObject* parent = nullptr);

    void search(const QString& keyword);
    void clearHistory();
    QList<Model::SearchHistory> getRecentHistory(int limit = 10);

signals:
    void searchCompleted(const QList<Model::SearchResult>& results,
                         const QString& keyword);
    void searchError(const QString& error);

private:
    Index::SearchEngine& m_engine;
    Storage::HistoryRepository& m_historyRepo;
};

} // namespace Core
} // namespace LocalMind

#endif // LOCALMIND_CORE_SEARCH_MANAGER_H
