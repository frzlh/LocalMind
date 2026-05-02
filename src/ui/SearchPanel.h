#ifndef LOCALMIND_UI_SEARCH_PANEL_H
#define LOCALMIND_UI_SEARCH_PANEL_H

#include <QWidget>
#include <QString>
#include <QStringList>
#include <QList>

#include "../model/SearchResult.h"

class QLineEdit;
class QPushButton;
class QComboBox;
class QListWidget;
class QStandardItemModel;
class QLabel;

namespace LocalMind {
namespace UI {

class SearchPanel : public QWidget {
    Q_OBJECT
public:
    explicit SearchPanel(QWidget* parent = nullptr);

    QString currentKeyword() const;
    void setSearchResults(const QList<Model::SearchResult>& results);
    void clearResults();
    void setFocus();
    void loadSearchHistory(const QStringList& recentKeywords);

    // 暴露给 MainWindow 直接操作结果列表
    QListWidget* resultsListWidget() const { return m_resultsList; }
    void updateResultCountPublic(int count);

signals:
    void searchRequested(const QString& keyword);
    void resultClicked(int docId);
    void clearRequested();

private slots:
    void onSearchInputReturnPressed();
    void onSearchButtonClicked();
    void onClearButtonClicked();
    void onResultDoubleClicked(const QModelIndex& index);
    void onHistorySelected(const QString& keyword);

private:
    void setupUI();
    void updateResultCount(int count);

    QLineEdit* m_searchInput = nullptr;
    QPushButton* m_searchBtn = nullptr;
    QPushButton* m_clearBtn = nullptr;
    QComboBox* m_historyCombo = nullptr;
    QListWidget* m_resultsList = nullptr;
    QLabel* m_resultCountLabel = nullptr;

    QList<Model::SearchResult> m_results;
};

} // namespace UI
} // namespace LocalMind

#endif // LOCALMIND_UI_SEARCH_PANEL_H
