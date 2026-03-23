#include "view/mainwindow.h"
#include "view/splashwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 创建并显示启动窗口
    SplashWindow splash;
    splash.show();

    // 创建主窗口，但不立即显示
    MainWindow mainWindow;

    // 连接启动窗口的finished信号，启动窗口关闭后显示主窗口
    QObject::connect(&splash, &SplashWindow::finished, [&]() {
        mainWindow.show();
    });

    return a.exec();
}
