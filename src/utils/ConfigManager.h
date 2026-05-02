#ifndef LOCALMIND_UTILS_CONFIGMANAGER_H
#define LOCALMIND_UTILS_CONFIGMANAGER_H

#include <QObject>
#include <QString>
#include <QVariant>
#include <QJsonObject>

namespace LocalMind {
namespace Utils {

/**
 * @brief 单例配置管理器，支持点号路径访问嵌套配置项
 *
 * 加载用户配置文件后与内置默认配置合并（深度合并）。
 * 所有配置变更通过 configChanged 信号通知。
 */
class ConfigManager : public QObject
{
    Q_OBJECT

public:
    // 禁止拷贝和移动
    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;
    ConfigManager(ConfigManager&&) = delete;
    ConfigManager& operator=(ConfigManager&&) = delete;

    /**
     * @brief 获取单例实例
     */
    static ConfigManager& instance();

    /**
     * @brief 加载用户配置文件并与默认配置合并
     * @param userConfigPath 用户配置文件的绝对路径（JSON格式）
     */
    void load(const QString& userConfigPath);

    /**
     * @brief 保存当前用户配置到文件
     */
    void save();

    /**
     * @brief 获取配置值
     * @param key 配置键，支持点号路径如 "ai.modelName"
     * @param defaultVal 键不存在时的默认值
     * @return 配置值或默认值
     */
    QVariant get(const QString& key, const QVariant& defaultVal = QVariant()) const;

    /**
     * @brief 设置配置值并发出 configChanged 信号
     * @param key 配置键，支持点号路径
     * @param value 配置值
     */
    void set(const QString& key, const QVariant& value);

    /**
     * @brief 检查配置键是否存在
     */
    bool contains(const QString& key) const;

    /**
     * @brief 将指定配置键重置为默认值
     */
    void reset(const QString& key);

    /**
     * @brief 获取当前完整配置的 JSON 对象（只读快照）
     */
    QJsonObject allConfigs() const;

signals:
    /**
     * @brief 配置项变更信号
     * @param key 变更的配置键
     * @param value 新的配置值
     */
    void configChanged(const QString& key, const QVariant& value);

private:
    explicit ConfigManager(QObject* parent = nullptr);
    ~ConfigManager() override = default;

    /**
     * @brief 构建内置默认配置
     */
    QJsonObject buildDefaults() const;

    /**
     * @brief 递归深度合并两个 JSON 对象
     * @param base 基础配置
     * @param overlay 覆盖配置
     * @return 合并后的配置
     */
    static QJsonObject deepMerge(const QJsonObject& base, const QJsonObject& overlay);

    /**
     * @brief 从 QJsonObject 中通过点号路径获取值
     */
    static QVariant getByPath(const QJsonObject& obj, const QString& path);

    /**
     * @brief 在 QJsonObject 中通过点号路径设置值
     */
    static QJsonObject setByPath(const QJsonObject& obj, const QString& path, const QVariant& value);

    /**
     * @brief 通过点号路径从默认配置中获取值
     */
    QVariant getFromDefaults(const QString& path, const QVariant& defaultVal) const;

    QJsonObject m_defaults;     // 内置默认配置
    QJsonObject m_configs;      // 合并后的当前配置
    QString     m_userConfigPath; // 用户配置文件路径
};

} // namespace Utils
} // namespace LocalMind

#endif // LOCALMIND_UTILS_CONFIGMANAGER_H
