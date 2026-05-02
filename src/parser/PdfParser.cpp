#include "PdfParser.h"
#include "../utils/Logger.h"

#include <QFileInfo>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>

namespace LocalMind {
namespace Parser {

QString PdfParser::parse(const QString& filePath)
{
    QFileInfo fi(filePath);
    if (!fi.exists()) {
        LOG_ERROR(QString("PdfParser: 文件不存在 - %1").arg(filePath));
        return {};
    }

    // Qt 5.12 没有 QPdfDocument，使用外部工具 pdftotext（Poppler 工具集）
    // 尝试调用 pdftotext 命令行工具
    QProcess process;
    process.setProgram("pdftotext");
    process.setArguments({"-enc", "UTF-8", "-layout", filePath, "-"});
    process.start();

    if (!process.waitForStarted(3000)) {
        LOG_WARN(QString("PdfParser: pdftotext 未安装，尝试使用备用方案 - %1").arg(filePath));

        // 备用方案：尝试读取 PDF 中的原始文本流（简单提取）
        return extractTextFallback(filePath);
    }

    if (!process.waitForFinished(30000)) {
        LOG_ERROR(QString("PdfParser: pdftotext 执行超时 - %1").arg(filePath));
        process.kill();
        return {};
    }

    if (process.exitCode() != 0) {
        LOG_ERROR(QString("PdfParser: pdftotext 返回错误码=%1 - %2")
                  .arg(process.exitCode()).arg(filePath));
        return extractTextFallback(filePath);
    }

    QByteArray output = process.readAllStandardOutput();
    QString result = QString::fromUtf8(output);

    if (result.trimmed().isEmpty()) {
        LOG_WARN(QString("PdfParser: pdftotext 输出为空，尝试备用方案 - %1").arg(filePath));
        return extractTextFallback(filePath);
    }

    LOG_INFO(QString("PdfParser: 提取完成，共 %1 字符 - %2")
             .arg(result.size()).arg(filePath));
    return result;
}

QString PdfParser::extractTextFallback(const QString& filePath)
{
    // 备用方案：从 PDF 二进制中提取可读文本流
    // 这是一个简单的启发式方法，不完美但可工作
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        LOG_ERROR(QString("PdfParser: 无法打开 PDF 文件 - %1").arg(filePath));
        return {};
    }

    QByteArray data = file.readAll();
    file.close();

    QString result;
    bool inTextBlock = false;
    QString currentText;

    // 遍历 PDF 中的文本对象（BT...ET 块）
    for (int i = 0; i < data.size() - 2; ++i) {
        // 检测 BT (Begin Text) 标记
        if (data[i] == 'B' && data[i+1] == 'T' &&
            (i == 0 || data[i-1] == '\n' || data[i-1] == ' ')) {
            inTextBlock = true;
            currentText.clear();
            i += 1;
            continue;
        }

        // 检测 ET (End Text) 标记
        if (data[i] == 'E' && data[i+1] == 'T' &&
            (i == 0 || data[i-1] == '\n' || data[i-1] == ' ')) {
            if (!currentText.isEmpty()) {
                result += currentText + "\n";
            }
            inTextBlock = false;
            i += 1;
            continue;
        }

        if (inTextBlock) {
            // 检测 Tj 或 TJ 操作符 - PDF 文本显示命令
            // 格式: (...) Tj  或  [...] TJ
            if (data[i] == 'T' && i + 1 < data.size() && data[i+1] == 'j') {
                // 从当前 Tj 回溯查找括号内容
                int j = i - 1;
                while (j >= 0 && data[j] != '(' && data[j] != '<') j--;
                if (j >= 0 && data[j] == '(') {
                    int end = i - 1;
                    // 处理转义字符
                    QString extracted;
                    for (int k = j + 1; k < end; ++k) {
                        if (data[k] == '\\' && k + 1 < end) {
                            // 处理八进制或简单转义
                            char c = data[k+1];
                            if (c == 'n') extracted += '\n';
                            else if (c == 'r') extracted += '\r';
                            else if (c == 't') extracted += '\t';
                            else if (c == '(' || c == ')' || c == '\\') extracted += c;
                            else extracted += c;
                            k++;
                        } else if (static_cast<unsigned char>(data[k]) >= 32 &&
                                   static_cast<unsigned char>(data[k]) < 127) {
                            extracted += static_cast<char>(data[k]);
                        }
                    }
                    if (!extracted.trimmed().isEmpty()) {
                        currentText += extracted;
                    }
                }
                i += 1;
            }
        }
    }

    if (result.trimmed().isEmpty()) {
        LOG_WARN(QString("PdfParser: 无法从 PDF 中提取文本（建议安装 Poppler 工具包: pdftotext）- %1")
                 .arg(filePath));
    } else {
        LOG_INFO(QString("PdfParser: 备用方案提取了 %1 字符 - %2")
                 .arg(result.size()).arg(filePath));
    }

    return result;
}

bool PdfParser::supports(const QString& suffix) const
{
    return (suffix == "pdf");
}

QString PdfParser::name() const
{
    return "pdf";
}

} // namespace Parser
} // namespace LocalMind
