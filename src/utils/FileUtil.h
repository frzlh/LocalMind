#ifndef LOCALMIND_UTILS_FILEUTIL_H
#define LOCALMIND_UTILS_FILEUTIL_H

#include <QString>
#include <QStringList>
#include <QDateTime>
#include <QByteArray>

namespace LocalMind {
namespace Utils {

/**
 * @brief 纯静态文件工具类，提供文件/目录操作的便捷方法
 *
 * 所有方法均为静态，不可实例化。
 */
class FileUtil
{
public:
    FileUtil() = delete;
    ~FileUtil() = delete;
    FileUtil(const FileUtil&) = delete;
    FileUtil& operator=(const FileUtil&) = delete;

    // ========================================================================
    // 文件状态查询
    // ========================================================================

    /**
     * @brief 检查文件或目录是否存在
     */
    static bool exists(const QString& path);

    /**
     * @brief 检查文件是否可读
     */
    static bool isReadable(const QString& path);

    /**
     * @brief 检查路径是否为目录
     */
    static bool isDirectory(const QString& path);

    /**
     * @brief 检查路径是否为文件
     */
    static bool isFile(const QString& path);

    /**
     * @brief 检查文件是否为隐藏文件
     */
    static bool isHidden(const QString& path);

    // ========================================================================
    // 文件信息
    // ========================================================================

    /**
     * @brief 获取文件大小（字节），不存在返回 -1
     */
    static qint64 fileSize(const QString& path);

    /**
     * @brief 获取文件最后修改时间，不存在返回空 QDateTime
     */
    static QDateTime lastModified(const QString& path);

    // ========================================================================
    // 文件读写
    // ========================================================================

    /**
     * @brief 读取文本文件内容，自动检测 UTF-8 / GBK 编码
     * @param path 文件路径
     * @param encoding 输出参数，返回检测到的编码名（"UTF-8" 或 "GBK"）
     * @return 文件文本内容，失败返回空字符串
     */
    static QString readFile(const QString& path, QString* encoding = nullptr);

    /**
     * @brief 以 UTF-8 编码写入文本文件
     * @param path 文件路径
     * @param content 文本内容
     * @param append 是否追加模式（默认覆盖）
     * @return 成功返回 true
     */
    static bool writeFile(const QString& path, const QString& content, bool append = false);

    /**
     * @brief 以二进制方式读取文件全部内容
     * @param path 文件路径
     * @return 文件字节数据，失败返回空 QByteArray
     */
    static QByteArray readFileBytes(const QString& path);

    // ========================================================================
    // 编码检测
    // ========================================================================

    /**
     * @brief 检测文件编码（检查 BOM 和尝试 UTF-8 解码）
     * @param data 文件原始字节数据
     * @return "UTF-8" 或 "GBK"（GBK 作为中文 Windows 下的默认回退编码）
     */
    static QString detectEncoding(const QByteArray& data);

    // ========================================================================
    // 文件遍历
    // ========================================================================

    /**
     * @brief 递归列出目录下所有匹配的文件
     * @param dirPath 目录路径
     * @param extensions 后缀过滤列表（空列表表示不过滤），如 {"cpp","h"}
     * @param excludePatterns 排除模式列表（glob 匹配），如 {"build/*",".git"}
     * @return 匹配的文件绝对路径列表
     */
    static QStringList listFiles(const QString& dirPath,
                                 const QStringList& extensions = QStringList(),
                                 const QStringList& excludePatterns = QStringList());

    // ========================================================================
    // 格式化
    // ========================================================================

    /**
     * @brief 将字节数格式化为人类可读的文件大小字符串
     * @param bytes 字节数
     * @return 如 "1.23 MB"、"456 KB"、"789 B"
     */
    static QString formatFileSize(qint64 bytes);

    // ========================================================================
    // 路径操作
    // ========================================================================

    /**
     * @brief 获取文件名（含扩展名），如 "example.txt"
     */
    static QString getFileName(const QString& path);

    /**
     * @brief 获取文件扩展名（不含点号），如 "txt"
     */
    static QString getFileExtension(const QString& path);

    /**
     * @brief 获取文件基础名（不含扩展名），如 "example"
     */
    static QString getFileBaseName(const QString& path);

    /**
     * @brief 获取文件所在目录的绝对路径
     */
    static QString getFileDirectory(const QString& path);

    /**
     * @brief 转换为操作系统原生路径分隔符
     */
    static QString toNativeSeparators(const QString& path);

    /**
     * @brief 转换为正斜杠路径分隔符
     */
    static QString toForwardSeparators(const QString& path);

    // ========================================================================
    // 文件操作
    // ========================================================================

    /**
     * @brief 确保目录存在，不存在则递归创建
     * @return 成功返回 true
     */
    static bool ensureDirectory(const QString& dirPath);

    /**
     * @brief 复制文件
     * @param srcPath 源文件路径
     * @param destPath 目标文件路径
     * @return 成功返回 true
     */
    static bool copyFile(const QString& srcPath, const QString& destPath);

    /**
     * @brief 删除文件
     * @return 成功返回 true
     */
    static bool removeFile(const QString& path);
};

} // namespace Utils
} // namespace LocalMind

#endif // LOCALMIND_UTILS_FILEUTIL_H
