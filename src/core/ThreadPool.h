#ifndef LOCALMIND_CORE_THREAD_POOL_H
#define LOCALMIND_CORE_THREAD_POOL_H

#include <QObject>
#include <QThreadPool>
#include <QRunnable>
#include <functional>
#include <atomic>
#include <memory>

namespace LocalMind {
namespace Core {

class CancellableTask : public QRunnable {
public:
    explicit CancellableTask(std::function<void(std::atomic_bool&)> fn)
        : m_fn(std::move(fn)), m_cancelled(false) {
        setAutoDelete(true);
    }

    void cancel() { m_cancelled.store(true); }
    bool isCancelled() const { return m_cancelled.load(); }

    void run() override {
        if (!m_cancelled.load()) {
            m_fn(m_cancelled);
        }
    }

private:
    std::function<void(std::atomic_bool&)> m_fn;
    std::atomic_bool m_cancelled;
};

class ThreadPool {
public:
    explicit ThreadPool(int maxThreads = -1)
        : m_pool() {
        if (maxThreads > 0) {
            m_pool.setMaxThreadCount(maxThreads);
        }
    }

    ~ThreadPool() {
        m_pool.waitForDone(5000);
    }

    void submit(std::function<void()> task, int priority = 0) {
        auto* runnable = new CancellableTask([task](std::atomic_bool&) {
            task();
        });
        m_pool.start(runnable, priority);
    }

    void submit(std::unique_ptr<CancellableTask> task, int priority = 0) {
        m_pool.start(task.release(), priority);
    }

    void waitForDone(int msecs = -1) {
        m_pool.waitForDone(msecs);
    }

    void clear() {
        m_pool.clear();
    }

    bool isActive() const {
        return m_pool.activeThreadCount() > 0;
    }

    int activeThreadCount() const {
        return m_pool.activeThreadCount();
    }

    int maxThreadCount() const {
        return m_pool.maxThreadCount();
    }

    void setMaxThreadCount(int count) {
        m_pool.setMaxThreadCount(count);
    }

    QThreadPool* pool() { return &m_pool; }

private:
    QThreadPool m_pool;
};

} // namespace Core
} // namespace LocalMind

#endif // LOCALMIND_CORE_THREAD_POOL_H
