#ifndef LOCALMIND_CORE_APP_CONTROLLER_H
#define LOCALMIND_CORE_APP_CONTROLLER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include <memory>

// 前向声明 - 所有声明在 namespace LocalMind 之前
namespace LocalMind {
namespace Model { struct SearchResult; struct TaskInfo; struct AIMessage; struct KnowledgeDirectory; }
namespace Scanner { class FileScanner; class DirectoryWatcher; }
namespace Parser { class ParserFactory; }
namespace Storage { class DBManager; class FileRepository; class IndexRepository; class HistoryRepository; }
namespace Index { class SearchEngine; class InvertedIndex; }
namespace AI { class RAGPipeline; class Retriever; class PromptBuilder; class LLMClient; }
namespace Core { class ThreadPool; class TaskScheduler; class MessageBus; class SearchManager; }
namespace UI { class MainWindow; }
} // namespace LocalMind

namespace LocalMind {
namespace Core {

class AppController : public QObject {
    Q_OBJECT
public:
    static AppController& instance();

    bool initialize();
    void shutdown();
    bool isInitialized() const { return m_initialized; }

    Scanner::FileScanner& fileScanner();
    Storage::DBManager& dbManager();
    Storage::HistoryRepository& historyRepo();
    Index::SearchEngine& searchEngine();
    AI::RAGPipeline& ragPipeline();
    AI::LLMClient& llmClient();
    MessageBus& messageBus();
    ThreadPool& threadPool();
    TaskScheduler& taskScheduler();

    void setMainWindow(UI::MainWindow* window);

public slots:
    void onAddDirectory(const QString& dirPath);
    void onRemoveDirectory(const QString& dirPath);
    void onScanAll();
    void onStopScan();
    void onSearch(const QString& keyword);
    void onAIQuestion(const QString& question);
    void onPreviewDocument(int docId);
    void onPreviewFile(const QString& filePath);
    void onOpenSettings();
    void onClearAIHistory();

signals:
    void searchCompleted(const QList<Model::SearchResult>& results);
    void scanProgress(const Model::TaskInfo& info);
    void aiStreamChunk(const QString& chunk);
    void aiAnswerCompleted(const QString& answer);
    void aiError(const QString& message);
    void errorOccurred(const QString& message, const QString& detail = "");
    void directoryAdded(const QString& path);
    void directoryRemoved(const QString& path);

private:
    AppController();
    ~AppController();

    bool initLogger();
    bool initConfig();
    bool initDatabase();
    bool initIndex();
    void rebuildIndex();
    bool initParser();
    bool initScanner();
    bool initSearchEngine();
    bool initAI();
    bool initScheduler();
    bool initDirectoryWatcher();

    std::unique_ptr<Storage::DBManager> m_dbManager;
    std::unique_ptr<Storage::FileRepository> m_fileRepo;
    std::unique_ptr<Storage::IndexRepository> m_indexRepo;
    std::unique_ptr<Storage::HistoryRepository> m_historyRepo;
    std::unique_ptr<Parser::ParserFactory> m_parserFactory;
    std::unique_ptr<Index::InvertedIndex> m_invertedIndex;
    std::unique_ptr<Index::SearchEngine> m_searchEngine;
    std::unique_ptr<Scanner::FileScanner> m_fileScanner;
    std::unique_ptr<Scanner::DirectoryWatcher> m_dirWatcher;
    std::unique_ptr<AI::Retriever> m_retriever;
    std::unique_ptr<AI::PromptBuilder> m_promptBuilder;
    std::unique_ptr<AI::LLMClient> m_llmClient;
    std::unique_ptr<AI::RAGPipeline> m_ragPipeline;
    std::unique_ptr<MessageBus> m_messageBus;
    std::unique_ptr<ThreadPool> m_threadPool;
    std::unique_ptr<TaskScheduler> m_taskScheduler;
    std::unique_ptr<SearchManager> m_searchManager;

    UI::MainWindow* m_mainWindow = nullptr;
    bool m_initialized = false;
    QString m_lastSearchKeyword;
};

} // namespace Core
} // namespace LocalMind

// unique_ptr 成员需要完整类型定义（MinGW 7.3 要求）
#include "../storage/DBManager.h"
#include "../storage/FileRepository.h"
#include "../storage/IndexRepository.h"
#include "../storage/HistoryRepository.h"
#include "../parser/ParserFactory.h"
#include "../index/InvertedIndex.h"
#include "../index/SearchEngine.h"
#include "../scanner/FileScanner.h"
#include "../scanner/DirectoryWatcher.h"
#include "../ai/Retriever.h"
#include "../ai/PromptBuilder.h"
#include "../ai/LLMClient.h"
#include "../ai/RAGPipeline.h"
#include "MessageBus.h"
#include "ThreadPool.h"
#include "TaskScheduler.h"
#include "SearchManager.h"

#endif // LOCALMIND_CORE_APP_CONTROLLER_H
