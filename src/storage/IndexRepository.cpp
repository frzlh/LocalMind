#include "IndexRepository.h"
#include "DBManager.h"
#include "../utils/Logger.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QDataStream>
#include <QBuffer>
#include <QVariant>

namespace LocalMind {
namespace Storage {

IndexRepository::IndexRepository(DBManager& db)
    : m_db(db)
{
}

bool IndexRepository::saveTerm(const IndexTerm& term)
{
    QSqlQuery q = m_db.prepare(
        "INSERT OR REPLACE INTO index_terms (term, doc_id, term_freq, positions) "
        "VALUES (?, ?, ?, ?);"
    );

    q.addBindValue(term.term);
    q.addBindValue(term.docId);
    q.addBindValue(term.termFreq);
    q.addBindValue(term.positions);

    if (!q.exec()) {
        LOG_ERROR(QString("保存索引项失败(term=%1, docId=%2): %3")
            .arg(term.term).arg(term.docId).arg(q.lastError().text()));
        return false;
    }

    return true;
}

bool IndexRepository::saveBatch(const QList<IndexTerm>& terms)
{
    if (terms.isEmpty()) {
        return true;
    }

    if (!m_db.transaction()) {
        LOG_ERROR("批量保存索引: 开始事务失败");
        return false;
    }

    QSqlQuery q = m_db.prepare(
        "INSERT OR REPLACE INTO index_terms (term, doc_id, term_freq, positions) "
        "VALUES (?, ?, ?, ?);"
    );

    bool allSuccess = true;
    for (const IndexTerm& term : terms) {
        // 使用 bindValue + exec，避免 clear() 破坏 prepared statement
        q.bindValue(0, term.term);
        q.bindValue(1, term.docId);
        q.bindValue(2, term.termFreq);
        q.bindValue(3, term.positions);

        if (!q.exec()) {
            LOG_ERROR(QString("批量保存索引项失败(term=%1, docId=%2): %3")
                .arg(term.term).arg(term.docId).arg(q.lastError().text()));
            allSuccess = false;
            break;
        }
    }

    if (allSuccess) {
        m_db.commit();
        LOG_DEBUG(QString("批量保存索引完成: %1条").arg(terms.size()));
    } else {
        m_db.rollback();
        LOG_ERROR("批量保存索引失败，已回滚");
    }

    return allSuccess;
}

bool IndexRepository::removeByDocId(int docId)
{
    QSqlQuery q = m_db.prepare("DELETE FROM index_terms WHERE doc_id = ?;");
    q.addBindValue(docId);

    if (!q.exec()) {
        LOG_ERROR(QString("删除文档索引失败(docId=%1): %2").arg(docId).arg(q.lastError().text()));
        return false;
    }

    LOG_DEBUG(QString("文档索引已删除: docId=%1, 影响行数=%2").arg(docId).arg(q.numRowsAffected()));
    return true;
}

bool IndexRepository::clearAll()
{
    if (!m_db.execute("DELETE FROM index_terms;")) {
        LOG_ERROR("清空索引表失败");
        return false;
    }

    LOG_INFO("所有索引已清空");
    return true;
}

QList<Index::Posting> IndexRepository::getPostings(const QString& term)
{
    QSqlQuery q = m_db.prepare(
        "SELECT doc_id, term_freq, positions FROM index_terms WHERE term = ?;"
    );
    q.addBindValue(term);
    q.exec();

    QList<Index::Posting> postings;
    while (q.next()) {
        Index::Posting posting;
        posting.docId = q.value(0).toInt();
        posting.termFrequency = q.value(1).toInt();
        posting.positions = deserializePositions(q.value(2).toByteArray());
        postings.append(posting);
    }

    return postings;
}

int IndexRepository::getDocFrequency(const QString& term)
{
    QSqlQuery q = m_db.prepare(
        "SELECT COUNT(DISTINCT doc_id) FROM index_terms WHERE term = ?;"
    );
    q.addBindValue(term);
    q.exec();

    if (q.next()) {
        return q.value(0).toInt();
    }
    return 0;
}

QMap<QString, int> IndexRepository::getAllDocFrequencies()
{
    QSqlQuery q = m_db.query(
        "SELECT term, COUNT(DISTINCT doc_id) AS df FROM index_terms GROUP BY term;"
    );

    QMap<QString, int> frequencies;
    while (q.next()) {
        frequencies.insert(q.value(0).toString(), q.value(1).toInt());
    }
    return frequencies;
}

int IndexRepository::totalDocuments()
{
    QSqlQuery q = m_db.query(
        "SELECT COUNT(DISTINCT doc_id) FROM index_terms;"
    );

    if (q.next()) {
        return q.value(0).toInt();
    }
    return 0;
}

QMap<int, qint64> IndexRepository::getAllDocLengths()
{
    QSqlQuery q = m_db.query(
        "SELECT doc_id, SUM(term_freq) FROM index_terms GROUP BY doc_id;"
    );

    QMap<int, qint64> lengths;
    while (q.next()) {
        lengths.insert(q.value(0).toInt(), q.value(1).toLongLong());
    }
    return lengths;
}

QList<IndexRepository::IndexTerm> IndexRepository::getAllIndexTerms()
{
    QSqlQuery q = m_db.query(
        "SELECT term, doc_id, term_freq, positions FROM index_terms ORDER BY term, doc_id;"
    );

    QList<IndexTerm> terms;
    while (q.next()) {
        IndexTerm term;
        term.term = q.value(0).toString();
        term.docId = q.value(1).toInt();
        term.termFreq = q.value(2).toInt();
        term.positions = q.value(3).toByteArray();
        terms.append(term);
    }
    return terms;
}

void IndexRepository::vacuum()
{
    m_db.vacuum();
}

QByteArray IndexRepository::serializePositions(const QList<int>& positions)
{
    QByteArray data;
    QDataStream stream(&data, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_5_0);
    stream << positions;
    return data;
}

QList<int> IndexRepository::deserializePositions(const QByteArray& data)
{
    if (data.isEmpty()) {
        return {};
    }

    QList<int> positions;
    QDataStream stream(data);
    stream.setVersion(QDataStream::Qt_5_0);
    stream >> positions;
    return positions;
}

} // namespace Storage
} // namespace LocalMind
