#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <cstdint>

namespace Ui {
class MainWindow;
}

class SettingsWindow;
class VideoRecordWindow;
class FeatureRecordWindow;
class DriveModelWindow;
class ReverseModelWindow;
class AerialModelWindow;
class ReadThread;
class ProtocolDecoder;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onNavItemChanged(int currentRow);
    void onExitButtonClicked();
    void onSettingsSaveClicked();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void setupConnections();
    void initPages();
    void initTcpThreads();
    void cleanup();
    void updateUserLabel(const QString& phoneNumber);

    Ui::MainWindow *ui;
    SettingsWindow *settingsWindow;
    VideoRecordWindow *videoRecordWindow;
    FeatureRecordWindow *featureRecordWindow;
    DriveModelWindow *driveModelWindow;
    ReverseModelWindow *reverseModelWindow;
    AerialModelWindow *aerialModelWindow;
    int32_t currentUserId;  // 当前登录用户 ID
};

#endif // MAINWINDOW_H
