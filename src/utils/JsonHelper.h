#ifndef LOCALMIND_UTILS_JSONHELPER_H
#define LOCALMIND_UTILS_JSONHELPER_H

#include <QString>
#include <QByteArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QStringList>

namespace LocalMind {
namespace Utils {

/**
 * @brief 纯静态 JSON 工具类
 *
 * 提供 JSON 文件的读写、QJsonObject/QJsonArray 与基本类型之间的转换、
 * 深度合并和格式验证等功能。
 */
class JsonHelper
{
public:
    JsonHelper() = delete;
    ~JsonHelper() = delete;
    JsonHelper(const JsonHelper&) = delete;
    JsonHelper& operator=(const JsonHelper&) = delete;

    // ========================================================================
    // 文件读写
    // ========================================================================

    /**
     * @brief 从文件读取 JSON 对象
     * @param path 文件路径
     * @return JSON 对象，失败返回空 QJsonObject
     */
    static QJsonObject fromFile(const QString& path);

    /**
     * @brief 将 JSON 对象写入文件
     * @param path 文件路径
     * @param obj JSON 对象
     * @param pretty 是否格式化输出（缩进4空格）
     * @return 成功返回 true
     */
    static bool toFile(const QString& path, const QJsonObject& obj, bool pretty = true);

    // ========================================================================
    // 数据转换
    // ========================================================================

    /**
     * @brief 从字节数据解析 JSON 文档
     * @param data JSON 格式的字节数据
     * @return JSON 文档，失败返回空 QJsonDocument
     */
    static QJsonDocument fromJson(const QByteArray& data);

    /**
     * @brief 将 JSON 对象序列化为字节数据
     * @param obj JSON 对象
     * @param pretty 是否格式化输出
     * @return JSON 字节数据
     */
    static QByteArray toJson(const QJsonObject& obj, bool pretty = true);

    // ========================================================================
    // 数组转换
    // ========================================================================

    /**
     * @brief QStringList -> QJsonArray
     */
    static QJsonArray toJsonArray(const QStringList& list);

    /**
     * @brief QJsonArray -> QStringList
     */
    static QStringList toStringList(const QJsonArray& arr);

    // ========================================================================
    // 合并与验证
    // ========================================================================

    /**
     * @brief 递归深度合并两个 JSON 对象
     *
     * 对于同名的键值对：
     * - 如果两边都是对象，递归合并
     * - 否则 overlay 的值覆盖 base 的值
     *
     * @param base 基础配置
     * @param overlay 覆盖配置
     * @return 合并后的 JSON 对象
     */
    static QJsonObject merge(const QJsonObject& base, const QJsonObject& overlay);

    /**
     * @brief 验证字节数据是否为合法的 JSON
     */
    static bool validate(const QByteArray& data);
};

} // namespace Utils
} // namespace LocalMind

#endif // LOCALMIND_UTILS_JSONHELPER_H
