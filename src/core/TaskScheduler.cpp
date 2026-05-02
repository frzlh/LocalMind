#include "TaskScheduler.h"
#include "../utils/Logger.h"

#include <QUuid>

namespace LocalMind {
namespace Core {

TaskScheduler& TaskScheduler::instance() {
    static TaskScheduler inst;
    return inst;
}

TaskScheduler::TaskScheduler(QObject* parent)
    : QObject(parent), m_nextId(1) {
}

QString TaskScheduler::scheduleRepeating(const QString& name,
                                          std::function<void()> task,
                                          int intervalMs) {
    QString id = QString("task_%1_%2").arg(name).arg(m_nextId.fetch_add(1));

    ScheduledTask st;
    st.id = id;
    st.name = name;
    st.task = std::move(task);
    st.once = false;
    st.active = true;

    st.timer = new QTimer(this);
    st.timer->setInterval(intervalMs);

    connect(st.timer, &QTimer::timeout, this, [this, id]() {
        auto it = m_tasks.find(id);
        if (it != m_tasks.end() && it->active && it->task) {
            it->task();
        }
    });

    st.timer->start();
    m_tasks.insert(id, st);

    LOG_INFO(QStringLiteral("TaskScheduler: scheduled repeating task '%1' (id=%2, interval=%3ms)")
             .arg(name, id).arg(intervalMs));

    return id;
}

QString TaskScheduler::scheduleOnce(const QString& name,
                                     std::function<void()> task,
                                     int delayMs) {
    QString id = QString("task_%1_%2").arg(name).arg(m_nextId.fetch_add(1));

    ScheduledTask st;
    st.id = id;
    st.name = name;
    st.task = std::move(task);
    st.once = true;
    st.active = true;

    st.timer = new QTimer(this);
    st.timer->setSingleShot(true);
    st.timer->setInterval(delayMs);

    connect(st.timer, &QTimer::timeout, this, [this, id]() {
        auto it = m_tasks.find(id);
        if (it != m_tasks.end() && it->active && it->task) {
            it->task();
        }
        // 一次性任务执行后自动移除
        if (it.value().timer) {
            it.value().timer->deleteLater();
        }
        m_tasks.erase(it);
    });

    st.timer->start();
    m_tasks.insert(id, st);

    LOG_INFO(QStringLiteral("TaskScheduler: scheduled once task '%1' (id=%2, delay=%3ms)")
             .arg(name, id).arg(delayMs));

    return id;
}

void TaskScheduler::cancel(const QString& taskId) {
    auto it = m_tasks.find(taskId);
    if (it != m_tasks.end()) {
        it->active = false;
        if (it->timer) {
            it->timer->stop();
            it->timer->deleteLater();
        }
        LOG_INFO(QStringLiteral("TaskScheduler: cancelled task '%1' (id=%2)")
                 .arg(it->name, taskId));
        m_tasks.erase(it);
    }
}

void TaskScheduler::cancelAll() {
    for (auto it = m_tasks.begin(); it != m_tasks.end(); ++it) {
        it->active = false;
        if (it->timer) {
            it->timer->stop();
            it->timer->deleteLater();
        }
    }
    m_tasks.clear();
    LOG_INFO("TaskScheduler: cancelled all tasks");
}

void TaskScheduler::pause(const QString& taskId) {
    auto it = m_tasks.find(taskId);
    if (it != m_tasks.end() && it->timer) {
        it->timer->stop();
        it->active = false;
        LOG_INFO(QStringLiteral("TaskScheduler: paused task '%1'").arg(it->name));
    }
}

void TaskScheduler::resume(const QString& taskId) {
    auto it = m_tasks.find(taskId);
    if (it != m_tasks.end() && it->timer) {
        it->active = true;
        if (!it->once) {
            it->timer->start();
        }
        LOG_INFO(QStringLiteral("TaskScheduler: resumed task '%1'").arg(it->name));
    }
}

bool TaskScheduler::isActive(const QString& taskId) const {
    auto it = m_tasks.find(taskId);
    return it != m_tasks.end() && it->active;
}

void TaskScheduler::shutdown() {
    cancelAll();
    LOG_INFO("TaskScheduler: shutdown complete");
}

QStringList TaskScheduler::activeTaskIds() const {
    QStringList result;
    for (auto it = m_tasks.begin(); it != m_tasks.end(); ++it) {
        if (it->active) {
            result.append(it->id);
        }
    }
    return result;
}

} // namespace Core
} // namespace LocalMind
