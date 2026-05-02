#include "ConfigManager.h"

#include <QJsonDocument>
#include <QJsonArray>
#include <QFile>
#include <QDir>
#include <QCoreApplication>
#include <QDebug>

#include "JsonHelper.h"
#include "Logger.h"

namespace LocalMind {
namespace Utils {

// ============================================================================
// 构造 / 单例
// ============================================================================

ConfigManager::ConfigManager(QObject* parent)
    : QObject(parent)
{
    m_defaults = buildDefaults();
    m_configs = m_defaults; // 初始配置与默认配置一致

    // 默认用户配置路径
    QString appDir = QCoreApplication::applicationDirPath();
    m_userConfigPath = QDir(appDir).absoluteFilePath("config.json");
}

ConfigManager& ConfigManager::instance()
{
    static ConfigManager mgr;
    return mgr;
}

// ============================================================================
// 加载 / 保存
// ============================================================================

void ConfigManager::load(const QString& userConfigPath)
{
    m_userConfigPath = userConfigPath;

    QFile file(userConfigPath);
    if (!file.exists()) {
        LOG_INFO(QString("用户配置文件不存在，将使用默认配置: %1").arg(userConfigPath));
        return;
    }

    QJsonObject userConfig = JsonHelper::fromFile(userConfigPath);
    if (userConfig.isEmpty()) {
        LOG_WARN(QString("用户配置文件为空或解析失败: %1").arg(userConfigPath));
        return;
    }

    // 深度合并默认配置和用户配置
    m_configs = deepMerge(m_defaults, userConfig);
    LOG_INFO(QString("配置加载成功: %1").arg(userConfigPath));
}

void ConfigManager::save()
{
    if (m_userConfigPath.isEmpty()) {
        LOG_WARN("未设置用户配置文件路径，无法保存");
        return;
    }

    // 确保父目录存在
    QFileInfo fi(m_userConfigPath);
    QDir dir = fi.absoluteDir();
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    bool ok = JsonHelper::toFile(m_userConfigPath, m_configs, true);
    if (ok) {
        LOG_INFO(QString("配置已保存到: %1").arg(m_userConfigPath));
    } else {
        LOG_ERROR(QString("配置保存失败: %1").arg(m_userConfigPath));
    }
}

// ============================================================================
// 读写接口
// ============================================================================

QVariant ConfigManager::get(const QString& key, const QVariant& defaultVal) const
{
    QVariant val = getByPath(m_configs, key);
    if (val.isValid() && !val.isNull()) {
        return val;
    }

    // 回退到默认配置
    return getFromDefaults(key, defaultVal);
}

void ConfigManager::set(const QString& key, const QVariant& value)
{
    m_configs = setByPath(m_configs, key, value);
    emit configChanged(key, value);
}

bool ConfigManager::contains(const QString& key) const
{
    QVariant val = getByPath(m_configs, key);
    return val.isValid() && !val.isNull();
}

void ConfigManager::reset(const QString& key)
{
    QVariant defaultVal = getFromDefaults(key, QVariant());
    if (defaultVal.isValid() && !defaultVal.isNull()) {
        m_configs = setByPath(m_configs, key, defaultVal);
        emit configChanged(key, defaultVal);
    } else {
        // 默认配置中也不存在，则移除该键
        QJsonObject::iterator it = m_configs.find(key);
        if (it != m_configs.end()) {
            m_configs.erase(it);
            emit configChanged(key, QVariant());
        }
    }
}

QJsonObject ConfigManager::allConfigs() const
{
    return m_configs;
}

// ============================================================================
// 内部方法
// ============================================================================

QJsonObject ConfigManager::buildDefaults() const
{
    QJsonObject defaults;

    // ------------------------------------------------------------------
    // general
    // ------------------------------------------------------------------
    {
        QJsonObject general;
        general["language"] = "zh_CN";
        general["theme"] = "system";
        general["maxFileSize"] = 10485760; // 10MB
        general["supportedExtensions"] = QJsonArray({
            "txt", "md", "cpp", "h", "hpp", "c", "java", "py",
            "js", "ts", "html", "css", "json", "xml", "yaml", "yml",
            "ini", "cfg", "conf", "sh", "bat", "ps1", "log", "csv"
        });
        defaults["general"] = general;
    }

    // ------------------------------------------------------------------
    // scanner
    // ------------------------------------------------------------------
    {
        QJsonObject scanner;
        scanner["maxDepth"] = 10;
        scanner["followSymlinks"] = false;
        scanner["excludePatterns"] = QJsonArray({
            ".git", ".svn", "node_modules", "__pycache__",
            ".idea", ".vscode", "build", "dist", ".gradle",
            "CMakeFiles", "moc_*.cpp", "ui_*.h", "qrc_*.cpp"
        });
        scanner["autoScanInterval"] = 300; // 秒
        defaults["scanner"] = scanner;
    }

    // ------------------------------------------------------------------
    // search
    // ------------------------------------------------------------------
    {
        QJsonObject search;
        search["maxResults"] = 100;
        search["snippetLength"] = 200;
        search["maxSnippets"] = 5;
        search["bm25_k1"] = 1.2;
        search["bm25_b"] = 0.75;
        defaults["search"] = search;
    }

    // ------------------------------------------------------------------
    // ai
    // ------------------------------------------------------------------
    {
        QJsonObject ai;
        ai["apiUrl"] = "";
        ai["apiKey"] = "";
        ai["modelName"] = "glm-4-flash";
        ai["maxContextLength"] = 4096;
        ai["timeout"] = 30; // 秒
        ai["topK"] = 5;
        defaults["ai"] = ai;
    }

    // ------------------------------------------------------------------
    // database
    // ------------------------------------------------------------------
    {
        QJsonObject database;
        database["path"] = "localmind.db";
        database["walMode"] = true;
        defaults["database"] = database;
    }

    // ------------------------------------------------------------------
    // logging
    // ------------------------------------------------------------------
    {
        QJsonObject logging;
        logging["level"] = "INFO";
        logging["maxFileSize"] = 10485760; // 10MB
        logging["maxFiles"] = 5;
        defaults["logging"] = logging;
    }

    return defaults;
}

QJsonObject ConfigManager::deepMerge(const QJsonObject& base, const QJsonObject& overlay)
{
    QJsonObject result = base;

    for (auto it = overlay.begin(); it != overlay.end(); ++it) {
        const QString& key = it.key();
        const QJsonValue& overlayVal = it.value();

        if (result.contains(key)) {
            QJsonValue baseVal = result.value(key);

            // 如果两边都是对象，递归合并
            if (baseVal.isObject() && overlayVal.isObject()) {
                result[key] = deepMerge(baseVal.toObject(), overlayVal.toObject());
            } else {
                // 否则覆盖
                result[key] = overlayVal;
            }
        } else {
            // 基础配置中不存在，直接添加
            result[key] = overlayVal;
        }
    }

    return result;
}

QVariant ConfigManager::getByPath(const QJsonObject& obj, const QString& path)
{
    QStringList parts = path.split('.', QString::SkipEmptyParts);
    if (parts.isEmpty()) {
        return QVariant();
    }

    QJsonValue current = obj;

    for (const QString& part : parts) {
        if (current.isObject()) {
            QJsonObject objVal = current.toObject();
            if (objVal.contains(part)) {
                current = objVal.value(part);
            } else {
                return QVariant(); // 路径不存在
            }
        } else if (current.isArray()) {
            bool ok = false;
            int index = part.toInt(&ok);
            if (ok) {
                QJsonArray arr = current.toArray();
                if (index >= 0 && index < arr.size()) {
                    current = arr.at(index);
                } else {
                    return QVariant();
                }
            } else {
                return QVariant();
            }
        } else {
            return QVariant();
        }
    }

    return current.toVariant();
}

QJsonObject ConfigManager::setByPath(const QJsonObject& obj, const QString& path, const QVariant& value)
{
    if (path.isEmpty()) {
        return obj;
    }

    QStringList parts = path.split('.', QString::SkipEmptyParts);
    if (parts.isEmpty()) {
        return obj;
    }

    QJsonObject result = obj;
    QJsonObject* current = &result;

    for (int i = 0; i < parts.size() - 1; ++i) {
        const QString& part = parts[i];

        // 确保中间节点是对象
        if (!current->contains(part) || !current->value(part).isObject()) {
            (*current)[part] = QJsonObject();
        }

        // 获取可修改的子对象
        QJsonObject child = current->value(part).toObject();
        (*current)[part] = child;
        // 注意：QJsonObject 是值类型，这里需要重新获取引用
        // 由于 QJsonObject 运作方式，我们需要在最终层进行设置
    }

    // 设置最终值
    // 需要重新遍历来构建嵌套结构
    // 使用递归方式更可靠
    std::function<QJsonObject(QJsonObject, QStringList, const QVariant&)> setRecursive =
        [&setRecursive](QJsonObject o, QStringList keys, const QVariant& v) -> QJsonObject {
        if (keys.size() == 1) {
            o[keys[0]] = QJsonValue::fromVariant(v);
            return o;
        }

        QString head = keys.takeFirst();
        QJsonObject child = o.contains(head) ? o.value(head).toObject() : QJsonObject();
        child = setRecursive(child, keys, v);
        o[head] = child;
        return o;
    };

    return setRecursive(obj, parts, value);
}

QVariant ConfigManager::getFromDefaults(const QString& path, const QVariant& defaultVal) const
{
    QVariant val = getByPath(m_defaults, path);
    if (val.isValid() && !val.isNull()) {
        return val;
    }
    return defaultVal;
}

} // namespace Utils
} // namespace LocalMind
