#ifndef LOCALMIND_UI_FILE_TREE_PANEL_H
#define LOCALMIND_UI_FILE_TREE_PANEL_H

#include <QWidget>
#include <QString>
#include <QMap>

#include "../model/KnowledgeDirectory.h"

class QTreeView;
class QToolBar;
class QStandardItemModel;
class QStandardItem;
class QPushButton;

namespace LocalMind {
namespace UI {

class FileTreePanel : public QWidget {
    Q_OBJECT
public:
    explicit FileTreePanel(QWidget* parent = nullptr);

    void addDirectory(const Model::KnowledgeDirectory& dir);
    void removeDirectory(const QString& dirPath);
    void refreshTree();

signals:
    void addDirectoryRequested();
    void removeDirectoryRequested(const QString& path);
    void fileSelected(const QString& filePath);

private slots:
    void onAddClicked();
    void onRemoveClicked();
    void onFileDoubleClicked(const QModelIndex& index);
    void onRefresh();

private:
    void setupUI();
    void populateDirectory(QStandardItem* parentItem,
                           const QString& dirPath,
                           int currentDepth,
                           int maxDepth);

    QTreeView* m_treeView = nullptr;
    QToolBar* m_toolBar = nullptr;
    QPushButton* m_addBtn = nullptr;
    QPushButton* m_removeBtn = nullptr;
    QPushButton* m_refreshBtn = nullptr;
    QStandardItemModel* m_treeModel = nullptr;
    QMap<QString, QStandardItem*> m_dirItems;
};

} // namespace UI
} // namespace LocalMind

#endif // LOCALMIND_UI_FILE_TREE_PANEL_H
