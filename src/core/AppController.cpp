#include "AppController.h"
#include "../utils/Logger.h"
#include "../utils/ConfigManager.h"
#include "../utils/FileUtil.h"
#include "../model/FileDocument.h"
#include "../model/KnowledgeDirectory.h"

#include "../parser/ParserFactory.h"
#include "../scanner/FileScanner.h"
#include "../scanner/DirectoryWatcher.h"
#include "../storage/DBManager.h"
#include "../storage/FileRepository.h"
#include "../storage/IndexRepository.h"
#include "../storage/HistoryRepository.h"
#include "../index/InvertedIndex.h"
#include "../index/SearchEngine.h"
#include "../ai/Retriever.h"
#include "../ai/PromptBuilder.h"
#include "../ai/LLMClient.h"
#include "../ai/RAGPipeline.h"
#include "../ui/MainWindow.h"

#include <QApplication>
#include <QDir>
#include <QSqlQuery>
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QThread>
#include <QTimer>

namespace LocalMind {
namespace Core {

AppController& AppController::instance() {
    static AppController inst;
    return inst;
}

AppController::AppController() = default;

AppController::~AppController() {
    shutdown();
}

bool AppController::initialize() {
    LOG_INFO("=== LocalMind Starting ===");

    if (!initLogger()) { LOG_ERROR("initLogger failed"); return false; }
    if (!initConfig()) { LOG_ERROR("initConfig failed"); return false; }
    if (!initDatabase()) { LOG_ERROR("initDatabase failed"); return false; }
    if (!initParser()) { LOG_ERROR("initParser failed"); return false; }
    if (!initIndex()) { LOG_ERROR("initIndex failed"); return false; }
    if (!initScanner()) { LOG_ERROR("initScanner failed"); return false; }
    if (!initSearchEngine()) { LOG_ERROR("initSearchEngine failed"); return false; }
    if (!initAI()) { LOG_ERROR("initAI failed"); return false; }
    if (!initScheduler()) { LOG_ERROR("initScheduler failed"); return false; }
    if (!initDirectoryWatcher()) { LOG_ERROR("initDirectoryWatcher failed"); return false; }

    m_initialized = true;
    LOG_INFO("=== LocalMind Initialized Successfully ===");
    return true;
}

void AppController::shutdown() {
    if (!m_initialized) return;

    LOG_INFO("=== LocalMind Shutting Down ===");

    if (m_taskScheduler) m_taskScheduler->shutdown();
    if (m_dirWatcher) m_dirWatcher->unwatchAll();
    if (m_searchEngine) m_searchEngine->saveIndex();
    if (m_dbManager) m_dbManager->shutdown();

    m_initialized = false;
    LOG_INFO("=== LocalMind Shutdown Complete ===");
}

bool AppController::initLogger() {
    auto& config = Utils::ConfigManager::instance();
    QString logDir = config.get("logging.logDir", QString("logs")).toString();
    Utils::FileUtil::ensureDirectory(logDir);

    auto& logger = Utils::Logger::instance();
    logger.setLogDir(logDir);

    QString levelStr = config.get("logging.level", QString("INFO")).toString();
    if (levelStr == "DEBUG") logger.setLevel(Utils::Logger::Level::DEBUG);
    else if (levelStr == "WARN") logger.setLevel(Utils::Logger::Level::WARN);
    else logger.setLevel(Utils::Logger::Level::INFO);

    LOG_INFO("Logger initialized");
    return true;
}

bool AppController::initConfig() {
    QString appDir = QApplication::applicationDirPath();
    QString defaultConfigPath = appDir + "/../config/default_config.json";
    QString userConfigPath = appDir + "/../config/user_config.json";

    auto& config = Utils::ConfigManager::instance();
    config.load(userConfigPath);
    LOG_INFO("ConfigManager initialized");
    return true;
}

bool AppController::initDatabase() {
    QString appDir = QApplication::applicationDirPath();
    QString dbPath = QApplication::applicationDirPath() + "/../database/localmind.db";

    Utils::FileUtil::ensureDirectory(QFileInfo(dbPath).absolutePath());

    m_dbManager = std::make_unique<Storage::DBManager>();
    if (!m_dbManager->initialize(dbPath)) {
        LOG_ERROR("Failed to initialize database");
        return false;
    }

    m_fileRepo = std::make_unique<Storage::FileRepository>(*m_dbManager);
    m_indexRepo = std::make_unique<Storage::IndexRepository>(*m_dbManager);
    m_historyRepo = std::make_unique<Storage::HistoryRepository>(*m_dbManager);

    LOG_INFO("Database initialized");
    return true;
}

bool AppController::initParser() {
    m_parserFactory = std::make_unique<Parser::ParserFactory>();
    m_parserFactory->registerDefaults();
    LOG_INFO(QStringLiteral("ParserFactory initialized: %1 parsers registered")
             .arg(m_parserFactory->supportedExtensions().join(", ")));
    return true;
}

bool AppController::initIndex() {
    m_invertedIndex = std::make_unique<Index::InvertedIndex>();
    m_invertedIndex->loadFromDatabase(*m_indexRepo);

    int termsInIndex = m_invertedIndex->termCount();
    int docsInDb = m_fileRepo->totalCount();

    LOG_INFO(QStringLiteral("InvertedIndex initialized: %1 terms, %2 docs in DB")
             .arg(termsInIndex).arg(docsInDb));

    // 检查分词器版本，版本变化时需要重建索引
    auto& config = Utils::ConfigManager::instance();
    int currentTokenizerVersion = 3; // v3: 索引包含文件名
    int savedTokenizerVersion = config.get("index.tokenizerVersion", QVariant(1)).toInt();

    bool needRebuild = false;
    if (termsInIndex == 0 && docsInDb > 0) {
        LOG_INFO(QStringLiteral("Index is empty but database has %1 files, rebuilding...").arg(docsInDb));
        needRebuild = true;
    } else if (savedTokenizerVersion < currentTokenizerVersion) {
        LOG_INFO(QStringLiteral("Tokenizer version upgraded (%1 -> %2), rebuilding index...")
                 .arg(savedTokenizerVersion).arg(currentTokenizerVersion));
        needRebuild = true;
    }

    if (needRebuild) {
        rebuildIndex();
        config.set("index.tokenizerVersion", currentTokenizerVersion);
    }

    return true;
}

void AppController::rebuildIndex() {
    auto docs = m_fileRepo->findAll();
    int rebuilt = 0;

    for (const auto& doc : docs) {
        if (doc.isValid() && !doc.content.isEmpty()) {
            // 文件名重复加入索引文本，提升文件名搜索权重
            QString indexText = doc.fileName + " " + doc.fileName + " " + doc.fileName + " " + doc.content;
            m_invertedIndex->addDocument(doc.id, indexText);
            rebuilt++;
        }
    }

    if (rebuilt > 0) {
        m_invertedIndex->saveToDatabase(*m_indexRepo);
        LOG_INFO(QStringLiteral("Index rebuilt successfully: %1 documents indexed, %2 terms")
                 .arg(rebuilt).arg(m_invertedIndex->termCount()));
    } else {
        LOG_WARN("No documents with content found for index rebuild");
    }
}

bool AppController::initScanner() {
    m_fileScanner = std::make_unique<Scanner::FileScanner>(
        *m_parserFactory, *m_dbManager, *m_fileRepo, *m_invertedIndex);
    LOG_INFO("FileScanner initialized");
    return true;
}

bool AppController::initSearchEngine() {
    m_searchEngine = std::make_unique<Index::SearchEngine>(
        *m_invertedIndex, *m_fileRepo, *m_indexRepo);
    LOG_INFO("SearchEngine initialized");
    return true;
}

bool AppController::initAI() {
    m_retriever = std::make_unique<AI::Retriever>(*m_searchEngine, *m_fileRepo);
    m_promptBuilder = std::make_unique<AI::PromptBuilder>();
    m_llmClient = std::make_unique<AI::LLMClient>();
    m_ragPipeline = std::make_unique<AI::RAGPipeline>(
        *m_retriever, *m_promptBuilder, *m_llmClient, *m_historyRepo);
    LOG_INFO("AI RAG Pipeline initialized");
    return true;
}

bool AppController::initScheduler() {
    m_threadPool = std::make_unique<ThreadPool>();
    m_taskScheduler = std::make_unique<TaskScheduler>();

    // 定期增量扫描（在主线程执行，避免跨线程 SQLite 访问）
    auto& config = Utils::ConfigManager::instance();
    int scanInterval = config.get("scanner.autoScanInterval", 300).toInt() * 1000;
    m_taskScheduler->scheduleRepeating("auto_scan", [this]() {
        if (!m_fileScanner->isScanning()) {
            // 定时器回调在主线程，查询目录列表
            QSqlQuery q(m_dbManager->database());
            q.exec("SELECT dir_path, id FROM knowledge_directories WHERE enabled = 1");
            QStringList dirs;
            QList<int> ids;
            while (q.next()) {
                dirs.append(q.value(0).toString());
                ids.append(q.value(1).toInt());
            }
            // 在主线程同步执行增量扫描
            if (!dirs.isEmpty()) {
                for (int i = 0; i < dirs.size(); ++i) {
                    if (m_fileScanner->isCancelled()) break;
                    m_fileScanner->incrementalScan(dirs[i], ids[i]);
                }
            }
        }
    }, scanInterval);

    LOG_INFO("TaskScheduler initialized");
    return true;
}

bool AppController::initDirectoryWatcher() {
    m_dirWatcher = std::make_unique<Scanner::DirectoryWatcher>(*m_fileScanner);

    // 加载已注册目录并开始监听
    QSqlQuery q(m_dbManager->database());
    q.exec("SELECT dir_path FROM knowledge_directories WHERE enabled = 1");
    while (q.next()) {
        m_dirWatcher->watch(q.value(0).toString());
    }

    LOG_INFO("DirectoryWatcher initialized");
    return true;
}

void AppController::setMainWindow(UI::MainWindow* window) {
    m_mainWindow = window;

    // 连接信号
    connect(m_fileScanner.get(), &Scanner::FileScanner::progressChanged,
            this, &AppController::scanProgress);
    connect(m_fileScanner.get(), &Scanner::FileScanner::scanCompleted,
            this, [this](int total, int added, int updated, int skipped) {
        Q_UNUSED(total);
        Q_UNUSED(added);
        Q_UNUSED(updated);
        Q_UNUSED(skipped);
        // 更新索引
        m_searchEngine->saveIndex();
        LOG_INFO(QStringLiteral("Scan completed: added=%1 updated=%2 skipped=%3")
                 .arg(added).arg(updated).arg(skipped));
    });

    // RAG Pipeline → AppController（转发）
    connect(m_ragPipeline.get(), &AI::RAGPipeline::streamChunk,
            this, &AppController::aiStreamChunk);
    connect(m_ragPipeline.get(), &AI::RAGPipeline::answerCompleted,
            this, &AppController::aiAnswerCompleted);
    connect(m_ragPipeline.get(), &AI::RAGPipeline::errorOccurred,
            this, &AppController::aiError);

    // AppController → MainWindow（AI 信号传递到 UI）
    connect(this, &AppController::aiStreamChunk,
            window, &UI::MainWindow::onAIStreamChunk);
    connect(this, &AppController::aiAnswerCompleted,
            window, &UI::MainWindow::onAIAnswerCompleted);
    connect(this, &AppController::aiError,
            window, &UI::MainWindow::onAIError);

    // 扫描进度 → MainWindow
    connect(this, &AppController::scanProgress,
            window, &UI::MainWindow::onScanProgress);

    // 搜索完成 → MainWindow
    connect(this, &AppController::searchCompleted,
            this, [this](const QList<Model::SearchResult>& results) {
        LOG_DEBUG(QStringLiteral("AppController: searchCompleted signal received, results=%1, mainWindow=%2")
                  .arg(results.size()).arg(m_mainWindow ? "valid" : "null"));
        if (m_mainWindow) {
            m_mainWindow->onSearchCompleted(results, m_lastSearchKeyword);
        }
    });

    // 目录变更 → MainWindow → FileTreePanel
    connect(this, &AppController::directoryAdded,
            window, &UI::MainWindow::onDirectoryAdded);
    connect(this, &AppController::directoryRemoved,
            window, &UI::MainWindow::onDirectoryRemoved);

    // 加载已有的知识目录到文件树
    QSqlQuery loadQ(m_dbManager->database());
    loadQ.exec("SELECT dir_path, dir_name FROM knowledge_directories WHERE enabled = 1");
    while (loadQ.next()) {
        Model::KnowledgeDirectory dir;
        dir.dirPath = loadQ.value(0).toString();
        dir.dirName = loadQ.value(1).toString();
        emit directoryAdded(dir.dirPath);
    }
}

void AppController::onAddDirectory(const QString& /*dirPath*/) {
    // 弹出目录选择对话框
    QString dir = QFileDialog::getExistingDirectory(
        m_mainWindow, "选择知识库目录", "",
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (dir.isEmpty()) return;

    // 防护：禁止添加盘符根目录（如 C:/, E:/），会导致遍历全盘崩溃
    QDir testDir(dir);
    if (testDir.isRoot()) {
        QMessageBox::warning(m_mainWindow, "警告", "不能添加磁盘根目录作为知识库，请选择具体的文件夹。");
        LOG_WARN(QStringLiteral("Rejected root directory: %1").arg(dir));
        return;
    }

    // 写入数据库
    QSqlQuery q(m_dbManager->database());
    q.prepare("INSERT OR IGNORE INTO knowledge_directories (dir_path, dir_name, enabled, created_at) "
              "VALUES (?, ?, 1, datetime('now','localtime'))");
    q.addBindValue(dir);
    q.addBindValue(QDir(dir).dirName());
    if (!q.exec()) {
        LOG_ERROR(QStringLiteral("Failed to add directory: %1").arg(q.lastError().text()));
        return;
    }

    // 开始监听
    m_dirWatcher->watch(dir);

    // 通知 UI 更新文件树
    emit directoryAdded(dir);

    // 延迟执行全量扫描（让 UI 先完成目录树更新，扫描在主线程同步执行）
    int dirId = q.lastInsertId().toInt();
    QTimer::singleShot(200, this, [this, dir, dirId]() {
        if (!m_fileScanner->isScanning() && !m_fileScanner->isCancelled()) {
            m_fileScanner->fullScan(dir, dirId);
        }
    });

    LOG_INFO(QStringLiteral("Added directory: %1 (scan scheduled)").arg(dir));
}

void AppController::onRemoveDirectory(const QString& dirPath) {
    QSqlQuery q(m_dbManager->database());
    q.prepare("DELETE FROM knowledge_directories WHERE dir_path = ?");
    q.addBindValue(dirPath);
    q.exec();

    m_dirWatcher->unwatch(dirPath);

    // 通知 UI 更新文件树
    emit directoryRemoved(dirPath);

    LOG_INFO(QStringLiteral("Removed directory: %1").arg(dirPath));
}

void AppController::onScanAll() {
    if (m_fileScanner->isScanning()) {
        LOG_WARN("Scan already in progress, ignoring");
        return;
    }

    // 在主线程查询目录列表
    struct DirEntry { QString path; int id; };
    QList<DirEntry> dirs;
    QSqlQuery q(m_dbManager->database());
    q.exec("SELECT dir_path, id FROM knowledge_directories WHERE enabled = 1");
    while (q.next()) {
        dirs.append({q.value(0).toString(), q.value(1).toInt()});
    }

    if (dirs.isEmpty()) {
        LOG_WARN("No enabled directories to scan");
        return;
    }

    LOG_INFO(QStringLiteral("ScanAll: starting scan of %1 directories").arg(dirs.size()));

    // 在主线程同步执行扫描，避免跨线程访问 QSqlDatabase（Qt 禁止跨线程使用同一连接）
    // FileScanner::fullScan 内部会定期调用 processEvents 保持 UI 响应
    for (int i = 0; i < dirs.size(); ++i) {
        if (m_fileScanner->isCancelled()) {
            LOG_INFO(QStringLiteral("ScanAll: cancelled before scanning directory %1/%2: %3")
                     .arg(i + 1).arg(dirs.size()).arg(dirs[i].path));
            break;
        }
        m_fileScanner->fullScan(dirs[i].path, dirs[i].id);
    }
}

void AppController::onStopScan() {
    m_fileScanner->cancel();
    LOG_INFO("Scan stop requested");
}

void AppController::onSearch(const QString& keyword) {
    if (!m_searchEngine) return;

    m_lastSearchKeyword = keyword;

    // 搜索前检查索引状态，如果为空则立即重建
    if (m_invertedIndex->termCount() == 0) {
        LOG_WARN("Search requested but index is empty, rebuilding...");
        rebuildIndex();
    }

    // 先保存搜索历史（在主线程操作数据库，避免跨线程崩溃）
    Model::SearchHistory history;
    history.keyword = keyword;
    history.resultCount = 0; // 先记录0，搜索完成后可能不更新
    history.searchedAt = QDateTime::currentDateTime();
    m_historyRepo->insertSearch(history);

    // 搜索在主线程同步执行（索引量小，BM25搜索毫秒级完成，避免跨线程信号传递问题）
    auto results = m_searchEngine->search(keyword, 100);
    LOG_INFO(QStringLiteral("AppController: search '%1' returned %2 results").arg(keyword).arg(results.size()));
    if (m_mainWindow) {
        m_mainWindow->onSearchCompleted(results, m_lastSearchKeyword);
    }
}

void AppController::onAIQuestion(const QString& question) {
    if (!m_ragPipeline) {
        LOG_ERROR("onAIQuestion: RAGPipeline is null!");
        return;
    }
    LOG_INFO(QStringLiteral("AppController: forwarding question to RAGPipeline: %1").arg(question));
    m_ragPipeline->ask(question);
}

void AppController::onPreviewDocument(int docId) {
    auto doc = m_fileRepo->findById(docId);
    if (!doc.isValid()) return;

    if (m_mainWindow) {
        m_mainWindow->showPreviewDocument(doc, m_lastSearchKeyword.split(" ", QString::SkipEmptyParts));
    }
}

void AppController::onPreviewFile(const QString& filePath) {
    auto doc = m_fileRepo->findByPath(filePath);
    if (!doc.isValid()) {
        // 文件未被扫描入库，使用 ParserFactory 解析（支持 docx/pdf 等二进制格式）
        Model::FileDocument tempDoc;
        tempDoc.id = -1;
        tempDoc.filePath = filePath;
        tempDoc.fileName = QFileInfo(filePath).fileName();
        tempDoc.fileType = QFileInfo(filePath).suffix().toLower();

        // 先尝试用 ParserFactory 解析（docx/pdf 等二进制格式）
        QString parsedContent = m_parserFactory->parse(filePath);
        if (!parsedContent.isEmpty()) {
            tempDoc.content = parsedContent;
        } else {
            // 回退：直接读文本文件（txt/md/cpp 等）
            QFile file(filePath);
            if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
                QTextStream stream(&file);
                stream.setCodec("UTF-8");
                tempDoc.content = stream.readAll();
                file.close();

                // UTF-8 读取为空或全是替换字符，尝试 GBK 回退
                if (tempDoc.content.isEmpty() || tempDoc.content.contains(QChar(0xFFFD))) {
                    file.close();
                    if (file.open(QIODevice::ReadOnly)) {
                        stream.setCodec("GBK");
                        tempDoc.content = stream.readAll();
                        file.close();
                    }
                }
            }
        }

        if (tempDoc.content.isEmpty()) return;

        if (m_mainWindow) {
            m_mainWindow->showPreviewDocument(tempDoc, QStringList());
        }
        return;
    }

    if (m_mainWindow) {
        m_mainWindow->showPreviewDocument(doc, QStringList());
    }
}

void AppController::onOpenSettings() {
    LOG_INFO("Settings dialog requested (not yet implemented)");
}

void AppController::onClearAIHistory() {
    if (m_ragPipeline) m_ragPipeline->clearChatHistory();
}

// Getters
Scanner::FileScanner& AppController::fileScanner() { return *m_fileScanner; }
Storage::DBManager& AppController::dbManager() { return *m_dbManager; }
Storage::HistoryRepository& AppController::historyRepo() { return *m_historyRepo; }
Index::SearchEngine& AppController::searchEngine() { return *m_searchEngine; }
AI::RAGPipeline& AppController::ragPipeline() { return *m_ragPipeline; }
AI::LLMClient& AppController::llmClient() { return *m_llmClient; }
MessageBus& AppController::messageBus() { return MessageBus::instance(); }
ThreadPool& AppController::threadPool() { return *m_threadPool; }
TaskScheduler& AppController::taskScheduler() { return *m_taskScheduler; }

} // namespace Core
} // namespace LocalMind

#include <QFileDialog>
