#include "Logger.h"

#include <QDir>
#include <QDateTime>
#include <QFileInfo>
#include <QThread>
#include <QCoreApplication>
#include <QStandardPaths>

namespace LocalMind {
namespace Utils {

// ============================================================================
// 构造 / 析构
// ============================================================================

Logger::Logger()
{
    initDefaults();
    ensureLogDir();
}

Logger::~Logger()
{
    QMutexLocker locker(&m_mutex);
    if (m_logFile.isOpen()) {
        m_logStream.flush();
        m_logFile.close();
    }
}

// ============================================================================
// 单例
// ============================================================================

Logger& Logger::instance()
{
    static Logger logger;
    return logger;
}

// ============================================================================
// 配置方法
// ============================================================================

void Logger::setLevel(Level level)
{
    m_level = level;
}

void Logger::setLogDir(const QString& dir)
{
    QMutexLocker locker(&m_mutex);
    if (m_logFile.isOpen()) {
        m_logStream.flush();
        m_logFile.close();
    }
    m_logDir = dir;
    m_currentDate.clear();
    ensureLogDir();
}

void Logger::setMaxFileSize(qint64 bytes)
{
    if (bytes > 0) {
        m_maxFileSize = bytes;
    }
}

void Logger::setMaxFiles(int count)
{
    if (count > 0) {
        m_maxFiles = count;
    }
}

// ============================================================================
// 日志输出方法
// ============================================================================

void Logger::debug(const QString& msg, const char* file, int line)
{
    log(DEBUG, msg, file, line);
}

void Logger::info(const QString& msg, const char* file, int line)
{
    log(INFO, msg, file, line);
}

void Logger::warn(const QString& msg, const char* file, int line)
{
    log(WARN, msg, file, line);
}

void Logger::error(const QString& msg, const char* file, int line)
{
    log(ERROR, msg, file, line);
}

void Logger::fatal(const QString& msg, const char* file, int line)
{
    log(FATAL, msg, file, line);
}

// ============================================================================
// 内部实现
// ============================================================================

void Logger::initDefaults()
{
    m_level = INFO;
    m_maxFileSize = 10 * 1024 * 1024; // 10MB
    m_maxFiles = 5;

    // 默认日志目录：应用所在目录/logs
    QString appDir = QCoreApplication::applicationDirPath();
    m_logDir = QDir(appDir).absoluteFilePath("logs");
}

void Logger::ensureLogDir()
{
    QDir dir(m_logDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
}

QString Logger::currentLogFilePath() const
{
    QString dateStr = QDate::currentDate().toString("yyyy-MM-dd");
    return QDir(m_logDir).absoluteFilePath(
        QString("localmind_%1.log").arg(dateStr));
}

void Logger::checkAndRotate()
{
    if (!m_logFile.isOpen()) {
        return;
    }

    if (m_logFile.size() >= m_maxFileSize) {
        m_logStream.flush();
        m_logFile.close();

        QString basePath = currentLogFilePath();
        // 查找可用的归档编号
        for (int i = 1; i <= m_maxFiles; ++i) {
            QString archivePath = basePath + "." + QString::number(i);
            if (!QFile::exists(archivePath)) {
                QFile::rename(basePath, archivePath);
                break;
            }
        }

        // 清理超出数量限制的旧归档文件
        cleanupOldFiles();
    }
}

void Logger::cleanupOldFiles()
{
    QString basePath = currentLogFilePath();
    QString dirPath = m_logDir;
    QDir dir(dirPath);

    // 收集所有匹配的归档文件
    QStringList filter;
    QFileInfo baseInfo(basePath);
    QString baseName = baseInfo.completeBaseName(); // localmind_YYYY-MM-DD
    QString suffix = baseInfo.suffix();             // log
    filter << QString("%1.*.%2").arg(baseName).arg(suffix);

    QStringList archiveFiles = dir.entryList(
        filter, QDir::Files, QDir::Name | QDir::Reversed);

    // 删除超出 maxFiles 数量的最旧文件
    int count = 0;
    for (const QString& fileName : archiveFiles) {
        ++count;
        if (count > m_maxFiles) {
            QFile::remove(dir.absoluteFilePath(fileName));
        }
    }
}

QString Logger::levelToString(Level level)
{
    switch (level) {
    case DEBUG: return "DEBUG";
    case INFO:  return "INFO ";
    case WARN:  return "WARN ";
    case ERROR: return "ERROR";
    case FATAL: return "FATAL";
    default:    return "UNKNOWN";
    }
}

void Logger::log(Level level, const QString& msg, const char* file, int line)
{
    if (level < m_level) {
        return;
    }

    QMutexLocker locker(&m_mutex);

    // 检测日期变更，切换日志文件
    QString today = QDate::currentDate().toString("yyyy-MM-dd");
    if (today != m_currentDate) {
        if (m_logFile.isOpen()) {
            m_logStream.flush();
            m_logFile.close();
        }
        m_currentDate = today;
    }

    // 打开日志文件（如果尚未打开）
    if (!m_logFile.isOpen()) {
        QString logPath = currentLogFilePath();
        m_logFile.setFileName(logPath);
        if (m_logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            m_logStream.setDevice(&m_logFile);
            m_logStream.setCodec("UTF-8");
        }
    }

    // 格式化日志消息
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
    QString levelStr = levelToString(level);
    Qt::HANDLE threadId = QThread::currentThreadId();

    QString logLine;
    if (file && file[0] != '\0' && line > 0) {
        // 提取文件名（去掉路径前缀）
        QString shortFile = QString(file);
        int lastSep = shortFile.lastIndexOf('/');
        int lastBSep = shortFile.lastIndexOf('\\');
        int sep = std::max(lastSep, lastBSep);
        if (sep >= 0) {
            shortFile = shortFile.mid(sep + 1);
        }
        logLine = QString("[%1] [%2] [%3] [%4:%5] %6")
                      .arg(timestamp, levelStr)
                      .arg(reinterpret_cast<quintptr>(threadId))
                      .arg(shortFile)
                      .arg(line)
                      .arg(msg);
    } else {
        logLine = QString("[%1] [%2] [%3] %4")
                      .arg(timestamp, levelStr)
                      .arg(reinterpret_cast<quintptr>(threadId))
                      .arg(msg);
    }

    // 输出到日志文件
    if (m_logFile.isOpen()) {
        m_logStream << logLine << "\n";
        m_logStream.flush();

        // 检查是否需要滚动
        checkAndRotate();
    }

    // 同步输出到控制台
    switch (level) {
    case DEBUG:
        qDebug().noquote() << logLine;
        break;
    case INFO:
        qDebug().noquote() << logLine;
        break;
    case WARN:
        qWarning().noquote() << logLine;
        break;
    case ERROR:
        qCritical().noquote() << logLine;
        break;
    case FATAL:
        qCritical().noquote() << logLine;
        break;
    }
}

} // namespace Utils
} // namespace LocalMind
