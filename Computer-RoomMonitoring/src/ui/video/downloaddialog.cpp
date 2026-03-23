#include "downloaddialog.h"

DownloadDialog::DownloadDialog(QWidget *parent)
    : QDialog(parent)
    , pathEdit(new QLineEdit(this))
    , nameEdit(new QLineEdit(this))
    , previewLbl(new QLabel(this))
    , m_typeCombo(new QComboBox(this))
{
    setWindowTitle(QStringLiteral("下载配置"));
    resize(620, 220);

    initUi();
    initStyle();

    // 默认路径：桌面（找不到就当前目录）
    QString defaultDir = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    if (defaultDir.isEmpty())
        defaultDir = QDir::currentPath();

    pathEdit->setText(QDir::toNativeSeparators(defaultDir));

    // 默认文件名：video_yyyyMMdd_hhmmss
    QString defaultName = QString("video_%1")
            .arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
    nameEdit->setText(defaultName);

    // 信号连接：实时更新预览
    connect(pathEdit, &QLineEdit::textChanged,
            this, &DownloadDialog::updateFullFilePath);
    connect(nameEdit, &QLineEdit::textChanged,
            this, &DownloadDialog::updateFullFilePath);

    // 初始预览
    updateFullFilePath();
}

void DownloadDialog::initUi()
{
    // ===== 左侧：路径 + 文件名 =====
    auto *leftLayout = new QVBoxLayout();
    leftLayout->setSpacing(12);

    // 路径
    auto *pathLayout = new QHBoxLayout();
    auto *pathLabel = new QLabel(QStringLiteral("导出文件夹:"));
    auto *browseBtn = new QPushButton(QStringLiteral("浏览..."));
    connect(browseBtn, &QPushButton::clicked,
            this, &DownloadDialog::selectFolder);

    pathEdit->setMinimumWidth(360);
    pathEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    pathLayout->addWidget(pathLabel);
    pathLayout->addWidget(pathEdit);
    pathLayout->addWidget(browseBtn);

    leftLayout->addLayout(pathLayout);

    // 文件命名
    auto *nameLayout = new QHBoxLayout();
    auto *nameLabel  = new QLabel(QStringLiteral("文件命名:"));
    nameEdit->setMinimumWidth(260);
    nameEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    nameLayout->addWidget(nameLabel);
    nameLayout->addWidget(nameEdit);

    leftLayout->addLayout(nameLayout);
    leftLayout->addSpacing(8);

    // 导出格式下拉框
    auto *typeLayout = new QHBoxLayout();
    auto *typeLabel  = new QLabel(QStringLiteral("导出格式:"));

    m_typeCombo->addItems(QStringList()
                          << QStringLiteral("mp4")
                          << QStringLiteral("flv")
                          << QStringLiteral("mkv"));
    m_typeCombo->setMinimumWidth(120);
    m_typeCombo->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    typeLayout->addWidget(typeLabel);
    typeLayout->addWidget(m_typeCombo);
    typeLayout->addStretch();

    leftLayout->addLayout(typeLayout);
    leftLayout->addSpacing(8);

    // 保存路径预览
    auto *previewTitle = new QLabel(QStringLiteral("保存路径预览:"));
    previewLbl->setTextInteractionFlags(Qt::TextSelectableByMouse);
    previewLbl->setWordWrap(true);

    leftLayout->addWidget(previewTitle);
    leftLayout->addWidget(previewLbl);
    leftLayout->addStretch();

    // ===== 右侧：按钮区 =====
    auto *rightLayout = new QVBoxLayout();
    rightLayout->setSpacing(14);

    rightLayout->addStretch();

    auto *btnLayout = new QHBoxLayout();
    auto *cancelBtn = new QPushButton(QStringLiteral("取消"));
    auto *okBtn     = new QPushButton(QStringLiteral("确定"));

    connect(cancelBtn, &QPushButton::clicked,
            this, &QDialog::reject);
    connect(okBtn, &QPushButton::clicked,
            this, &DownloadDialog::onOkClicked);
    connect(m_typeCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &DownloadDialog::updateFullFilePath);

    btnLayout->addStretch();
    btnLayout->addWidget(cancelBtn);
    btnLayout->addWidget(okBtn);
    btnLayout->addStretch();

    rightLayout->addLayout(btnLayout);

    // ===== 整体布局 =====
    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setSpacing(32);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->addLayout(leftLayout, 4);
    mainLayout->addLayout(rightLayout, 1);

    setLayout(mainLayout);
}

