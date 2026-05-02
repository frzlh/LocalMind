#include "JsonHelper.h"

#include <QFile>
#include <QFileInfo>
#include <QDir>
#include "Logger.h"

namespace LocalMind {
namespace Utils {

// ============================================================================
// 文件读写
// ============================================================================

QJsonObject JsonHelper::fromFile(const QString& path)
{
    QFile file(path);
    if (!file.exists()) {
        LOG_WARN(QString("JSON 文件不存在: %1").arg(path));
        return QJsonObject();
    }

    if (!file.open(QIODevice::ReadOnly)) {
        LOG_ERROR(QString("无法打开 JSON 文件: %1").arg(path));
        return QJsonObject();
    }

    QByteArray data = file.readAll();
    file.close();

    if (data.isEmpty()) {
        LOG_WARN(QString("JSON 文件为空: %1").arg(path));
        return QJsonObject();
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        LOG_ERROR(QString("JSON 解析失败: %1 - %2")
                      .arg(path, parseError.errorString()));
        return QJsonObject();
    }

    if (!doc.isObject()) {
        LOG_ERROR(QString("JSON 文件根元素不是对象: %1").arg(path));
        return QJsonObject();
    }

    return doc.object();
}

bool JsonHelper::toFile(const QString& path, const QJsonObject& obj, bool pretty)
{
    // 确保父目录存在
    QFileInfo fi(path);
    QDir dir = fi.absoluteDir();
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        LOG_ERROR(QString("无法写入 JSON 文件: %1").arg(path));
        return false;
    }

    QJsonDocument doc(obj);
    QByteArray data = pretty
        ? doc.toJson(QJsonDocument::Indented)
        : doc.toJson(QJsonDocument::Compact);

    qint64 written = file.write(data);
    file.close();

    if (written != data.size()) {
        LOG_ERROR(QString("JSON 文件写入不完整: %1").arg(path));
        return false;
    }

    return true;
}

// ============================================================================
// 数据转换
// ============================================================================

QJsonDocument JsonHelper::fromJson(const QByteArray& data)
{
    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        LOG_ERROR(QString("JSON 解析失败: %1").arg(parseError.errorString()));
        return QJsonDocument();
    }

    return doc;
}

QByteArray JsonHelper::toJson(const QJsonObject& obj, bool pretty)
{
    QJsonDocument doc(obj);
    return pretty
        ? doc.toJson(QJsonDocument::Indented)
        : doc.toJson(QJsonDocument::Compact);
}

// ============================================================================
// 数组转换
// ============================================================================

QJsonArray JsonHelper::toJsonArray(const QStringList& list)
{
    QJsonArray arr;
    for (const QString& item : list) {
        arr.append(item);
    }
    return arr;
}

QStringList JsonHelper::toStringList(const QJsonArray& arr)
{
    QStringList result;
    result.reserve(arr.size());

    for (const QJsonValue& val : arr) {
        if (val.isString()) {
            result.append(val.toString());
        }
    }

    return result;
}

// ============================================================================
// 合并与验证
// ============================================================================

QJsonObject JsonHelper::merge(const QJsonObject& base, const QJsonObject& overlay)
{
    QJsonObject result = base;

    for (auto it = overlay.begin(); it != overlay.end(); ++it) {
        const QString& key = it.key();
        const QJsonValue& overlayVal = it.value();

        if (result.contains(key)) {
            QJsonValue baseVal = result.value(key);

            if (baseVal.isObject() && overlayVal.isObject()) {
                result[key] = merge(baseVal.toObject(), overlayVal.toObject());
            } else {
                result[key] = overlayVal;
            }
        } else {
            result[key] = overlayVal;
        }
    }

    return result;
}

bool JsonHelper::validate(const QByteArray& data)
{
    QJsonParseError parseError;
    QJsonDocument::fromJson(data, &parseError);
    return parseError.error == QJsonParseError::NoError;
}

} // namespace Utils
} // namespace LocalMind
