#include "SearchPanel.h"
#include "../utils/StringUtil.h"
#include "../utils/FileUtil.h"
#include "../utils/Logger.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QListWidget>
#include <QLabel>
#include <QEvent>
#include <QKeyEvent>
#include <QTimer>

namespace LocalMind {
namespace UI {

SearchPanel::SearchPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void SearchPanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);

    // 搜索栏
    auto* searchLayout = new QHBoxLayout();
    m_searchInput = new QLineEdit(this);
    m_searchInput->setPlaceholderText("输入关键词搜索知识库...");
    m_searchInput->setMinimumHeight(32);
    m_searchInput->setClearButtonEnabled(true);

    m_searchBtn = new QPushButton("搜索", this);
    m_searchBtn->setMinimumWidth(60);

    m_clearBtn = new QPushButton("清除", this);
    m_clearBtn->setMinimumWidth(50);

    m_historyCombo = new QComboBox(this);
    m_historyCombo->setMinimumWidth(150);
    m_historyCombo->setEditable(false);

    searchLayout->addWidget(m_historyCombo);
    searchLayout->addWidget(m_searchInput, 1);
    searchLayout->addWidget(m_searchBtn);
    searchLayout->addWidget(m_clearBtn);
    mainLayout->addLayout(searchLayout);

    // 结果计数
    m_resultCountLabel = new QLabel("搜索结果", this);
    m_resultCountLabel->setStyleSheet("color: #888; font-size: 12px; padding: 2px 4px;");
    mainLayout->addWidget(m_resultCountLabel);

    // 结果列表
    m_resultsList = new QListWidget(this);
    m_resultsList->setAlternatingRowColors(true);
    m_resultsList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_resultsList->setSpacing(2);
    m_resultsList->setStyleSheet(
        "QListWidget { border: 1px solid #ccc; }"
        "QListWidget::item { padding: 4px; border-bottom: 1px solid #eee; }"
    );
    mainLayout->addWidget(m_resultsList, 1);

    // 信号连接
    connect(m_searchInput, &QLineEdit::returnPressed,
            this, &SearchPanel::onSearchInputReturnPressed);
    connect(m_searchBtn, &QPushButton::clicked,
            this, &SearchPanel::onSearchButtonClicked);
    connect(m_clearBtn, &QPushButton::clicked,
            this, &SearchPanel::onClearButtonClicked);
    connect(m_resultsList, &QListWidget::itemDoubleClicked,
            this, [this](QListWidgetItem* item) {
        if (item) {
            int row = m_resultsList->row(item);
            auto index = m_resultsList->model()->index(row, 0);
            onResultDoubleClicked(index);
        }
    });
    connect(m_historyCombo, &QComboBox::currentTextChanged,
            this, [this](const QString& text) {
        if (!text.isEmpty()) onHistorySelected(text);
    });
}

QString SearchPanel::currentKeyword() const {
    return m_searchInput->text();
}

void SearchPanel::setSearchResults(const QList<Model::SearchResult>& results) {
    m_results = results;
    m_resultsList->clear();

    LOG_INFO(QString("SearchPanel::setSearchResults called with %1 results").arg(results.size()));

    for (int i = 0; i < results.size(); ++i) {
        const auto& sr = results[i];

        QString snippet = sr.snippets.isEmpty()
            ? QString("(无匹配片段)")
            : sr.snippets.first().left(100);

        // 纯文本格式，避免 HTML 渲染问题
        QString itemText = QString("%1\n  %2 | %3 | %.2f\n  %4")
            .arg(sr.fileName)
            .arg(sr.fileType.toUpper())
            .arg(Utils::FileUtil::formatFileSize(sr.fileSize))
            .arg(sr.score, 0, 'f', 2)
            .arg(snippet);

        auto* item = new QListWidgetItem(itemText, m_resultsList);
        item->setData(Qt::UserRole, sr.docId);
        item->setData(Qt::UserRole + 1, sr.filePath);
        item->setData(Qt::UserRole + 2, sr.score);
    }

    updateResultCount(results.size());
}

void SearchPanel::clearResults() {
    m_results.clear();
    m_resultsList->clear();
    m_searchInput->clear();
    updateResultCount(0);
}

void SearchPanel::setFocus() {
    m_searchInput->setFocus();
    m_searchInput->selectAll();
}

void SearchPanel::loadSearchHistory(const QStringList& recentKeywords) {
    // 阻塞信号，防止 addItems 触发 currentTextChanged → onHistorySelected → 递归搜索
    m_historyCombo->blockSignals(true);
    QString current = m_historyCombo->currentText();
    m_historyCombo->clear();
    if (!recentKeywords.isEmpty()) {
        m_historyCombo->addItems(recentKeywords);
    }
    // 恢复之前的选择
    int idx = m_historyCombo->findText(current);
    if (idx >= 0) {
        m_historyCombo->setCurrentIndex(idx);
    } else if (m_historyCombo->count() > 0) {
        m_historyCombo->setCurrentIndex(-1);  // 不选中任何项，避免触发搜索
    }
    m_historyCombo->blockSignals(false);
}

void SearchPanel::updateResultCount(int count) {
    m_resultCountLabel->setText(QStringLiteral("搜索结果 (%1 条)").arg(count));
}

void SearchPanel::updateResultCountPublic(int count) {
    updateResultCount(count);
}

void SearchPanel::onSearchInputReturnPressed() {
    QString keyword = m_searchInput->text().trimmed();
    if (!keyword.isEmpty()) {
        m_searchInput->setEnabled(false);  // 防抖：搜索期间禁用输入
        emit searchRequested(keyword);
        QTimer::singleShot(300, this, [this]() { m_searchInput->setEnabled(true); });
    }
}

void SearchPanel::onSearchButtonClicked() {
    onSearchInputReturnPressed();
}

void SearchPanel::onClearButtonClicked() {
    clearResults();
    emit clearRequested();
}

void SearchPanel::onResultDoubleClicked(const QModelIndex& index) {
    if (!index.isValid()) return;
    int docId = index.data(Qt::UserRole).toInt();
    if (docId > 0) {
        emit resultClicked(docId);
    }
}

void SearchPanel::onHistorySelected(const QString& keyword) {
    m_searchInput->setText(keyword);
    emit searchRequested(keyword);
}

} // namespace UI
} // namespace LocalMind
