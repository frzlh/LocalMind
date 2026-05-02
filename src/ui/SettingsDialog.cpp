#include "SettingsDialog.h"
#include "../utils/ConfigManager.h"
#include "../core/AppController.h"
#include "../ai/LLMClient.h"
#include "../utils/Logger.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QTimer>

namespace LocalMind {
namespace UI {

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent)
{
    setupUI();
    loadSettings();
    setWindowTitle("设置");
    setMinimumWidth(520);
    setModal(true);
}

void SettingsDialog::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);

    // ===== AI 设置组 =====
    auto* aiGroup = new QGroupBox("AI 模型配置", this);
    auto* aiForm = new QFormLayout(aiGroup);

    m_apiUrlEdit = new QLineEdit(this);
    m_apiUrlEdit->setPlaceholderText("https://api.openai.com/v1/chat/completions");
    aiForm->addRow("API 地址:", m_apiUrlEdit);

    m_apiKeyEdit = new QLineEdit(this);
    m_apiKeyEdit->setPlaceholderText("sk-...");
    m_apiKeyEdit->setEchoMode(QLineEdit::Password);
    aiForm->addRow("API Key:", m_apiKeyEdit);

    m_modelEdit = new QLineEdit(this);
    m_modelEdit->setPlaceholderText("gpt-3.5-turbo");
    aiForm->addRow("模型名称:", m_modelEdit);

    m_temperatureSpin = new QDoubleSpinBox(this);
    m_temperatureSpin->setRange(0.0, 2.0);
    m_temperatureSpin->setSingleStep(0.1);
    m_temperatureSpin->setDecimals(1);
    aiForm->addRow("Temperature:", m_temperatureSpin);

    m_maxTokensSpin = new QSpinBox(this);
    m_maxTokensSpin->setRange(0, 32768);
    m_maxTokensSpin->setSingleStep(256);
    m_maxTokensSpin->setSpecialValueText("无限制");
    aiForm->addRow("最大 Token:", m_maxTokensSpin);

    m_timeoutSpin = new QSpinBox(this);
    m_timeoutSpin->setRange(10, 300);
    m_timeoutSpin->setSuffix(" 秒");
    aiForm->addRow("超时时间:", m_timeoutSpin);

    m_topKSpin = new QSpinBox(this);
    m_topKSpin->setRange(1, 20);
    aiForm->addRow("RAG TopK:", m_topKSpin);

    m_streamCheck = new QCheckBox("启用流式输出", this);
    m_streamCheck->setChecked(true);
    aiForm->addRow("", m_streamCheck);

    mainLayout->addWidget(aiGroup);

    // ===== 搜索设置组 =====
    auto* searchGroup = new QGroupBox("搜索设置", this);
    auto* searchForm = new QFormLayout(searchGroup);

    m_maxResultsSpin = new QSpinBox(this);
    m_maxResultsSpin->setRange(1, 500);
    searchForm->addRow("最大结果数:", m_maxResultsSpin);

    m_snippetLengthSpin = new QSpinBox(this);
    m_snippetLengthSpin->setRange(20, 500);
    m_snippetLengthSpin->setSuffix(" 字符");
    searchForm->addRow("摘要长度:", m_snippetLengthSpin);

    mainLayout->addWidget(searchGroup);

    // ===== 按钮 =====
    auto* btnLayout = new QHBoxLayout();

    m_testBtn = new QPushButton("测试连接", this);
    m_saveBtn = new QPushButton("保存", this);
    m_cancelBtn = new QPushButton("取消", this);

    m_saveBtn->setDefault(true);

    btnLayout->addWidget(m_testBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(m_saveBtn);
    btnLayout->addWidget(m_cancelBtn);

    mainLayout->addLayout(btnLayout);

    // 信号连接
    connect(m_saveBtn, &QPushButton::clicked, this, &SettingsDialog::onSaveClicked);
    connect(m_cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_testBtn, &QPushButton::clicked, this, &SettingsDialog::onTestConnectionClicked);
}

void SettingsDialog::loadSettings() {
    auto& config = Utils::ConfigManager::instance();

    m_apiUrlEdit->setText(config.get("ai.apiUrl", "https://api.openai.com/v1/chat/completions").toString());
    m_apiKeyEdit->setText(config.get("ai.apiKey", "").toString());
    m_modelEdit->setText(config.get("ai.modelName", "gpt-3.5-turbo").toString());
    m_temperatureSpin->setValue(config.get("ai.temperature", 0.7).toDouble());
    m_maxTokensSpin->setValue(config.get("ai.maxTokens", 2048).toInt());
    m_timeoutSpin->setValue(config.get("ai.timeout", 60).toInt());
    m_topKSpin->setValue(config.get("ai.topK", 5).toInt());
    m_streamCheck->setChecked(config.get("ai.streamEnabled", true).toBool());

    m_maxResultsSpin->setValue(config.get("search.maxResults", 100).toInt());
    m_snippetLengthSpin->setValue(config.get("search.snippetLength", 80).toInt());
}

void SettingsDialog::saveSettings() {
    auto& config = Utils::ConfigManager::instance();

    config.set("ai.apiUrl", m_apiUrlEdit->text());
    config.set("ai.apiKey", m_apiKeyEdit->text());
    config.set("ai.modelName", m_modelEdit->text());
    config.set("ai.temperature", m_temperatureSpin->value());
    config.set("ai.maxTokens", m_maxTokensSpin->value());
    config.set("ai.timeout", m_timeoutSpin->value());
    config.set("ai.topK", m_topKSpin->value());
    config.set("ai.streamEnabled", m_streamCheck->isChecked());

    config.set("search.maxResults", m_maxResultsSpin->value());
    config.set("search.snippetLength", m_snippetLengthSpin->value());

    config.save();
    LOG_INFO("Settings saved");
}

void SettingsDialog::onSaveClicked() {
    saveSettings();

    // 实时更新 LLMClient
    auto& controller = Core::AppController::instance();
    auto& llm = controller.llmClient();
    llm.setApiUrl(m_apiUrlEdit->text());
    llm.setApiKey(m_apiKeyEdit->text());
    llm.setModel(m_modelEdit->text());
    llm.setTimeout(m_timeoutSpin->value());

    QMessageBox::information(this, "设置", "设置已保存");
    accept();
}

void SettingsDialog::onTestConnectionClicked() {
    m_testBtn->setEnabled(false);
    m_testBtn->setText("测试中...");

    // 临时更新客户端配置用于测试
    auto& controller = Core::AppController::instance();
    auto& llm = controller.llmClient();
    llm.setApiUrl(m_apiUrlEdit->text());
    llm.setApiKey(m_apiKeyEdit->text());
    llm.setModel(m_modelEdit->text());
    llm.setTimeout(m_timeoutSpin->value());

    // 使用 QTimer::singleShot 确保事件循环处理
    QTimer::singleShot(0, this, [this]() {
        auto& controller = Core::AppController::instance();
        auto& llm = controller.llmClient();

        connect(&llm, &AI::LLMClient::connectionTestResult,
                this, [this](bool success, const QString& msg) {
            m_testBtn->setEnabled(true);
            m_testBtn->setText("测试连接");

            if (success) {
                QMessageBox::information(this, "测试结果", "连接成功: " + msg);
            } else {
                QMessageBox::warning(this, "测试结果", "连接失败: " + msg);
            }
        });

        llm.testConnection();
    });
}

} // namespace UI
} // namespace LocalMind
