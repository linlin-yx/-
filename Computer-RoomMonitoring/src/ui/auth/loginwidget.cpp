#include "loginwidget.h"
QString USERNAME_REGEXP = "^[A-Za-z0-9]{6,10}$";
QString PASSWORD_REGEXP = "^[A-Za-z0-9]{6,10}$";

LoginWidget::LoginWidget(QWidget *parent)
    : QDialog(parent)
{
    this->setObjectName("LoginWidget");
    applyStylesheet(":/qss/auth.qss");


    initWin();
    initUI();
    initConnect();
    m_authController = &AuthController::instance();
}

LoginWidget::~LoginWidget()
{
}

void LoginWidget::initUI()
{
    this->userLabel = new QLabel("用户名", this);
    this->userLabel->setGeometry(200, 80, 80, 40);

    this->userEdit = new QLineEdit("", this);
    this->userEdit->setGeometry(300, 80, 250, 40);
    this->userEdit->setMaxLength(10);
    this->userEdit->setPlaceholderText("请输入账号(6-10位字母或数字)");
    this->userEdit->installEventFilter(this);

    this->hintLabel = new QLabel("", this);
    this->hintLabel->setGeometry(560, 80, 200, 40);
    this->hintLabel->setStyleSheet("color:red; font-size:14px;");
    this->hintLabel->hide();

    QRegExpValidator *usernameValidator =
            new QRegExpValidator(QRegExp(USERNAME_REGEXP), this);
    this->userEdit->setValidator(usernameValidator);

    this->pwdLabel = new QLabel("密码", this);
    this->pwdLabel->setGeometry(200, 140, 80, 40);

    this->pwdEdit = new QLineEdit("", this);
    this->pwdEdit->setGeometry(300, 140, 250, 40);
    this->pwdEdit->setEchoMode(QLineEdit::Password);
    this->pwdEdit->setMaxLength(10);
    this->pwdEdit->setPlaceholderText("请输入密码(6-10位字母或数字)");

    QRegExpValidator *passwordValidator =
            new QRegExpValidator(QRegExp(PASSWORD_REGEXP), this);
    this->pwdEdit->setValidator(passwordValidator);

    this->captchaLabel = new QLabel("验证码:", this);
    this->captchaLabel->setGeometry(200, 200, 80, 40);

    this->captchaEdit = new QLineEdit("", this);
    this->captchaEdit->setGeometry(300, 200, 120, 40);
    this->captchaEdit->setMaxLength(4);
    this->captchaEdit->setPlaceholderText("输入验证码");

    this->captchaImage = new VerifyCodeLabel(this);
    this->captchaImage->setGeometry(430, 200, 80, 40);

    this->loginBtn = new QPushButton("登录", this);
    this->loginBtn->setGeometry(220, 280, 120, 45);

    this->registerBtn = new QPushButton("注册", this);
    this->registerBtn->setGeometry(450, 280, 120, 45);

    pwdToggleBtn = new QToolButton(this);
    pwdToggleBtn->setGeometry(560, 140, 30, 30);
    pwdToggleBtn->setCheckable(true);
    pwdToggleBtn->setToolTip("显示/隐藏密码");
    pwdToggleBtn->setText("👁");

//    this->cancelBtn = new QPushButton("取消", this);
//    this->cancelBtn->setGeometry(500, 280, 120, 45);

    this->timeLabel = new QLabel(this);
    this->timeLabel->setGeometry(600, 20, 180, 30);
    this->timeLabel->setStyleSheet("font-size:14px;color:white;");
    this->timeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
}

void LoginWidget::initWin()
{
    this->setWindowTitle("登录");
    this->resize(800, 500);
}



void LoginWidget::initConnect()
{
    connect(loginBtn,    &QPushButton::clicked, this, &LoginWidget::onLoginClicked);
    connect(registerBtn, &QPushButton::clicked, this, &LoginWidget::onRegisterClicked);

    connect(userEdit,    &QLineEdit::returnPressed, this, &LoginWidget::onLoginClicked);
    connect(pwdEdit,     &QLineEdit::returnPressed, this, &LoginWidget::onLoginClicked);
    connect(captchaEdit, &QLineEdit::returnPressed, this, &LoginWidget::onLoginClicked);

    connect(pwdToggleBtn, &QToolButton::toggled,
            this, [this](bool checked){
        pwdEdit->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
    });
}

