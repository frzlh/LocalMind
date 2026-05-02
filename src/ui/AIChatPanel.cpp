#include "AIChatPanel.h"
#include "../utils/Logger.h"
#include "../utils/StringUtil.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTextBrowser>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QFileInfo>
#include <QScrollBar>
#include <QDateTime>

namespace LocalMind {
namespace UI {

AIChatPanel::AIChatPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void AIChatPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(4);

    // 标题栏
    auto* titleLayout = new QHBoxLayout();
    auto* titleLabel = new QLabel("💬 AI 知识问答", this);
    titleLabel->setStyleSheet("font-weight:bold; font-size:13px;");
    m_clearBtn = new QPushButton("清空历史", this);
    m_clearBtn->setMaximumWidth(80);
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();
    titleLayout->addWidget(m_clearBtn);
    mainLayout->addLayout(titleLayout);

    // 聊天显示区
    m_chatDisplay = new QTextBrowser(this);
    m_chatDisplay->setReadOnly(true);
    m_chatDisplay->setAcceptRichText(true);
    m_chatDisplay->setOpenExternalLinks(false);
    m_chatDisplay->setStyleSheet(
        "QTextEdit { background:#FAFAFA; border:1px solid #E0E0E0; border-radius:4px; padding:8px; }");
    mainLayout->addWidget(m_chatDisplay, 1);

    // 引用文件标签
    m_contextLabel = new QLabel(this);
    m_contextLabel->setWordWrap(true);
    m_contextLabel->setStyleSheet(
        "color:#666; font-size:11px; padding:2px 4px; "
        "border-top:1px solid #E0E0E0;");
    m_contextLabel->setVisible(false);
    mainLayout->addWidget(m_contextLabel);

    // 输入区域
    auto* inputLayout = new QHBoxLayout();
    m_inputEdit = new QLineEdit(this);
    m_inputEdit->setPlaceholderText("输入你的问题...");
    m_inputEdit->setMinimumHeight(32);

    m_sendBtn = new QPushButton("发送", this);
    m_sendBtn->setMinimumWidth(60);
    m_sendBtn->setMinimumHeight(32);
    m_sendBtn->setDefault(true);

    inputLayout->addWidget(m_inputEdit, 1);
    inputLayout->addWidget(m_sendBtn);
    mainLayout->addLayout(inputLayout);

    // 信号
    connect(m_sendBtn, &QPushButton::clicked, this, &AIChatPanel::onSendClicked);
    connect(m_inputEdit, &QLineEdit::returnPressed, this, &AIChatPanel::onInputReturnPressed);
    connect(m_clearBtn, &QPushButton::clicked, this, &AIChatPanel::onClearClicked);

