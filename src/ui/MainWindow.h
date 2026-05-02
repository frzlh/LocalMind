#ifndef LOCALMIND_UI_MAIN_WINDOW_H
#define LOCALMIND_UI_MAIN_WINDOW_H

#include <QMainWindow>
#include <QSplitter>
#include <QAction>
#include <QLabel>
#include <QCloseEvent>

namespace LocalMind {
namespace UI {
class SearchPanel;
class FileTreePanel;
class PreviewPanel;
class AIChatPanel;
class StatusBarPanel;
}
namespace Model { struct SearchResult; struct TaskInfo; struct FileDocument; }
namespace Core { class AppController; }
}

namespace LocalMind {
namespace UI {

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

    void setAppController(Core::AppController* ctrl);

public slots:
    void onAIStreamChunk(const QString& chunk);
    void onAIAnswerCompleted(const QString& answer);
    void onAIError(const QString& error);
    void onScanProgress(const Model::TaskInfo& info);
    void onSearchCompleted(const QList<Model::SearchResult>& results, const QString& keyword);
    void onDirectoryAdded(const QString& path);
    void onDirectoryRemoved(const QString& path);
    void showPreviewDocument(const Model::FileDocument& doc, const QStringList& keywords);

private slots:
    void onAddDirectory();
    void onRemoveDirectory();
    void onScanAll();
    void onStopScan();
    void onSettings();
    void onAbout();
    void onSearchTriggered(const QString& keyword);
    void onResultClicked(int docId);
    void onAIQuestion(const QString& question);

private:
    void setupUI();
    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();
    void setupCentralWidget();
    void setupConnections();
    void loadLayoutSettings();
    void saveLayoutSettings();
    void updateAIStatus();
    void closeEvent(QCloseEvent* event) override;

    Core::AppController* m_controller = nullptr;

    SearchPanel* m_searchPanel = nullptr;
    FileTreePanel* m_fileTreePanel = nullptr;
    PreviewPanel* m_previewPanel = nullptr;
    AIChatPanel* m_aiChatPanel = nullptr;
    StatusBarPanel* m_statusBarPanel = nullptr;

    QSplitter* m_mainSplitter = nullptr;
    QSplitter* m_rightSplitter = nullptr;
    QSplitter* m_centerSplitter = nullptr;

    QAction* m_addDirAction = nullptr;
    QAction* m_scanAction = nullptr;
    QAction* m_stopAction = nullptr;
    QAction* m_settingsAction = nullptr;
    QAction* m_exitAction = nullptr;
    QAction* m_aboutAction = nullptr;
};

} // namespace UI
} // namespace LocalMind

#endif // LOCALMIND_UI_MAIN_WINDOW_H
