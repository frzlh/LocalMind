#ifndef LOCALMIND_CORE_TASK_SCHEDULER_H
#define LOCALMIND_CORE_TASK_SCHEDULER_H

#include <QObject>
#include <QTimer>
#include <QMap>
#include <QString>
#include <functional>
#include <atomic>

namespace LocalMind {
namespace Core {

class TaskScheduler : public QObject {
    Q_OBJECT
public:
    static TaskScheduler& instance();

    QString scheduleRepeating(const QString& name,
                               std::function<void()> task,
                               int intervalMs);

    QString scheduleOnce(const QString& name,
                         std::function<void()> task,
                         int delayMs);

    void cancel(const QString& taskId);
    void cancelAll();
    void pause(const QString& taskId);
    void resume(const QString& taskId);
    bool isActive(const QString& taskId) const;
    void shutdown();
    QStringList activeTaskIds() const;

    explicit TaskScheduler(QObject* parent = nullptr);

private:
    struct ScheduledTask {
        QString id;
        QString name;
        std::function<void()> task;
        QTimer* timer = nullptr;
        bool active = false;
        bool once = false;
    };

    QMap<QString, ScheduledTask> m_tasks;
    std::atomic_int m_nextId{0};
};

} // namespace Core
} // namespace LocalMind

#endif // LOCALMIND_CORE_TASK_SCHEDULER_H
