#ifndef LOCALMIND_KNOWLEDGE_DIRECTORY_H
#define LOCALMIND_KNOWLEDGE_DIRECTORY_H

#include <QString>
#include <QDateTime>

namespace LocalMind {
namespace Model {

struct KnowledgeDirectory {
    int id = -1;
    QString dirPath;
    QString dirName;
    bool enabled = true;
    QDateTime createdAt;
    int fileCount = 0;

    bool isValid() const { return id > 0; }
};

} // namespace Model
} // namespace LocalMind

#endif // LOCALMIND_KNOWLEDGE_DIRECTORY_H