void DownloadDialog::initStyle()
{
    QFile f(":/qss/download.qss");
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString qss = QString::fromUtf8(f.readAll());
        this->setStyleSheet(qss);
    }
}

QString DownloadDialog::exportPath() const
{
    return pathEdit->text().trimmed();
}

QString DownloadDialog::fileName() const
{
    return nameEdit->text().trimmed();
}

void DownloadDialog::setDefaultFileName(const QString &name)
{
    if (nameEdit) {
        nameEdit->setText(name);
    }
}

QString DownloadDialog::fullFilePath() const
{
    return fullPath;
}

void DownloadDialog::selectFolder()
{
    QString dir = QFileDialog::getExistingDirectory(
                this,
                QStringLiteral("选择导出文件夹"),
                exportPath().isEmpty() ? QDir::currentPath() : exportPath()
    );
    if (!dir.isEmpty()) {
        QFileInfo info(dir);
        pathEdit->setText(info.absoluteFilePath());
    }
}

void DownloadDialog::updateFullFilePath()
{
    QString dir  = exportPath().trimmed();
    QString name = fileName().trimmed();

    // 从下拉框读取导出格式
    QString type = m_typeCombo
            ? m_typeCombo->currentText().trimmed()
            : QStringLiteral("mp4");

    if (type.startsWith('.'))
        type.remove(0, 1);

    QString candidate;
    if (dir.isEmpty() && name.isEmpty()) {
        candidate.clear();
    } else {
        if (dir.isEmpty())
            dir = QDir::currentPath();

        // 文件名为空时不拼接后缀，视为未填写完整
        if (name.isEmpty()) {
            candidate.clear();
        } else {
            QFileInfo nf(name);
            if (!nf.suffix().isEmpty()) {
                if (nf.suffix().compare(type, Qt::CaseInsensitive) == 0) {
                    candidate = QDir(dir).filePath(name);
                } else {
                    QString base = nf.completeBaseName();
                    candidate = QDir(dir).filePath(base + '.' + type);
                }
            } else {
                candidate = QDir(dir).filePath(name + '.' + type);
            }
        }
    }

    candidate = QDir::toNativeSeparators(candidate);

    if (fullPath != candidate) {
        fullPath = candidate;
        previewLbl->setText(fullPath.isEmpty()
                            ? QStringLiteral("（请先选择路径和文件名）")
                            : fullPath);
        emit fullFilePathChanged(fullPath);
    }
}


void DownloadDialog::onOkClicked()
{
    updateFullFilePath();

    // 先拿当前目录和文件名
    QString dir  = exportPath().trimmed();
    QString name = fileName().trimmed();

    if (dir.isEmpty()) {
        QMessageBox::warning(
            this,
            QStringLiteral("路径为空"),
            QStringLiteral("请先选择导出文件夹。")
        );
        return;
    }

    if (name.isEmpty()) {
        QMessageBox::warning(
            this,
            QStringLiteral("文件名为空"),
            QStringLiteral("文件名不能为空，请输入文件名。")
        );
        return;
    }

    if (fullPath.isEmpty()) {
        QMessageBox::warning(
            this,
            QStringLiteral("路径无效"),
            QStringLiteral("请先填写完整的导出路径和文件名。")
        );
        return;
    }

    // 检查是否存在
    QFileInfo fi(fullPath);
    QDir fileDir = fi.dir();
    if (!fileDir.exists()) {
        QMessageBox::warning(
            this,
            QStringLiteral("文件夹不存在"),
            QStringLiteral("目标文件夹不存在：\n%1").arg(fileDir.absolutePath())
        );
        return;
    }

    // 检查是否已存在同名文件
    if (QFile::exists(fullPath)) {
        auto reply = QMessageBox::question(
            this,
            QStringLiteral("文件已存在"),
            QStringLiteral("文件 \"%1\" 已存在，是否覆盖？").arg(fullPath),
            QMessageBox::Yes | QMessageBox::No
        );
        if (reply == QMessageBox::No) {
            return; // 不关闭对话框，让用户修改
        }
    }

    emit filePathReady(fullPath);
    accept();
}

