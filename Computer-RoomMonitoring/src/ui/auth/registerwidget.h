#ifndef REGISTERWIDGET_H
#define REGISTERWIDGET_H

#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QRegExpValidator>
#include <QMessageBox>
#include <QFile>
#include <QToolButton>
#include "controller/authcontroller.h"

class RegisterWidget : public QDialog
{
    Q_OBJECT
public:
    explicit RegisterWidget(QWidget *parent = nullptr);

    bool wantLogin() const;

signals:
    void userRegistered(const QString &username);

private slots:
    void onOkClicked();
    void onCancelClicked();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void initUi();
    void initConnect();
    void initWin();
    void applyStylesheet(const QString &stylesheetName);

private:
    QLineEdit *m_userEdit      = nullptr;
    QLineEdit *m_pwdEdit       = nullptr;
    QLineEdit *m_confirmEdit   = nullptr;
    QLineEdit *m_emailEdit     = nullptr;
    QLabel    *m_errorLabel    = nullptr;
    QLineEdit *m_nickEdit     = nullptr;

    QPushButton *m_okButton    = nullptr;
    QPushButton *m_cancelButton= nullptr;

    QToolButton *m_pwdToggleBtn      = nullptr;
    QToolButton *m_confirmToggleBtn  = nullptr;
    AuthController *m_authcontroller = nullptr;
    bool m_wantLogin=false;
};

#endif // REGISTERWIDGET_H
