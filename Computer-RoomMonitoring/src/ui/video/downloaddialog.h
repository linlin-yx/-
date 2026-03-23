#ifndef DOWNLOADDIALOG_H
#define DOWNLOADDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDateTime>
#include <QComboBox>

/**
 * @brief DownloadDialog 录像导出设置窗口
 *
 * 功能：
 * - 用户选择导出目录、文件名、文件格式（mp4/flv/mkv）
 * - 实时预览最终路径
 * - 检查目录是否存在、是否覆盖已有文件
 * - 点击确定后返回最终文件路径
 */
class DownloadDialog : public QDialog
{
    Q_OBJECT
public:
    explicit DownloadDialog(QWidget *parent = nullptr);

    QString exportPath()    const;   // 仅目录
    QString fileName()      const;   // 不带路径
    QString fullFilePath()  const;   // 目录 + 文件名（自动补 .mp4）

    /**
     * @brief setDefaultFileName 设置默认文件名
     * @param name 输入：文件名（无扩展名或已包含扩展名均可）
     */
    void setDefaultFileName(const QString &name);
signals:
    // 用户点击确定并通过覆盖检查后，发出最终完整路径
    void filePathReady(const QString &finalPath);
    /**
     * @brief fullFilePathChanged 保存路径预览变化时发射
     */
    void fullFilePathChanged(const QString &path);

private slots:
    void selectFolder();
    void updateFullFilePath();
    void onOkClicked();

private:
    void initUi();
    void initStyle();

private:
    QLineEdit *pathEdit   = nullptr;
    QLineEdit *nameEdit   = nullptr;
    QLabel    *previewLbl = nullptr;   // 显示最终保存路径
    QString    fullPath;               // 组合后的完整路径
    QComboBox *m_typeCombo;
};

#endif // DOWNLOADDIALOG_H