bool LoginWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == userEdit) {
        switch (event->type()) {
        case QEvent::FocusIn:
            hintLabel->setText(tr("请输入用户名，长度不少于 6 位"));
            hintLabel->show();
            break;
        case QEvent::FocusOut: {
            const QString text = userEdit->text();
            if (text.length() >= 6) {
                hintLabel->hide();
            } else {
                hintLabel->setText(tr("用户名不符合要求！"));
                hintLabel->show();
            }
            break;
        }
        case QEvent::KeyRelease: {
            const QString text = userEdit->text();
            if (text.length() >= 6) {
                hintLabel->setText(tr("用户名符合要求 ✅"));
            } else {
                hintLabel->setText(tr("用户名长度不足 6 位 ❌"));
            }
            hintLabel->show();
            break;
        }
        default:
            break;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void LoginWidget::closeEvent(QCloseEvent *event)
{
    m_wantRegister = false;
    close();
}

bool LoginWidget::wantRegister() const
{
    return m_wantRegister;
}

void LoginWidget::onLoginClicked()
{
    QString username = userEdit->text().trimmed();
    QString password = pwdEdit->text();
    QString captcha  = captchaEdit->text().trimmed();

    // 1) 账号/密码是否为空
    if (username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, tr("输入错误"), tr("账号或密码不能为空"));
        return;
    }

    // 2) 长度校验：6~10 位
    if (username.length() < 6 || username.length() > 10 ||
        password.length() < 6 || password.length() > 10) {
        QMessageBox::warning(this, tr("输入错误"), tr("账号和密码长度需为 6~10 位"));
        userEdit->clear(); pwdEdit->clear(); captchaEdit->clear();
        captchaImage->refresh();
        return;
    }

    // 3) 验证码为空 / 长度
    if (captcha.isEmpty()) {
        QMessageBox::warning(this, tr("输入错误"), tr("验证码不能为空"));
        return;
    }
    if (captcha.length() != 4) {
        QMessageBox::warning(this, tr("输入错误"), tr("验证码长度必须为 4 位"));
        captchaImage->refresh();
        return;
    }

    // 4) 验证码校验（不区分大小写）
    QString normCaptcha = captcha.toUpper();
    if (!captchaImage->verify(normCaptcha)) {
        QMessageBox::warning(this, tr("验证失败"), tr("验证码错误"));
        captchaImage->refresh();
        return;
    }

    // 5) 调用控制器登录（内部做 MD5 + 数据库校验）
    QString errMsg;
    bool ok = m_authController->login(username, password, errMsg);

    if (ok) {
        QMessageBox::information(this, tr("登录成功"), tr("登录成功，欢迎使用系统！"));
        userEdit->clear();
        pwdEdit->clear();
        captchaEdit->clear();
        captchaImage->refresh();

        AuthController::instance().setCurrentUser(username);
        // 登录成功后跳转到“视频列表”页面
        // 这里可以发信号给主界面去打开视频列表窗口：
        accept();  // 关闭登录对话框
    } else {
        if (errMsg.isEmpty())
            errMsg = tr("账号或密码不正确");
        QMessageBox::warning(this, tr("登录失败"), errMsg);
    }

    userEdit->clear();
    pwdEdit->clear();
    captchaEdit->clear();
    captchaImage->refresh();
}


void LoginWidget::onRegisterClicked()
{
    userEdit->clear();
    pwdEdit->clear();
    captchaEdit->clear();
    captchaImage->refresh();
    m_wantRegister = true;
    reject();
}


void LoginWidget::onUserRegistered(const QString &username)
{
    this->show();
    userEdit->setText(username);
    pwdEdit->setFocus();
}

void LoginWidget::applyStylesheet(const QString &stylesheetName)
{
    QFile file(stylesheetName);
    if (file.open(QFile::ReadOnly)) {
        QString styleSheet = QString::fromUtf8(file.readAll());
        this->setStyleSheet(styleSheet);
    }
}



