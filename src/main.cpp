#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QMessageBox>

#include "ui/MainWindow.h"
#include "core/AppController.h"
#include "model/SearchResult.h"
#include "utils/Logger.h"
#include "utils/ConfigManager.h"

using namespace LocalMind;

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // 注册跨线程信号所需的元类型
    qRegisterMetaType<QList<Model::SearchResult>>("QList<LocalMind::Model::SearchResult>");

    // 应用信息
    QApplication::setApplicationName("LocalMind");
    QApplication::setApplicationVersion("1.0.0");
    QApplication::setOrganizationName("LocalMind");
    QApplication::setOrganizationDomain("localmind.app");

    // 设置默认字体
    QFont font("Microsoft YaHei", 9);
    QApplication::setFont(font);

    // 初始化应用控制器
    auto& controller = Core::AppController::instance();

    if (!controller.initialize()) {
        QMessageBox::critical(nullptr, "启动失败",
            "LocalMind 初始化失败，请检查日志文件获取详细信息。");
        return 1;
    }

    // 创建并显示主窗口
    UI::MainWindow mainWindow;
    mainWindow.setAppController(&controller);
    controller.setMainWindow(&mainWindow);

    mainWindow.show();

    LOG_INFO("LocalMind application started successfully");

    int result = app.exec();

    // 关闭
    controller.shutdown();

    return result;
}
