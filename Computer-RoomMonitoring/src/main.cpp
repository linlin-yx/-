#include "main/maindashboardwidget.h"
#include <QApplication>
#include "src/db/singledb.h"
#include "src/controller/settingscontroller.h"
#include "src/ui/settingsdialog.h"
#include "src/ui/welcome/welcomewidget.h"
#include "src/ui/auth/loginwidget.h"
#include "sqlite3.h"
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    // 1. 打开 SQLite 数据库（全局唯一 SingleDB）
    SingleDB *db = SingleDB::getInstance();
    if (!db->open("CRsystem.db")) {          // 路径封
        qCritical() << "[Main] open db failed";
        return -1;                             // 打不开直接退出
    }


    // 1. 先显示欢迎界面（WelcomeWidget）
    WelcomeWidget welcome;
    welcome.show();

    // 2. 欢迎动画结束后，执行 ini 检查 + 设置界面
    QObject::connect(&welcome, &WelcomeWidget::animationFinished,
                         [&welcome]() {
        welcome.close();
        // 通过 SettingsController 管理配置（封装 ConfigManager）
        SettingsController &controller = SettingsController::instance();

        // 尝试加载 ini
        SettingsEntity settings = controller.loadSettings();

        qDebug() << "Config loaded:" << controller.isConfigLoaded()
                 << ", configured:" << controller.isConfigured();

        // 如果是第一次运行 / 配置未加载 / 配置不完整 → 弹出设置界面
        if (!controller.isConfigLoaded() || !controller.isConfigured() ||controller.isFirstRun()) {
            SettingsDialog dlg;
            dlg.setSettings(settings);// 用当前配置填充到 UI
            // 用户点击「确定」后，请求保存配置
            QObject::connect(&dlg, &SettingsDialog::saveRequested,
                             &controller, &SettingsController::handleSaveRequested);
            // 保存失败 → 弹出错误提示
            QObject::connect(&controller, &SettingsController::settingsSaveFailed,
                             &dlg, [&dlg](const QString &msg){
                dlg.showErrorMessage(msg);
            });
             // 保存成功 → 关闭设置对话框
            QObject::connect(&controller, &SettingsController::settingsSaved,
                             &dlg, [&dlg](){
                dlg.accept();
            });
            // 用户取消配置，直接退出程序，不进入主界面
            if (dlg.exec() != QDialog::Accepted) {
                return 0;
            }

            qDebug() << "Config after dialog - configured:" << controller.isConfigured();
        }
        //配置有效 → 创建并显示主监控界面
         MainDashboardWidget *main = new MainDashboardWidget();
         main->show();
    });

    return a.exec();
}
