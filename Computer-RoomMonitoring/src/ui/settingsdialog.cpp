#include "ui/settingsdialog.h"


SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent)
{
    initUi();
    initConnections();
    applyStyle();

    reloadSerialPorts();
        reloadCameras();

    setWindowTitle(tr("系统设置"));
    resize(620, 400);
}

void SettingsDialog::applyStyle()
{
    QFile f(":/qss/settingsdialog.qss");
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString qss = QString::fromUtf8(f.readAll());
        this->setStyleSheet(qss);
    }
}


void SettingsDialog::initUi()
{
    // ==== 视频存储路径 ====
    QLabel *storageLabel = new QLabel(tr("视频存储路径："), this);
    m_storagePathEdit = new QLineEdit(this);
    m_browseBtn = new QPushButton(tr("浏览..."), this);

    QHBoxLayout *storageLayout = new QHBoxLayout;
    storageLayout->addWidget(storageLabel);
    storageLayout->addWidget(m_storagePathEdit);
    storageLayout->addWidget(m_browseBtn);

    // ==== 视频采集间隔 ====
    QLabel *intervalLabel = new QLabel(tr("视频采集间隔："), this);
    m_intervalCombo = new QComboBox(this);
    m_intervalCombo->addItem(tr("30 秒"), 30);
    m_intervalCombo->addItem(tr("60 秒"), 60);
    m_intervalCombo->addItem(tr("120 秒"), 120);

    QHBoxLayout *intervalLayout = new QHBoxLayout;
    intervalLayout->addWidget(intervalLabel);
    intervalLayout->addWidget(m_intervalCombo);
    intervalLayout->addStretch();

    // ==== 摄像头选择（多选） ====
    QLabel *cameraLabel = new QLabel(tr("摄像头选择（可多选）："), this);
    m_cameraListWidget = new QListWidget(this);
    m_cameraListWidget->setSelectionMode(QAbstractItemView::NoSelection);
    m_cameraListWidget->setMinimumHeight(80);

    QHBoxLayout *cameraLayout = new QHBoxLayout;
    cameraLayout->addWidget(cameraLabel);
    cameraLayout->addWidget(m_cameraListWidget);
    cameraLayout->addStretch();

    // ==== 温度阈值 ====
    QLabel *tempLabel1 = new QLabel(tr("温度 一般阈值："), this);
    m_tempLevel1Edit = new QLineEdit(this);
    QLabel *tempLabel2 = new QLabel(tr("温度 严重阈值："), this);
    m_tempLevel2Edit = new QLineEdit(this);

    QHBoxLayout *tempLayout = new QHBoxLayout;
    tempLayout->addWidget(tempLabel1);
    tempLayout->addWidget(m_tempLevel1Edit);
    tempLayout->addWidget(tempLabel2);
    tempLayout->addWidget(m_tempLevel2Edit);

    // ==== 湿度阈值 ====
    QLabel *humLabel1 = new QLabel(tr("湿度 一般阈值："), this);
    m_humidityLevel1Edit = new QLineEdit(this);
    QLabel *humLabel2 = new QLabel(tr("湿度 严重阈值："), this);
    m_humidityLevel2Edit = new QLineEdit(this);

    QHBoxLayout *humLayout = new QHBoxLayout;
    humLayout->addWidget(humLabel1);
    humLayout->addWidget(m_humidityLevel1Edit);
    humLayout->addWidget(humLabel2);
    humLayout->addWidget(m_humidityLevel2Edit);

    // ==== 光照阈值 ====
    QLabel *lightLabel1 = new QLabel(tr("光照 一般阈值："), this);
    m_lightLevel1Edit = new QLineEdit(this);
    QLabel *lightLabel2 = new QLabel(tr("光照 严重阈值："), this);
    m_lightLevel2Edit = new QLineEdit(this);

    QHBoxLayout *lightLayout = new QHBoxLayout;
    lightLayout->addWidget(lightLabel1);
    lightLayout->addWidget(m_lightLevel1Edit);
    lightLayout->addWidget(lightLabel2);
    lightLayout->addWidget(m_lightLevel2Edit);

    // ==== 传感器配置（串口） ====
    QLabel *sensorSourceLabel = new QLabel(tr("传感器数据来源："), this);
    m_useSerialPortCheck = new QCheckBox(tr("使用串口采集"), this);

    QLabel *serialPortLabel = new QLabel(tr("串口号："), this);
    m_serialPortCombo = new QComboBox(this);

    QLabel *sensorIntervalLabel = new QLabel(tr("传感器采集间隔(秒)："), this);
    m_sensorIntervalEdit = new QLineEdit(this);

    QHBoxLayout *sensorLayout1 = new QHBoxLayout;
    sensorLayout1->addWidget(sensorSourceLabel);
    sensorLayout1->addWidget(m_useSerialPortCheck);
    sensorLayout1->addStretch();

    QHBoxLayout *sensorLayout2 = new QHBoxLayout;
    sensorLayout2->addWidget(serialPortLabel);
    sensorLayout2->addWidget(m_serialPortCombo);
    sensorLayout2->addWidget(sensorIntervalLabel);
    sensorLayout2->addWidget(m_sensorIntervalEdit);

    // ==== 按钮 ====
    m_okButton = new QPushButton(tr("确定"), this);
    m_cancelButton = new QPushButton(tr("取消"), this);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_okButton);
    buttonLayout->addWidget(m_cancelButton);

    // ==== 总布局 ====
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(storageLayout);
    mainLayout->addLayout(intervalLayout);
    mainLayout->addLayout(cameraLayout);
    mainLayout->addLayout(tempLayout);
    mainLayout->addLayout(humLayout);
    mainLayout->addLayout(lightLayout);
    mainLayout->addLayout(sensorLayout1);
    mainLayout->addLayout(sensorLayout2);
    mainLayout->addStretch();
    mainLayout->addLayout(buttonLayout);

    setLayout(mainLayout);
}

