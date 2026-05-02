#include "StatusBarPanel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QTimer>

namespace LocalMind {
namespace UI {

StatusBarPanel::StatusBarPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void StatusBarPanel::setupUI() {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    // 状态标签
    m_statusLabel = new QLabel("🟢 就绪", this);
    m_statusLabel->setStyleSheet("font-size:12px; min-width:80px;");
    layout->addWidget(m_statusLabel);

    // 文件数
    m_fileCountLabel = new QLabel("📁 0 个文件", this);
    m_fileCountLabel->setStyleSheet("font-size:12px; color:#666; min-width:100px;");
    layout->addWidget(m_fileCountLabel);

    // 索引词数
    m_indexCountLabel = new QLabel("🔤 0 个索引词", this);
    m_indexCountLabel->setStyleSheet("font-size:12px; color:#666; min-width:120px;");
    layout->addWidget(m_indexCountLabel);

    // AI状态
    m_aiStatusLabel = new QLabel("🤖 AI 未连接", this);
    m_aiStatusLabel->setStyleSheet("font-size:12px; color:#F44336; min-width:100px;");
    layout->addWidget(m_aiStatusLabel);

    layout->addStretch();

    // 进度条
    m_progressBar = new QProgressBar(this);
    m_progressBar->setMaximumHeight(16);
    m_progressBar->setMaximumWidth(300);
    m_progressBar->setTextVisible(true);
    m_progressBar->setFormat("%v/%m %p%");
    m_progressBar->setVisible(false);
    layout->addWidget(m_progressBar);
}

void StatusBarPanel::setScanProgress(int current, int total) {
    if (total > 0) {
        m_progressBar->setVisible(true);
        m_progressBar->setRange(0, total);
        m_progressBar->setValue(current);
        m_statusLabel->setText(QStringLiteral("🔄 扫描中..."));
        m_statusLabel->setStyleSheet("font-size:12px; color:#FF9800;");
    } else {
        clearProgress();
    }
}

void StatusBarPanel::setSearchStatus(const QString& status) {
    m_statusLabel->setText(status);
}

void StatusBarPanel::setFileCount(int count) {
    m_fileCountLabel->setText(QStringLiteral("📁 %1 个文件").arg(count));
}

void StatusBarPanel::setIndexTermCount(int count) {
    m_indexCountLabel->setText(QStringLiteral("🔤 %1 个索引词").arg(count));
}

void StatusBarPanel::setAIStatus(bool connected) {
    if (connected) {
        m_aiStatusLabel->setText("🤖 AI 已连接");
        m_aiStatusLabel->setStyleSheet("font-size:12px; color:#4CAF50;");
    } else {
        m_aiStatusLabel->setText("🤖 AI 未连接");
        m_aiStatusLabel->setStyleSheet("font-size:12px; color:#F44336;");
    }
}

void StatusBarPanel::showMessage(const QString& msg, int durationMs) {
    m_statusLabel->setText(msg);
    m_statusLabel->setStyleSheet("font-size:12px; color:#333;");

    if (durationMs > 0) {
        QTimer::singleShot(durationMs, this, [this]() {
            m_statusLabel->setText("🟢 就绪");
            m_statusLabel->setStyleSheet("font-size:12px;");
        });
    }
}

void StatusBarPanel::clearProgress() {
    m_progressBar->setVisible(false);
    m_progressBar->setValue(0);
    m_statusLabel->setText("🟢 就绪");
    m_statusLabel->setStyleSheet("font-size:12px;");
}

} // namespace UI
} // namespace LocalMind
