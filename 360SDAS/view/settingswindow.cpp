#include "settingswindow.h"
#include "ui_settingswindow.h"
#include <QIntValidator>
#include <QSettings>
#include <QFileInfo>
#include <QCoreApplication>
#include <QDebug>
#include "media/videostoragemanager.h"

SettingsWindow::SettingsWindow(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::SettingsWindow)
{
    ui->setupUi(this);

    // 为 IP 输入框设置验证器（只允许输入 0-255 的数字）
    QIntValidator *ipValidator = new QIntValidator(0, 255, this);
    ui->ipLineEdit_1->setValidator(ipValidator);
    ui->ipLineEdit_2->setValidator(ipValidator);
    ui->ipLineEdit_3->setValidator(ipValidator);
    ui->ipLineEdit_4->setValidator(ipValidator);

    // 为端口输入框设置验证器（只允许输入 0-65535 的数字）
    QIntValidator *portValidator = new QIntValidator(0, 65535, this);
    ui->portLineEdit->setValidator(portValidator);

    // 为存储大小输入框设置验证器（只允许输入 0-9999 的数字）
    QIntValidator *storageValidator = new QIntValidator(0, 9999, this);
    ui->storageLineEdit->setValidator(storageValidator);

    // 设置最大输入长度
    ui->ipLineEdit_1->setMaxLength(3);
    ui->ipLineEdit_2->setMaxLength(3);
    ui->ipLineEdit_3->setMaxLength(3);
    ui->ipLineEdit_4->setMaxLength(3);
    ui->portLineEdit->setMaxLength(5);
    ui->storageLineEdit->setMaxLength(4);

    // 从配置文件加载设置
    loadSettingsFromFile();

    // 连接信号槽
    setupConnections();
}

QString SettingsWindow::getServerIP() const
{
    QString ipPart1 = ui->ipLineEdit_1->text().trimmed();
    QString ipPart2 = ui->ipLineEdit_2->text().trimmed();
    QString ipPart3 = ui->ipLineEdit_3->text().trimmed();
    QString ipPart4 = ui->ipLineEdit_4->text().trimmed();
    return ipPart1 + "." + ipPart2 + "." + ipPart3 + "." + ipPart4;
}

int SettingsWindow::getServerPort() const
{
    return ui->portLineEdit->text().trimmed().toInt();
}

int SettingsWindow::getStorageSize() const
{
    return ui->storageLineEdit->text().trimmed().toInt();
}

bool SettingsWindow::isAutoDeleteEnabled() const
{
    return ui->autoDeleteCheckBox->isChecked();
}

SettingsWindow::~SettingsWindow()
{
    delete ui;
}

void SettingsWindow::setupConnections()
{
    // 连接保存按钮信号
    connect(ui->saveButton, &QPushButton::clicked, this, &SettingsWindow::saveButtonClicked);
}

void SettingsWindow::saveSettingsToFile()
{
    // 获取程序目录下的 config/setting.conf
    QString configPath = QCoreApplication::applicationDirPath() + "/config/setting.conf";

    QSettings settings(configPath, QSettings::IniFormat);

    // 保存服务器 IP（四个部分分开保存）
    settings.setValue("Server/IP_Part1", ui->ipLineEdit_1->text());
    settings.setValue("Server/IP_Part2", ui->ipLineEdit_2->text());
    settings.setValue("Server/IP_Part3", ui->ipLineEdit_3->text());
    settings.setValue("Server/IP_Part4", ui->ipLineEdit_4->text());

    // 保存完整 IP（用于显示）
    settings.setValue("Server/IP", getServerIP());

    // 保存服务器端口
    settings.setValue("Server/Port", ui->portLineEdit->text());

    // 保存存储大小
    settings.setValue("Storage/Size", ui->storageLineEdit->text());

    // 保存是否自动删除
    settings.setValue("Storage/AutoDelete", ui->autoDeleteCheckBox->isChecked());

    settings.sync();  // 确保存入磁盘

    // 更新视频存储管理器配置
    int storageSizeGB = getStorageSize();
    if (storageSizeGB > 0) {
        VideoStorageManager::getInstance()->setMaxStorageSize(storageSizeGB);
    }
    VideoStorageManager::getInstance()->setAutoDeleteEnabled(ui->autoDeleteCheckBox->isChecked());

    qDebug() << "[系统界面][设置窗口][信息] 系统设置已保存到:" << configPath;
}

void SettingsWindow::loadSettingsFromFile()
{
    // 获取程序目录下的 config/setting.conf
    QString configPath = QCoreApplication::applicationDirPath() + "/config/setting.conf";

    QFileInfo fileInfo(configPath);
    if (!fileInfo.exists() || fileInfo.size() == 0) {
    qDebug() << "[系统界面][设置窗口][信息] 配置文件不存在或为空，使用默认设置";
        return;
    }

    QSettings settings(configPath, QSettings::IniFormat);

    // 加载服务器 IP（使用容器管理，检查是否为空且是否合法：0-255）
    struct IPConfig {
        QString key;
        QLineEdit* lineEdit;
    };

    QList<IPConfig> ipConfigs = {
        {"Server/IP_Part1", ui->ipLineEdit_1},
        {"Server/IP_Part2", ui->ipLineEdit_2},
        {"Server/IP_Part3", ui->ipLineEdit_3},
        {"Server/IP_Part4", ui->ipLineEdit_4}
    };

    for (const auto& config : ipConfigs) {
        QString ipPart = settings.value(config.key).toString();
        if (!ipPart.isEmpty()) {
            bool ok;
            int value = ipPart.toInt(&ok);
            if (ok && value >= 0 && value <= 255) {
                config.lineEdit->setText(ipPart);
            }
        }
    }

    // 加载服务器端口（检查是否为空且是否合法：0-65535）
    QString port = settings.value("Server/Port").toString();
    if (!port.isEmpty()) {
        bool ok;
        int value = port.toInt(&ok);
        if (ok && value >= 0 && value <= 65535) {
            ui->portLineEdit->setText(port);
        }
    }

    // 加载存储大小（检查是否为空且是否合法：0-9999）
    QString storageSize = settings.value("Storage/Size").toString();
    if (!storageSize.isEmpty()) {
        bool ok;
        int value = storageSize.toInt(&ok);
        if (ok && value >= 0 && value <= 9999) {
            ui->storageLineEdit->setText(storageSize);
        }
    }

    // 加载是否自动删除（总是加载，因为只有 true/false 两种值）
    bool autoDelete = settings.value("Storage/AutoDelete", true).toBool();
    ui->autoDeleteCheckBox->setChecked(autoDelete);

    // 配置视频存储管理器
    int storageSizeGB = getStorageSize();
    if (storageSizeGB > 0) {
        VideoStorageManager::getInstance()->setMaxStorageSize(storageSizeGB);
    }
    VideoStorageManager::getInstance()->setAutoDeleteEnabled(autoDelete);
    qDebug() << "[系统界面][设置窗口][信息] 视频存储管理器已配置，最大容量:" << storageSizeGB << "GB，自动清理:"
             << (autoDelete ? "开启" : "关闭");

    // 刷新存储统计，防止手动删除文件导致的误差
    VideoStorageManager::getInstance()->refreshStorageTally();

    qDebug() << "[系统界面][设置窗口][信息] 系统设置已加载，配置文件路径:" << configPath;
}

void SettingsWindow::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);

    QPainter painter(this);
    QPixmap bg(":/Picture/系统设置_背景图.jpg");

    if (!bg.isNull()) {
        // 拉伸填充整个窗口
        painter.drawPixmap(this->rect(), bg);
    }
}
