#ifndef LOCALMIND_UTILS_HASHUTIL_H
#define LOCALMIND_UTILS_HASHUTIL_H

#include <QString>
#include <QByteArray>

namespace LocalMind {
namespace Utils {

/**
 * @brief 纯静态哈希工具类，提供 SHA-256 和 MD5 哈希计算
 *
 * 支持文件哈希（含分块计算，适用于大文件）和字节数据哈希。
 */
class HashUtil
{
public:
    HashUtil() = delete;
    ~HashUtil() = delete;
    HashUtil(const HashUtil&) = delete;
    HashUtil& operator=(const HashUtil&) = delete;

    // ========================================================================
    // SHA-256
    // ========================================================================

    /**
     * @brief 计算文件的 SHA-256 哈希值
     * @param filePath 文件路径
     * @return 小写十六进制哈希字符串，失败返回空字符串
     */
    static QString sha256(const QString& filePath);

    /**
     * @brief 计算字节数据的 SHA-256 哈希值
     * @param data 原始字节数据
     * @return 小写十六进制哈希字符串
     */
    static QString sha256(const QByteArray& data);

    /**
     * @brief 分块计算文件的 SHA-256 哈希值（适用于大文件）
     * @param filePath 文件路径
     * @param chunkSize 分块大小（字节），默认 8MB
     * @return 小写十六进制哈希字符串，失败返回空字符串
     */
    static QString sha256Chunked(const QString& filePath, qint64 chunkSize = 8 * 1024 * 1024);

    // ========================================================================
    // MD5
    // ========================================================================

    /**
     * @brief 计算文件的 MD5 哈希值
     * @param filePath 文件路径
     * @return 小写十六进制哈希字符串，失败返回空字符串
     */
    static QString md5(const QString& filePath);

    /**
     * @brief 计算字节数据的 MD5 哈希值
     * @param data 原始字节数据
     * @return 小写十六进制哈希字符串
     */
    static QString md5(const QByteArray& data);
};

} // namespace Utils
} // namespace LocalMind

#endif // LOCALMIND_UTILS_HASHUTIL_H
