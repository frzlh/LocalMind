#ifndef LOCALMIND_SEARCH_HISTORY_H
#define LOCALMIND_SEARCH_HISTORY_H

#include <QString>
#include <QDateTime>

namespace LocalMind {
namespace Model {

struct SearchHistory {
    int id = -1;
    QString keyword;
    int resultCount = 0;
    QDateTime searchedAt;

    bool isValid() const { return id > 0; }
};

} // namespace Model
} // namespace LocalMind

#endif // LOCALMIND_SEARCH_HISTORY_H