    // 初始欢迎消息
    m_chatDisplay->setHtml(
        "<div style='color:#2196F3;padding:8px;'>"
        "🤖 你好！我是 LocalMind AI 助手。<br>"
        "可以基于你的本地文档回答问题。<br>"
        "请输入你的问题开始对话。</div>");
}

QString AIChatPanel::formatMessage(const Model::AIMessage& msg) const {
    QString time = msg.createdAt.toString("HH:mm:ss");

    if (msg.isUser()) {
        return QString(
            "<div style='text-align:right; padding:6px 8px; margin:4px 0;'>"
            "<div style='color:#888; font-size:11px;'>%1</div>"
            "<div style='display:inline-block; background:#E3F2FD; color:#333; "
            "padding:8px 12px; border-radius:12px 12px 0 12px; max-width:80%%; text-align:left;'>"
            "%2</div></div>")
            .arg(time)
            .arg(Utils::StringUtil::escapeHtml(msg.content).replace("\n", "<br>"));
    } else if (msg.isError) {
        // 错误消息：红色样式
        return QString(
            "<div style='padding:6px 8px; margin:4px 0;'>"
            "<div style='color:#888; font-size:11px;'>%1</div>"
            "<div style='display:inline-block; background:#FFF0F0; color:#D32F2F; "
            "padding:8px 12px; border-radius:12px 12px 12px 0; max-width:80%%;'>"
            "%2</div></div>")
            .arg(time)
            .arg(Utils::StringUtil::escapeHtml(msg.content).replace("\n", "<br>"));
    } else {
        return QString(
            "<div style='padding:6px 8px; margin:4px 0;'>"
            "<div style='color:#888; font-size:11px;'>%1</div>"
            "<div style='display:inline-block; background:#F5F5F5; color:#333; "
            "padding:8px 12px; border-radius:12px 12px 12px 0; max-width:80%%;'>"
            "%2</div></div>")
            .arg(time)
            .arg(Utils::StringUtil::escapeHtml(msg.content).replace("\n", "<br>"));
    }
}

void AIChatPanel::appendMessage(const Model::AIMessage& msg) {
    m_chatDisplay->append(formatMessage(msg));
    scrollToBottom();
}

void AIChatPanel::appendStreamChunk(const QString& chunk) {
    if (!m_isStreaming) {
        // 开始新的流式回复：插入 AI 气泡头部
        m_isStreaming = true;
        m_streamBuffer.clear();
        QString time = QDateTime::currentDateTime().toString("HH:mm:ss");
        m_chatDisplay->append(
            "<div style='padding:6px 8px; margin:4px 0;'>"
            "<div style='color:#888; font-size:11px;'>" + time + "</div>"
            "<div style='display:inline-block; background:#F5F5F5; color:#333; "
            "padding:8px 12px; border-radius:12px 12px 12px 0; max-width:80%%; white-space:pre-wrap;'>"
        );
    }

    m_streamBuffer.append(chunk);
    QString escaped = Utils::StringUtil::escapeHtml(chunk).replace("\n", "<br>");
    m_chatDisplay->moveCursor(QTextCursor::End);
    m_chatDisplay->insertPlainText(chunk);
    scrollToBottom();
}

void AIChatPanel::finishStream() {
    m_isStreaming = false;
    m_streamBuffer.clear();
    // 关闭 AI 气泡的 div（用 insertHtml 避免 append 自动包 <p> 标签）
    m_chatDisplay->moveCursor(QTextCursor::End);
    m_chatDisplay->textCursor().insertHtml("</div></div>");
    scrollToBottom();
}

void AIChatPanel::clearChat() {
    m_chatDisplay->clear();
    m_streamBuffer.clear();
    m_isStreaming = false;
    m_contextLabel->setVisible(false);
    m_chatDisplay->setHtml(
        "<div style='color:#2196F3;padding:8px;'>"
        "🤖 对话已清空。请输入你的问题开始新对话。</div>");
}

void AIChatPanel::setContextFiles(const QStringList& files) {
    if (files.isEmpty()) {
        m_contextLabel->setVisible(false);
        return;
    }

    QString filesText;
    for (const auto& f : files) {
        if (filesText.length() > 200) {
            filesText.append("...");
            break;
        }
        if (!filesText.isEmpty()) filesText.append(", ");
        QFileInfo fi(f);
        filesText.append(fi.fileName());
    }

    m_contextLabel->setText(QStringLiteral("📎 引用文档: %1").arg(filesText));
    m_contextLabel->setVisible(true);
}

void AIChatPanel::onSendClicked() {
    QString text = m_inputEdit->text().trimmed();
    if (text.isEmpty()) return;

    // 显示用户消息
    Model::AIMessage userMsg;
    userMsg.role = Model::MessageRole::User;
    userMsg.content = text;
    userMsg.createdAt = QDateTime::currentDateTime();
    appendMessage(userMsg);

    m_inputEdit->clear();
    emit questionSubmitted(text);
}

void AIChatPanel::onInputReturnPressed() {
    onSendClicked();
}

void AIChatPanel::onClearClicked() {
    clearChat();
    emit clearHistoryRequested();
}

void AIChatPanel::scrollToBottom() {
    QScrollBar* bar = m_chatDisplay->verticalScrollBar();
    bar->setValue(bar->maximum());
}

} // namespace UI
} // namespace LocalMind
