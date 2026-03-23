#ifndef SETTINGSWINDOW_H
#define SETTINGSWINDOW_H

#include <QWidget>
#include <QPaintEvent>
#include <QPainter>

namespace Ui {
class SettingsWindow;
}

class SettingsWindow : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsWindow(QWidget *parent = nullptr);
    ~SettingsWindow();

    QString getServerIP() const;
    int getServerPort() const;
    int getStorageSize() const;
    bool isAutoDeleteEnabled() const;
    void saveSettingsToFile();

signals:
    void saveButtonClicked();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void setupConnections();
    void loadSettingsFromFile();

    Ui::SettingsWindow *ui;
};

#endif // SETTINGSWINDOW_H
