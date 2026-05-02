#include "PreviewPanel.h"
#include "../utils/FileUtil.h"
#include "../utils/StringUtil.h"
#include "../utils/Logger.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTextBrowser>
#include <QLabel>
#include <QToolBar>
#include <QPushButton>
#include <QScrollBar>
#include <QTextCursor>
#include <QTextCharFormat>

namespace LocalMind {
namespace UI {

PreviewPanel::PreviewPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void PreviewPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(2);

    // 文件信息头
    m_fileInfoLabel = new QLabel(this);
    m_fileInfoLabel->setWordWrap(true);
    m_fileInfoLabel->setStyleSheet(
        "background:#f5f5f5; padding:6px 8px; border-radius:4px; "
        "font-size:12px; color:#333;");
    m_fileInfoLabel->setText("选择文档进行预览");
    m_fileInfoLabel->setMaximumHeight(80);
    mainLayout->addWidget(m_fileInfoLabel);

    // 导航工具栏
    auto* navLayout = new QHBoxLayout();
    auto* prevBtn = new QPushButton("◀ 上一个", this);
    auto* nextBtn = new QPushButton("下一个 ▶", this);
    m_navLabel = new QLabel("", this);
    m_navLabel->setStyleSheet("font-size:12px; color:#666;");

    navLayout->addWidget(prevBtn);
    navLayout->addWidget(m_navLabel);
    navLayout->addWidget(nextBtn);
    navLayout->addStretch();

    connect(prevBtn, &QPushButton::clicked, this, &PreviewPanel::onPreviousHighlight);
    connect(nextBtn, &QPushButton::clicked, this, &PreviewPanel::onNextHighlight);
    mainLayout->addLayout(navLayout);

    // 文档内容
    m_textBrowser = new QTextBrowser(this);
    m_textBrowser->setOpenExternalLinks(false);
    m_textBrowser->setReadOnly(true);
    m_textBrowser->setAcceptRichText(true);
    // 代码文件使用等宽字体
    m_textBrowser->setFontFamily("Consolas, 'Microsoft YaHei'");
    QFont browserFont = m_textBrowser->font();
    browserFont.setPointSize(11);
    m_textBrowser->setFont(browserFont);
    mainLayout->addWidget(m_textBrowser, 1);
}

void PreviewPanel::showDocument(const Model::FileDocument& doc,
                                  const QStringList& keywords) {
    m_keywords = keywords;
    m_currentHighlightIndex = 0;

    // 更新文件信息
    QString info = QString(
        "<b>%1</b><br>"
        "路径: %2<br>"
        "大小: %3 | 类型: %4 | 修改: %5")
        .arg(doc.fileName.toHtmlEscaped())
        .arg(doc.filePath.toHtmlEscaped())
        .arg(Utils::FileUtil::formatFileSize(doc.fileSize))
        .arg(doc.fileType.toUpper())
        .arg(doc.modifiedAt.toString("yyyy-MM-dd HH:mm:ss"));

    m_fileInfoLabel->setText(info);

    // 显示内容
    QString content = doc.content;

    // 对内容中的HTML特殊字符转义
    if (doc.fileType == "md") {
        // Markdown可以保留一些格式
        content = content.toHtmlEscaped();
        content.replace("\n", "<br>");
    } else if (doc.fileType == "cpp" || doc.fileType == "h" || doc.fileType == "hpp") {
        // 代码文件使用pre格式
        content = content.toHtmlEscaped();
        content = "<pre style='font-family:Consolas,monospace;font-size:11px;white-space:pre-wrap;'>" + content + "</pre>";
    } else {
        content = content.toHtmlEscaped();
        content.replace("\n", "<br>");
    }

    m_textBrowser->setHtml(content);

    // 应用高亮
    if (!keywords.isEmpty()) {
        applyHighlight(keywords);
    }

    m_navLabel->setText("");
    LOG_DEBUG(QStringLiteral("PreviewPanel: showing document '%1' (%2 chars)")
             .arg(doc.fileName).arg(doc.contentLength));
}

void PreviewPanel::clear() {
    m_textBrowser->clear();
    m_fileInfoLabel->setText("选择文档进行预览");
    m_keywords.clear();
    m_currentHighlightIndex = 0;
    m_totalHighlights = 0;
    m_navLabel->setText("");
}

void PreviewPanel::applyHighlight(const QStringList& keywords) {
    if (keywords.isEmpty()) {
        m_totalHighlights = 0;
        m_navLabel->setText("");
        return;
    }

    QString document = m_textBrowser->toPlainText();
    QTextDocument* doc = m_textBrowser->document();

    // 使用QTextCursor查找并高亮
    QTextCursor cursor(doc);
    m_totalHighlights = 0;

    for (const auto& keyword : keywords) {
        if (keyword.isEmpty()) continue;
        cursor.movePosition(QTextCursor::Start);

        QTextCharFormat highlightFormat;
        highlightFormat.setBackground(QColor(255, 235, 59)); // 黄色高亮
        highlightFormat.setFontWeight(QFont::Bold);

        while (!cursor.isNull() && !cursor.atEnd()) {
            cursor = doc->find(keyword, cursor);
            if (!cursor.isNull()) {
                cursor.mergeCharFormat(highlightFormat);
                m_totalHighlights++;
            }
        }
    }

    if (m_totalHighlights > 0) {
        m_currentHighlightIndex = 1;
        // 滚动到第一个匹配
        cursor = doc->find(keywords.first());
        if (!cursor.isNull()) {
            m_textBrowser->setTextCursor(cursor);
            m_textBrowser->ensureCursorVisible();
        }
        m_navLabel->setText(QStringLiteral("%1 / %2").arg(m_currentHighlightIndex).arg(m_totalHighlights));
    }
}

void PreviewPanel::highlightNext() {
    onNextHighlight();
}

void PreviewPanel::highlightPrevious() {
    onPreviousHighlight();
}

void PreviewPanel::onNextHighlight() {
    if (m_totalHighlights <= 0 || m_keywords.isEmpty()) return;

    m_currentHighlightIndex++;
    if (m_currentHighlightIndex > m_totalHighlights) {
        m_currentHighlightIndex = 1;
    }

    QTextDocument* doc = m_textBrowser->document();
    QTextCursor cursor(doc);
    QString keyword = m_keywords.first();
    for (int i = 0; i < m_currentHighlightIndex; ++i) {
        cursor = doc->find(keyword, cursor);
        if (cursor.isNull()) break;
    }

    if (!cursor.isNull()) {
        m_textBrowser->setTextCursor(cursor);
        m_textBrowser->ensureCursorVisible();
    }
    m_navLabel->setText(QStringLiteral("%1 / %2").arg(m_currentHighlightIndex).arg(m_totalHighlights));
}

void PreviewPanel::onPreviousHighlight() {
    if (m_totalHighlights <= 0 || m_keywords.isEmpty()) return;

    m_currentHighlightIndex--;
    if (m_currentHighlightIndex < 1) {
        m_currentHighlightIndex = m_totalHighlights;
    }

    QTextDocument* doc = m_textBrowser->document();
    QTextCursor cursor(doc);
    QString keyword = m_keywords.first();
    for (int i = 0; i < m_currentHighlightIndex; ++i) {
        cursor = doc->find(keyword, cursor);
        if (cursor.isNull()) break;
    }

    if (!cursor.isNull()) {
        m_textBrowser->setTextCursor(cursor);
        m_textBrowser->ensureCursorVisible();
    }
    m_navLabel->setText(QStringLiteral("%1 / %2").arg(m_currentHighlightIndex).arg(m_totalHighlights));
}

} // namespace UI
} // namespace LocalMind
