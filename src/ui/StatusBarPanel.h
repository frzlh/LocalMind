#ifndef LOCALMIND_UI_STATUS_BAR_PANEL_H
#define LOCALMIND_UI_STATUS_BAR_PANEL_H

#include <QWidget>
#include <QString>

class QLabel;
class QProgressBar;

namespace LocalMind {
namespace UI {

class StatusBarPanel : public QWidget {
    Q_OBJECT
public:
    explicit StatusBarPanel(QWidget* parent = nullptr);

    void setScanProgress(int current, int total);
    void setSearchStatus(const QString& status);
    void setFileCount(int count);
    void setIndexTermCount(int count);
    void setAIStatus(bool connected);
    void showMessage(const QString& msg, int durationMs = 3000);
    void clearProgress();

private:
    void setupUI();

    QLabel* m_statusLabel = nullptr;
    QLabel* m_fileCountLabel = nullptr;
    QLabel* m_indexCountLabel = nullptr;
    QLabel* m_aiStatusLabel = nullptr;
    QProgressBar* m_progressBar = nullptr;
};

} // namespace UI
} // namespace LocalMind

#endif // LOCALMIND_UI_STATUS_BAR_PANEL_H
