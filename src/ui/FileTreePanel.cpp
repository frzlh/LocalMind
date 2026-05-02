#include "FileTreePanel.h"
#include "../utils/FileUtil.h"
#include "../utils/Logger.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTreeView>
#include <QToolBar>
#include <QPushButton>
#include <QStandardItemModel>
#include <QLabel>
#include <QHeaderView>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

namespace LocalMind {
namespace UI {

FileTreePanel::FileTreePanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
}

void FileTreePanel::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(2);

    // 工具栏
    auto* toolLayout = new QHBoxLayout();
    auto* titleLabel = new QLabel("知识库", this);
    titleLabel->setStyleSheet("font-weight:bold; font-size:13px;");

    m_addBtn = new QPushButton("+", this);
    m_addBtn->setFixedSize(28, 28);
    m_addBtn->setToolTip("添加知识目录");

    m_removeBtn = new QPushButton("-", this);
    m_removeBtn->setFixedSize(28, 28);
    m_removeBtn->setToolTip("移除选中目录");

    m_refreshBtn = new QPushButton("↻", this);
    m_refreshBtn->setFixedSize(28, 28);
    m_refreshBtn->setToolTip("刷新");

    toolLayout->addWidget(titleLabel);
    toolLayout->addStretch();
    toolLayout->addWidget(m_addBtn);
    toolLayout->addWidget(m_removeBtn);
    toolLayout->addWidget(m_refreshBtn);
    mainLayout->addLayout(toolLayout);

    // 文件树模型（支持多目录根节点）
    m_treeModel = new QStandardItemModel(this);
    m_treeModel->setHorizontalHeaderLabels({"名称"});

    m_treeView = new QTreeView(this);
    m_treeView->setModel(m_treeModel);
    m_treeView->setHeaderHidden(true);
    m_treeView->setAnimated(true);
    m_treeView->setIndentation(20);
    m_treeView->setExpandsOnDoubleClick(false);

    mainLayout->addWidget(m_treeView, 1);

    // 信号连接
    connect(m_addBtn, &QPushButton::clicked, this, &FileTreePanel::onAddClicked);
    connect(m_removeBtn, &QPushButton::clicked, this, &FileTreePanel::onRemoveClicked);
    connect(m_refreshBtn, &QPushButton::clicked, this, &FileTreePanel::onRefresh);
    connect(m_treeView, &QTreeView::doubleClicked, this, &FileTreePanel::onFileDoubleClicked);
}

void FileTreePanel::addDirectory(const Model::KnowledgeDirectory& dir) {
    if (m_dirItems.contains(dir.dirPath)) return;

    QString displayPath = Utils::FileUtil::toNativeSeparators(dir.dirPath);
    QDir qdir(dir.dirPath);
    if (!qdir.exists()) {
        LOG_WARN(QStringLiteral("FileTreePanel: directory does not exist '%1'").arg(displayPath));
        return;
    }

    // 创建目录根节点
    auto* dirItem = new QStandardItem(qdir.dirName());
    dirItem->setData(dir.dirPath, Qt::UserRole);        // 完整路径
    dirItem->setData(true, Qt::UserRole + 1);           // 标记为目录节点
    dirItem->setIcon(style()->standardIcon(QStyle::SP_DirOpenIcon));
    dirItem->setEditable(false);

    // 递归填充子文件和子目录（最多2层深度，避免卡顿）
    populateDirectory(dirItem, dir.dirPath, 0, 2);

    m_treeModel->appendRow(dirItem);
    m_dirItems[dir.dirPath] = dirItem;

    // 展开根节点
    m_treeView->expand(m_treeModel->indexFromItem(dirItem));

    LOG_INFO(QStringLiteral("FileTreePanel: added directory '%1'").arg(displayPath));
}

void FileTreePanel::removeDirectory(const QString& dirPath) {
    auto it = m_dirItems.find(dirPath);
    if (it != m_dirItems.end()) {
        int row = m_treeModel->indexFromItem(it.value()).row();
        m_treeModel->removeRow(row);
        m_dirItems.erase(it);
    }
    LOG_INFO(QStringLiteral("FileTreePanel: removed directory '%1'").arg(dirPath));
}

void FileTreePanel::refreshTree() {
    // 记录所有已注册目录路径
    QStringList dirs = m_dirItems.keys();

    // 清空模型
    m_treeModel->clear();
    m_dirItems.clear();

    // 重新加载所有目录
    for (const auto& dirPath : dirs) {
        Model::KnowledgeDirectory dir;
        dir.dirPath = dirPath;
        dir.dirName = QDir(dirPath).dirName();
        addDirectory(dir);
    }
}

void FileTreePanel::populateDirectory(QStandardItem* parentItem,
                                       const QString& dirPath,
                                       int currentDepth,
                                       int maxDepth) {
    QDir dir(dirPath);
    if (!dir.exists()) return;

    // 安全限制：单目录下最多显示 200 个条目，防止大目录卡顿
    QFileInfoList entries = dir.entryInfoList(
        QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);

    if (entries.size() > 200) {
        entries = entries.mid(0, 200);
        // 添加一个提示项
        auto* hintItem = new QStandardItem(QStringLiteral("... 仅显示前 200 项"));
        hintItem->setEnabled(false);
        hintItem->setEditable(false);
        parentItem->appendRow(hintItem);
    }

    for (const auto& entry : entries) {
        if (entry.isDir()) {
            auto* subDirItem = new QStandardItem(entry.fileName());
            subDirItem->setData(entry.absoluteFilePath(), Qt::UserRole);
            subDirItem->setData(true, Qt::UserRole + 1);
            subDirItem->setIcon(style()->standardIcon(QStyle::SP_DirIcon));
            subDirItem->setEditable(false);

            // 递归填充（限制深度）
            if (currentDepth < maxDepth) {
                populateDirectory(subDirItem, entry.absoluteFilePath(), currentDepth + 1, maxDepth);
            }

            parentItem->appendRow(subDirItem);
        } else {
            // 文件节点
            auto* fileItem = new QStandardItem(entry.fileName());
            fileItem->setData(entry.absoluteFilePath(), Qt::UserRole);
            fileItem->setData(false, Qt::UserRole + 1);
            fileItem->setIcon(style()->standardIcon(QStyle::SP_FileIcon));
            fileItem->setEditable(false);
            parentItem->appendRow(fileItem);
        }
    }
}

void FileTreePanel::onAddClicked() {
    emit addDirectoryRequested();
}

void FileTreePanel::onRemoveClicked() {
    auto indexes = m_treeView->selectionModel()->selectedIndexes();
    if (indexes.isEmpty()) {
        return;
    }

    // 获取选中项的路径
    QModelIndex idx = indexes.first();
    QString path = idx.data(Qt::UserRole).toString();

    // 只有根目录节点（isDir + 在 m_dirItems 中）才能移除
    if (m_dirItems.contains(path)) {
        emit removeDirectoryRequested(path);
    }
}

void FileTreePanel::onFileDoubleClicked(const QModelIndex& index) {
    QString path = index.data(Qt::UserRole).toString();
    if (path.isEmpty()) return;

    bool isDir = index.data(Qt::UserRole + 1).toBool();
    if (!isDir) {
        emit fileSelected(path);
    }
}

void FileTreePanel::onRefresh() {
    refreshTree();
}

} // namespace UI
} // namespace LocalMind
