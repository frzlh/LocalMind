#ifndef LOCALMIND_UTILS_LOGGER_H
#define LOCALMIND_UTILS_LOGGER_H

#include <QString>
#include <QMutex>
#include <QFile>
#include <QTextStream>
#include <QDebug>

namespace LocalMind {
namespace Utils {

/**
 * @brief 线程安全的单例日志系统
 *
 * 支持按日期滚动日志文件，单文件超限时自动编号归档。
 * 同时输出到控制台和日志文件。
 *
 * 日志格式: [YYYY-MM-DD HH:mm:ss.zzz] [LEVEL] [thread-id] message
 * 文件命名: localmind_YYYY-MM-DD.log
 */
class Logger
{
public:
    enum Level {
        DEBUG = 0,
        INFO,
        WARN,
        ERROR,
        FATAL
    };

    // 禁止拷贝和移动
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&&) = delete;
    Logger& operator=(Logger&&) = delete;

    /**
     * @brief 获取单例实例
     */
    static Logger& instance();

    /**
     * @brief 设置最低输出日志级别（低于此级别的日志将被丢弃）
     */
    void setLevel(Level level);

    /**
     * @brief 设置日志文件输出目录（默认为应用程序所在目录下的 "logs" 子目录）
     */
    void setLogDir(const QString& dir);

    /**
     * @brief 设置单个日志文件的最大大小（超过后自动滚动归档）
     * @param bytes 字节数，默认 10MB
     */
    void setMaxFileSize(qint64 bytes);

    /**
     * @brief 设置保留的最大归档日志文件数量
     * @param count 默认 5
     */
    void setMaxFiles(int count);

    /**
     * @brief 记录 DEBUG 级别日志
     */
    void debug(const QString& msg, const char* file = "", int line = 0);

    /**
     * @brief 记录 INFO 级别日志
     */
    void info(const QString& msg, const char* file = "", int line = 0);

    /**
     * @brief 记录 WARN 级别日志
     */
    void warn(const QString& msg, const char* file = "", int line = 0);

    /**
     * @brief 记录 ERROR 级别日志
     */
    void error(const QString& msg, const char* file = "", int line = 0);

    /**
     * @brief 记录 FATAL 级别日志
     */
    void fatal(const QString& msg, const char* file = "", int line = 0);

private:
    Logger();
    ~Logger();

    /**
     * @brief 核心日志输出方法
     */
    void log(Level level, const QString& msg, const char* file, int line);

    /**
     * @brief 将 Level 枚举转换为字符串
     */
    static QString levelToString(Level level);

    /**
     * @brief 确保日志目录存在
     */
    void ensureLogDir();

    /**
     * @brief 获取当前日志文件路径（按日期命名）
     */
    QString currentLogFilePath() const;

    /**
     * @brief 检查并执行日志文件滚动归档
     */
    void checkAndRotate();

    /**
     * @brief 清理过期的归档日志文件
     */
    void cleanupOldFiles();

    /**
     * @brief 初始化默认配置
     */
    void initDefaults();

    Level       m_level{INFO};
    QString     m_logDir;
    qint64      m_maxFileSize{10 * 1024 * 1024}; // 10MB
    int         m_maxFiles{5};
    QFile       m_logFile;
    QTextStream m_logStream;
    QMutex      m_mutex;
    QString     m_currentDate; // 跟踪当前日期以检测日期变更
};

} // namespace Utils
} // namespace LocalMind

// ============================================================================
// 日志宏定义
// ============================================================================

/**
 * @brief 通用日志宏，自动填充文件名和行号
 */
#define LM_LOG(level, msg) \
    LocalMind::Utils::Logger::instance().level(msg, __FILE__, __LINE__)

#define LOG_DEBUG(msg) LM_LOG(debug, msg)
#define LOG_INFO(msg)  LM_LOG(info,  msg)
#define LOG_WARN(msg)  LM_LOG(warn,  msg)
#define LOG_ERROR(msg) LM_LOG(error, msg)

#endif // LOCALMIND_UTILS_LOGGER_H