void SettingsDialog::initConnections()
{
    connect(m_browseBtn, &QPushButton::clicked,
            this, &SettingsDialog::onBrowsePathClicked);
    connect(m_okButton, &QPushButton::clicked,
            this, &SettingsDialog::onOkClicked);
    connect(m_cancelButton, &QPushButton::clicked,
            this, &SettingsDialog::onCancelClicked);
}

void SettingsDialog::setSettings(const SettingsEntity &s)
{
    m_storagePathEdit->setText(s.videoStoragePath);

    int idx = m_intervalCombo->findData(s.captureIntervalSec);
    if (idx < 0) idx = 0;
    m_intervalCombo->setCurrentIndex(idx);

    // 根据 selectedCameraIndexes 勾选摄像头
    QSet<int> selected;
    for (int camIdx : s.selectedCameraIndexes) {
        selected.insert(camIdx);
    }

    for (int row = 0; row < m_cameraListWidget->count(); ++row) {
        QListWidgetItem *item = m_cameraListWidget->item(row);
        int camIdx = item->data(Qt::UserRole).toInt();
        if (selected.contains(camIdx)) {
            item->setCheckState(Qt::Checked);
        } else {
            item->setCheckState(Qt::Unchecked);
        }
    }

    m_tempLevel1Edit->setText(QString::number(s.tempLevel1));
    m_tempLevel2Edit->setText(QString::number(s.tempLevel2));
    m_humidityLevel1Edit->setText(QString::number(s.humidityLevel1));
    m_humidityLevel2Edit->setText(QString::number(s.humidityLevel2));
    m_lightLevel1Edit->setText(QString::number(s.lightLevel1));
    m_lightLevel2Edit->setText(QString::number(s.lightLevel2));

    m_useSerialPortCheck->setChecked(s.useSerialPort);
    idx = m_serialPortCombo->findData(s.serialPortName);
    if (idx < 0 && m_serialPortCombo->count() > 0) {
        idx = 0;
    }
    if (idx >= 0)
        m_serialPortCombo->setCurrentIndex(idx);

    m_sensorIntervalEdit->setText(QString::number(s.sensorIntervalSec));
}


void SettingsDialog::showErrorMessage(const QString &message)
{
    QMessageBox::warning(this, tr("提示"), message);
}

void SettingsDialog::onBrowsePathClicked()
{
    QString dir = QFileDialog::getExistingDirectory(
                this,
                tr("选择视频存储目录"),
                m_storagePathEdit->text());
    if (!dir.isEmpty()) {
        m_storagePathEdit->setText(dir);
    }
}

void SettingsDialog::onOkClicked()
{
    SettingsEntity settings;
    settings.videoStoragePath   = m_storagePathEdit->text();
    settings.captureIntervalSec = m_intervalCombo->currentData().toInt();
    // 收集勾选的摄像头索引
    settings.selectedCameraIndexes.clear();
    for (int i = 0; i < m_cameraListWidget->count(); ++i) {
        QListWidgetItem *item = m_cameraListWidget->item(i);
        if (item->checkState() == Qt::Checked) {
            int camIdx = item->data(Qt::UserRole).toInt();
            settings.selectedCameraIndexes.push_back(camIdx);
        }
    }

    // 兼容 mainCameraIndex：取第一个勾选的摄像头
    settings.mainCameraIndex = settings.selectedCameraIndexes.isEmpty()
            ? -1
            : settings.selectedCameraIndexes.first();
    settings.tempLevel1         = m_tempLevel1Edit->text().toInt();
    settings.tempLevel2         = m_tempLevel2Edit->text().toInt();
    settings.humidityLevel1     = m_humidityLevel1Edit->text().toInt();
    settings.humidityLevel2     = m_humidityLevel2Edit->text().toInt();
    settings.lightLevel1        = m_lightLevel1Edit->text().toInt();
    settings.lightLevel2        = m_lightLevel2Edit->text().toInt();

    settings.useSerialPort      = m_useSerialPortCheck->isChecked();
    settings.serialPortName     = m_serialPortCombo->currentData().toString();
    settings.sensorIntervalSec  = m_sensorIntervalEdit->text().toInt();

    emit saveRequested(settings);
}

void SettingsDialog::onCancelClicked()
{
    reject();
}


void SettingsDialog::reloadSerialPorts()
{
    m_serialPortCombo->clear();
    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : ports) {
        // 显示名：设备名 + 描述
        QString text = info.portName();
        if (!info.description().isEmpty()) {
            text += " - " + info.description();
        }
        m_serialPortCombo->addItem(text, info.portName());
    }
}

void SettingsDialog::reloadCameras()
{
    m_cameraListWidget->clear();
    const auto cameras = QCameraInfo::availableCameras();
    int index = 0;
    for (const QCameraInfo &cameraInfo : cameras) {
        QString text = cameraInfo.description();
        if (text.isEmpty())
            text = QStringLiteral("摄像头 %1").arg(index);

        QListWidgetItem *item = new QListWidgetItem(text, m_cameraListWidget);
        item->setData(Qt::UserRole, index);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);

        ++index;
    }
}

