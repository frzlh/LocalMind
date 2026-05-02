#include "ParserFactory.h"
#include "../utils/Logger.h"

#include <QFileInfo>
#include <QCoreApplication>

#include "TxtParser.h"
#include "MdParser.h"
#include "PdfParser.h"
#include "DocxParser.h"
#include "CodeParser.h"
#include "LogParser.h"
#include "JsonParser.h"
#include "SqlParser.h"

namespace LocalMind {
namespace Parser {

ParserFactory::ParserFactory() = default;

ParserFactory& ParserFactory::instance()
{
    static ParserFactory inst;
    return inst;
}

void ParserFactory::registerParser(std::shared_ptr<IParser> parser)
{
    if (!parser) {
        LOG_WARN("ParserFactory::registerParser: 尝试注册空解析器");
        return;
    }
    LOG_INFO(QString("注册解析器: %1").arg(parser->name()));
    m_parsers.insert(parser->name().toLower(), parser);
}

std::shared_ptr<IParser> ParserFactory::getParser(const QString& suffix) const
{
    // 先按名称精确查找（name() 返回的是解析器标识，如 "txt"、"md"）
    auto it = m_parsers.find(suffix.toLower());
    if (it != m_parsers.end()) {
        return it.value();
    }
    // 再遍历所有解析器，用 supports 匹配
    for (auto it = m_parsers.begin(); it != m_parsers.end(); ++it) {
        if (it.value()->supports(suffix.toLower())) {
            return it.value();
        }
    }
    return nullptr;
}

QString ParserFactory::parse(const QString& filePath)
{
    QFileInfo fi(filePath);
    if (!fi.exists()) {
        LOG_ERROR(QString("ParserFactory::parse: 文件不存在 - %1").arg(filePath));
        return {};
    }

    QString suffix = fi.suffix().toLower();
    auto parser = getParser(suffix);
    if (!parser) {
        LOG_WARN(QString("ParserFactory::parse: 无可用解析器 - %1 (后缀: %2)")
                 .arg(filePath).arg(suffix));
        return {};
    }

    LOG_DEBUG(QString("ParserFactory::parse: 使用 %1 解析 %2")
              .arg(parser->name()).arg(filePath));
    return parser->parse(filePath);
}

bool ParserFactory::canParse(const QString& suffix) const
{
    return getParser(suffix) != nullptr;
}

QStringList ParserFactory::supportedExtensions() const
{
    QStringList exts;
    for (auto it = m_parsers.begin(); it != m_parsers.end(); ++it) {
        QString n = it.value()->name().toLower();
        if (!exts.contains(n)) {
            exts << n;
        }
    }
    exts.sort();
    return exts;
}

void ParserFactory::registerDefaults()
{
    if (!m_parsers.isEmpty()) {
        return; // 避免重复注册
    }

    registerParser(std::make_shared<TxtParser>());
    registerParser(std::make_shared<MdParser>());
    registerParser(std::make_shared<PdfParser>());
    registerParser(std::make_shared<DocxParser>());
    registerParser(std::make_shared<CodeParser>());
    registerParser(std::make_shared<LogParser>());
    registerParser(std::make_shared<JsonParser>());
    registerParser(std::make_shared<SqlParser>());

    LOG_INFO("ParserFactory: 已注册所有内置解析器");
}

} // namespace Parser
} // namespace LocalMind
