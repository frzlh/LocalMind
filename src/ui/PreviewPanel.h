#ifndef LOCALMIND_UI_PREVIEW_PANEL_H
#define LOCALMIND_UI_PREVIEW_PANEL_H

#include <QWidget>
#include <QString>
#include <QStringList>

#include "../model/FileDocument.h"

class QTextBrowser;
class QLabel;
class QToolBar;

namespace LocalMind {
namespace UI {

class PreviewPanel : public QWidget {
    Q_OBJECT
public:
    explicit PreviewPanel(QWidget* parent = nullptr);

    void showDocument(const Model::FileDocument& doc,
                      const QStringList& keywords = QStringList());
    void clear();
    void highlightNext();
    void highlightPrevious();

private slots:
    void onNextHighlight();
    void onPreviousHighlight();

private:
    void setupUI();
    void applyHighlight(const QStringList& keywords);

    QTextBrowser* m_textBrowser = nullptr;
    QLabel* m_fileInfoLabel = nullptr;
    QToolBar* m_navToolBar = nullptr;
    QLabel* m_navLabel = nullptr;

    QStringList m_keywords;
    int m_currentHighlightIndex = 0;
    int m_totalHighlights = 0;
};

} // namespace UI
} // namespace LocalMind

#endif // LOCALMIND_UI_PREVIEW_PANEL_H
