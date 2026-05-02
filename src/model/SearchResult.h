#ifndef LOCALMIND_SEARCH_RESULT_H
#define LOCALMIND_SEARCH_RESULT_H

#include <QString>
#include <QStringList>
#include <QMap>
#include <QMetaType>
#include <QtGlobal>

namespace LocalMind {
namespace Model {

struct SearchResult {
    int docId = 0;
    QString filePath;
    QString fileName;
    QString fileType;
    double score = 0.0;
    qint64 fileSize = 0;
    QStringList snippets;
    QMap<QString, int> termFreqs;

    bool operator<(const SearchResult& other) const {
        return score > other.score;
    }
};

} // namespace Model
} // namespace LocalMind

Q_DECLARE_METATYPE(QList<LocalMind::Model::SearchResult>)

#endif // LOCALMIND_SEARCH_RESULT_H
