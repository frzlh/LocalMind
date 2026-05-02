#ifndef LOCALMIND_TASK_INFO_H
#define LOCALMIND_TASK_INFO_H

#include <QString>
#include <QDateTime>

namespace LocalMind {
namespace Model {

enum class TaskType { FullScan = 0, IncrementalScan, IndexBuild, IndexUpdate, AIGenerate };
enum class TaskStatus { Pending = 0, Running, Completed, Failed, Cancelled };

struct TaskInfo {
    QString taskId;
    TaskType type = TaskType::FullScan;
    TaskStatus status = TaskStatus::Pending;
    QString description;
    int totalItems = 0;
    int processedItems = 0;
    QString currentFile;
    QDateTime startTime;
    QDateTime endTime;
    QString errorMessage;

    double progress() const {
        if (totalItems <= 0) return 0.0;
        return static_cast<double>(processedItems) / static_cast<double>(totalItems) * 100.0;
    }
};

} // namespace Model
} // namespace LocalMind

#endif // LOCALMIND_TASK_INFO_H
