#ifndef LOCALMIND_SCANNER_FILE_META_COLLECTOR_H
#define LOCALMIND_SCANNER_FILE_META_COLLECTOR_H

#include <QString>

#include "../model/FileDocument.h"

namespace LocalMind {
namespace Scanner {

class FileMetaCollector {
public:
    Model::FileDocument collect(const QString& filePath, int directoryId);
    bool hasChanged(const Model::FileDocument& existing, const QString& currentPath);
};

} // namespace Scanner
} // namespace LocalMind

#endif // LOCALMIND_SCANNER_FILE_META_COLLECTOR_H
