#include "MainWindow.h"
#include "SearchPanel.h"
#include "FileTreePanel.h"
#include "PreviewPanel.h"
#include "AIChatPanel.h"
#include "StatusBarPanel.h"
#include "SettingsDialog.h"
#include "../core/AppController.h"
#include "../model/SearchResult.h"
#include "../model/TaskInfo.h"
#include "../model/FileDocument.h"
#include "../model/SearchHistory.h"
#include "../utils/Logger.h"
#include "../utils/ConfigManager.h"
#include "../utils/FileUtil.h"

#include <QListWidget>
#include <QListWidgetItem>
#include <QMenuBar>
#include <QMenu>
#include <QToolBar>
#include <QStatusBar>
#include <QHBoxLayout>
#include <QCloseEvent>
#include <QApplication>
#include <QSettings>
#include <QMessageBox>
#include <QDir>

namespace LocalMind {
namespace UI {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("LocalMind - AI增强本地知识库与全文检索平台");
    setMinimumSize(1200, 800);
    resize(1400, 900);

    setupMenuBar();
    setupToolBar();
    setupCentralWidget();
    setupStatusBar();
    setupConnections();
    loadLayoutSettings();

    LOG_INFO("MainWindow: initialized");
}

MainWindow::~MainWindow() {
    saveLayoutSettings();
    LOG_INFO("MainWindow: destroyed");
}

void MainWindow::setAppController(Core::AppController* ctrl) {
    m_controller = ctrl;
}

void MainWindow::setupMenuBar() {
    // 文件菜单
    auto* fileMenu = menuBar()->addMenu("文件(&F)");

    m_addDirAction = fileMenu->addAction("添加知识目录(&O)");
    m_addDirAction->setShortcut(QKeySequence("Ctrl+O"));
    connect(m_addDirAction, &QAction::triggered, this, &MainWindow::onAddDirectory);

    m_scanAction = fileMenu->addAction("扫描全部(&S)");
    m_scanAction->setShortcut(QKeySequence("Ctrl+Shift+S"));
    connect(m_scanAction, &QAction::triggered, this, &MainWindow::onScanAll);

    m_stopAction = fileMenu->addAction("停止扫描(&X)");
    m_stopAction->setShortcut(QKeySequence("Ctrl+Shift+X"));
    connect(m_stopAction, &QAction::triggered, this, &MainWindow::onStopScan);

    fileMenu->addSeparator();

    m_exitAction = fileMenu->addAction("退出(&Q)");
    m_exitAction->setShortcut(QKeySequence("Alt+F4"));
    connect(m_exitAction, &QAction::triggered, this, &QMainWindow::close);

    // 编辑菜单
    auto* editMenu = menuBar()->addMenu("编辑(&E)");
    auto* findAction = editMenu->addAction("查找(&F)");
    findAction->setShortcut(QKeySequence("Ctrl+F"));
    connect(findAction, &QAction::triggered, this, [this]() {
        if (m_searchPanel) m_searchPanel->setFocus();
    });

    // 视图菜单
    auto* viewMenu = menuBar()->addMenu("视图(&V)");
    auto* fileTreeAction = viewMenu->addAction("显示文件树(&1)");
    fileTreeAction->setShortcut(QKeySequence("Ctrl+1"));
    connect(fileTreeAction, &QAction::triggered, this, [this]() {
        if (m_fileTreePanel) m_fileTreePanel->setVisible(!m_fileTreePanel->isVisible());
    });

    // 工具菜单
    auto* toolMenu = menuBar()->addMenu("工具(&T)");
    m_settingsAction = toolMenu->addAction("设置(&S)");
    m_settingsAction->setShortcut(QKeySequence("Ctrl+,"));
    connect(m_settingsAction, &QAction::triggered, this, &MainWindow::onSettings);

    // 帮助菜单
    auto* helpMenu = menuBar()->addMenu("帮助(&H)");
    m_aboutAction = helpMenu->addAction("关于 LocalMind(&A)");
    connect(m_aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
}

void MainWindow::setupToolBar() {
    auto* toolBar = addToolBar("主工具栏");
    toolBar->setMovable(false);
    toolBar->setIconSize(QSize(20, 20));

    toolBar->addAction(m_addDirAction);
    toolBar->addAction(m_scanAction);
    toolBar->addAction(m_stopAction);
    toolBar->addSeparator();
    toolBar->addAction(m_settingsAction);
    toolBar->addSeparator();

    // 搜索框放在工具栏右侧
    auto* spacer = new QWidget(toolBar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolBar->addWidget(spacer);
}

void MainWindow::setupCentralWidget() {
    m_searchPanel = new SearchPanel(this);
    m_fileTreePanel = new FileTreePanel(this);
    m_previewPanel = new PreviewPanel(this);
    m_aiChatPanel = new AIChatPanel(this);
    m_statusBarPanel = new StatusBarPanel(this);

    // 右侧垂直分割：搜索结果+AI面板 | 预览面板
    m_rightSplitter = new QSplitter(Qt::Horizontal);
    m_rightSplitter->addWidget(m_previewPanel);
    // AI面板放在中间下方，通过m_centerSplitter管理

    // 中间垂直分割：搜索面板 | AI面板
    m_centerSplitter = new QSplitter(Qt::Vertical);
    m_centerSplitter->addWidget(m_searchPanel);
    m_centerSplitter->addWidget(m_aiChatPanel);
    m_centerSplitter->setStretchFactor(0, 4);
    m_centerSplitter->setStretchFactor(1, 3);

    // 右侧：中间区域 | 预览
    auto* rightWidget = new QSplitter(Qt::Horizontal);
    rightWidget->addWidget(m_centerSplitter);
    rightWidget->addWidget(m_previewPanel);
    rightWidget->setStretchFactor(0, 5);
    rightWidget->setStretchFactor(1, 5);

    // 主水平分割：文件树 | 右侧区域
    m_mainSplitter = new QSplitter(Qt::Horizontal);
    m_mainSplitter->addWidget(m_fileTreePanel);
    m_mainSplitter->addWidget(rightWidget);
    m_mainSplitter->setStretchFactor(0, 2);
    m_mainSplitter->setStretchFactor(1, 8);

    setCentralWidget(m_mainSplitter);
}

void MainWindow::setupStatusBar() {
    auto* bar = statusBar();
    auto* container = new QWidget(bar);
    auto* layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);

    layout->addWidget(m_statusBarPanel);
    container->setLayout(layout);
    bar->addPermanentWidget(container, 1);
}

void MainWindow::setupConnections() {
    // 搜索面板信号
    connect(m_searchPanel, &SearchPanel::searchRequested,
            this, &MainWindow::onSearchTriggered);
    connect(m_searchPanel, &SearchPanel::resultClicked,
            this, &MainWindow::onResultClicked);

    // AI面板信号
    connect(m_aiChatPanel, &AIChatPanel::questionSubmitted,
            this, &MainWindow::onAIQuestion);
    connect(m_aiChatPanel, &AIChatPanel::clearHistoryRequested,
            this, [this]() {
        if (m_controller) m_controller->onClearAIHistory();
    });

    // 文件树信号
    connect(m_fileTreePanel, &FileTreePanel::addDirectoryRequested,
            this, &MainWindow::onAddDirectory);
    connect(m_fileTreePanel, &FileTreePanel::removeDirectoryRequested,
            this, [this](const QString& path) {
        if (m_controller) {
            m_controller->onRemoveDirectory(path);
        }
    });
    connect(m_fileTreePanel, &FileTreePanel::fileSelected,
            this, [this](const QString& path) {
        if (m_controller) {
            // 通过 filePath 查找文档 ID 进行预览
            m_controller->onPreviewFile(path);
        }
    });

    // 初始化 AI 状态显示
    updateAIStatus();
}

void MainWindow::loadLayoutSettings() {
    QSettings settings("LocalMind", "LocalMind");
    restoreGeometry(settings.value("windowGeometry").toByteArray());
    restoreState(settings.value("windowState").toByteArray());

    if (m_mainSplitter) {
        m_mainSplitter->restoreState(settings.value("mainSplitter").toByteArray());
    }
    if (m_rightSplitter) {
        m_rightSplitter->restoreState(settings.value("rightSplitter").toByteArray());
    }
    if (m_centerSplitter) {
        m_centerSplitter->restoreState(settings.value("centerSplitter").toByteArray());
    }
}

void MainWindow::saveLayoutSettings() {
    QSettings settings("LocalMind", "LocalMind");
    settings.setValue("windowGeometry", saveGeometry());
    settings.setValue("windowState", saveState());

    if (m_mainSplitter) {
        settings.setValue("mainSplitter", m_mainSplitter->saveState());
    }
    if (m_centerSplitter) {
        settings.setValue("centerSplitter", m_centerSplitter->saveState());
    }
}

void MainWindow::onAddDirectory() {
    if (m_controller) m_controller->onAddDirectory("");
}

void MainWindow::onRemoveDirectory() {
    LOG_INFO("MainWindow: remove directory requested");
}

void MainWindow::onScanAll() {
    if (m_controller) m_controller->onScanAll();
}

void MainWindow::onStopScan() {
    if (m_controller) m_controller->onStopScan();
}

void MainWindow::onSettings() {
    SettingsDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        updateAIStatus();
    }
}

void MainWindow::onAbout() {
    QMessageBox::about(this, "关于 LocalMind",
        "<h2>LocalMind</h2>"
        "<p>AI增强本地知识库与全文检索平台</p>"
        "<p>版本: 1.0.0</p>"
        "<p>构建: C++17 / Qt 6 / SQLite</p>"
        "<p>&copy; 2026 LocalMind Team</p>");
}

void MainWindow::onSearchTriggered(const QString& keyword) {
    if (m_controller) m_controller->onSearch(keyword);
}

void MainWindow::onResultClicked(int docId) {
    if (m_controller) m_controller->onPreviewDocument(docId);
    LOG_DEBUG(QStringLiteral("MainWindow: preview requested for docId=%1").arg(docId));
}

void MainWindow::onAIQuestion(const QString& question) {
    if (m_controller) m_controller->onAIQuestion(question);
}

void MainWindow::onScanProgress(const Model::TaskInfo& info) {
    if (m_statusBarPanel) {
        m_statusBarPanel->setScanProgress(info.processedItems, info.totalItems);
        m_statusBarPanel->showMessage(
            QStringLiteral("正在扫描: %1").arg(info.currentFile));
    }
}

void MainWindow::onSearchCompleted(const QList<Model::SearchResult>& results,
                                    const QString& keyword) {
    LOG_INFO(QStringLiteral("MainWindow::onSearchCompleted called, results=%1, keyword='%2'")
              .arg(results.size()).arg(keyword));

    if (m_searchPanel) {
        m_searchPanel->setSearchResults(results);
    }
    if (m_statusBarPanel) {
        m_statusBarPanel->showMessage(
            QStringLiteral("搜索 '%1' 完成，找到 %2 条结果").arg(keyword).arg(results.size()));
    }

    // 更新搜索历史下拉框（内部已 blockSignals 防止递归）
    if (m_controller) {
        auto historyList = m_controller->historyRepo().getRecentSearches(10);
        QStringList keywords;
        for (const auto& h : historyList) {
            keywords.append(h.keyword);
        }
        if (m_searchPanel) {
            m_searchPanel->loadSearchHistory(keywords);
        }
    }
}

void MainWindow::onAIStreamChunk(const QString& chunk) {
    if (m_aiChatPanel) m_aiChatPanel->appendStreamChunk(chunk);
}

void MainWindow::onAIAnswerCompleted(const QString& answer) {
    if (m_aiChatPanel) m_aiChatPanel->finishStream();
}

void MainWindow::onAIError(const QString& error) {
    if (m_aiChatPanel) {
        // 如果正在流式输出，先关闭气泡
        if (m_aiChatPanel->isStreaming()) {
            m_aiChatPanel->finishStream();
        }
        Model::AIMessage errMsg;
        errMsg.role = Model::MessageRole::Assistant;
        errMsg.content = error; // 纯文本，由 formatMessage 统一处理样式
        errMsg.isError = true; // 标记为错误消息，formatMessage 会特殊处理
        m_aiChatPanel->appendMessage(errMsg);
    }
}

void MainWindow::onDirectoryAdded(const QString& path) {
    if (m_fileTreePanel) {
        Model::KnowledgeDirectory dir;
        dir.dirPath = path;
        dir.dirName = QDir(path).dirName();
        m_fileTreePanel->addDirectory(dir);
    }
    if (m_statusBarPanel) {
        m_statusBarPanel->showMessage(QStringLiteral("已添加目录: %1").arg(path));
    }
}

void MainWindow::onDirectoryRemoved(const QString& path) {
    if (m_fileTreePanel) {
        m_fileTreePanel->removeDirectory(path);
    }
    if (m_statusBarPanel) {
        m_statusBarPanel->showMessage(QStringLiteral("已移除目录: %1").arg(path));
    }
}

void MainWindow::showPreviewDocument(const Model::FileDocument& doc, const QStringList& keywords) {
    if (m_previewPanel) {
        m_previewPanel->showDocument(doc, keywords);
    }
}

void MainWindow::updateAIStatus() {
    auto& config = Utils::ConfigManager::instance();
    QString apiKey = config.get("ai.apiKey", "").toString();
    QString apiUrl = config.get("ai.apiUrl", "").toString();
    bool connected = !apiKey.isEmpty() && !apiUrl.isEmpty();

    if (m_statusBarPanel) {
        m_statusBarPanel->setAIStatus(connected);
    }
}

void MainWindow::closeEvent(QCloseEvent* event) {
    saveLayoutSettings();
    QMainWindow::closeEvent(event);
}

} // namespace UI
} // namespace LocalMind
