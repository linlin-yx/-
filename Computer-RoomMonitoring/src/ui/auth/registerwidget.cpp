#include "registerwidget.h" 

extern QString USERNAME_REGEXP;
extern QString PASSWORD_REGEXP;

RegisterWidget::RegisterWidget(QWidget *parent)
    : QDialog(parent)
{
    this->setObjectName("RegisterWidget");
    initWin();
    initUi();
    initConnect();
    applyStylesheet(":/qss/auth.qss");
    m_authcontroller=&AuthController::instance();
}

void RegisterWidget::initUi()
{
    // 标题
    QLabel *titleLabel = new QLabel("", this);
    titleLabel->setGeometry(260, 30, 280, 40);
    titleLabel->setStyleSheet("font-size:22px; font-weight:bold; color:white;");

    // 账号
    QLabel *userLabel = new QLabel("账号", this);
    userLabel->setGeometry(200, 100, 80, 40);

    m_userEdit = new QLineEdit(this);
    m_userEdit->setGeometry(300, 100, 250, 40);
    m_userEdit->setMaxLength(10);
    m_userEdit->setPlaceholderText("6-10 位字母或数字");
    m_userEdit->setValidator(new QRegExpValidator(QRegExp(USERNAME_REGEXP), this));

    // 昵称
    QLabel *nickLabel = new QLabel("昵称", this);
    nickLabel->setGeometry(200, 150, 80, 40);

    m_nickEdit = new QLineEdit(this);
    m_nickEdit->setGeometry(300, 150, 250, 40);
    m_nickEdit->setMaxLength(10);
    m_nickEdit->setPlaceholderText("6-10 位中英文或数字");
    // 密码
    QLabel *pwdLabel = new QLabel("密码", this);
    pwdLabel->setGeometry(200, 200, 80, 40);

    m_pwdEdit = new QLineEdit(this);
    m_pwdEdit->setGeometry(300, 200, 250, 40);
    m_pwdEdit->setEchoMode(QLineEdit::Password);
    m_pwdEdit->setMaxLength(10);
    m_pwdEdit->setPlaceholderText("6-10 位字母或数字");
    m_pwdEdit->setValidator(new QRegExpValidator(QRegExp(PASSWORD_REGEXP), this));

    m_pwdToggleBtn = new QToolButton(this);
    m_pwdToggleBtn->setGeometry(560, 200, 30, 30);
    m_pwdToggleBtn->setCheckable(true);
    m_pwdToggleBtn->setToolTip("显示/隐藏密码");
    m_pwdToggleBtn->setText("👁");

    // 确认密码
    QLabel *confirmLabel = new QLabel("确认密码", this);
    confirmLabel->setGeometry(200, 250, 80, 40);

    m_confirmEdit = new QLineEdit(this);
    m_confirmEdit->setGeometry(300, 250, 250, 40);
    m_confirmEdit->setEchoMode(QLineEdit::Password);
    m_confirmEdit->setMaxLength(10);
    m_confirmEdit->setPlaceholderText("再次输入密码");

    m_confirmToggleBtn = new QToolButton(this);
    m_confirmToggleBtn->setGeometry(560, 250, 30, 30);
    m_confirmToggleBtn->setCheckable(true);
    m_confirmToggleBtn->setToolTip("显示/隐藏密码");
    m_confirmToggleBtn->setText("👁");

    // 错误提示
    m_errorLabel = new QLabel("", this);
    m_errorLabel->setGeometry(300, 295, 260, 30);
    m_errorLabel->setStyleSheet("color:red; font-size:14px;");
    m_errorLabel->hide();

    // 注册 / 取消按钮
    m_okButton = new QPushButton("注册", this);
    m_okButton->setGeometry(220, 340, 120, 45);

    m_cancelButton = new QPushButton("取消", this);
    m_cancelButton->setGeometry(450, 340, 120, 45);
    m_cancelButton->setObjectName("cancelButton");
}


void RegisterWidget::initConnect()
{
    connect(m_okButton, &QPushButton::clicked,
            this, &RegisterWidget::onOkClicked);
    connect(m_cancelButton, &QPushButton::clicked,
            this, &RegisterWidget::onCancelClicked);

    connect(m_pwdToggleBtn, &QToolButton::toggled,
            this, [this](bool checked){
        m_pwdEdit->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
    });
    connect(m_confirmToggleBtn, &QToolButton::toggled,
            this, [this](bool checked){
        m_confirmEdit->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
    });
}

void RegisterWidget::initWin()
{
    this->setWindowTitle(tr("注册"));
    this->resize(800, 500);
}

bool RegisterWidget::wantLogin() const
{
    return m_wantLogin;
}


void RegisterWidget::onOkClicked()
{
    const QString username = m_userEdit->text().trimmed();
    const QString nickname = m_nickEdit->text().trimmed();
    const QString pwd      = m_pwdEdit->text();
    const QString confirm  = m_confirmEdit->text();

    // 1. 账号或密码为空
    if (username.isEmpty() || pwd.isEmpty()) {
        m_errorLabel->setText(tr("账号或密码不能为空"));
        m_errorLabel->show();
        return;
    }

    // 2. 长度 6~10
    if (username.length() < 6 || username.length() > 10 ||
        pwd.length() < 6 || pwd.length() > 10) {
        m_errorLabel->setText(tr("账号和密码长度需为 6~10 位"));
        m_errorLabel->show();
        return;
    }

    // 3. 昵称校验
    int len = nickname.toUtf8().length();  // 中文占 3 字节
    if (len < 6 || len > 10) {
        m_errorLabel->setText("昵称长度需为 6~10 个字符");
        m_errorLabel->show();
        return;
    }


    // 4. 密码和确认密码一致性
    if (pwd != confirm) {
        m_errorLabel->setText(tr("密码和确认密码不一致"));
        m_errorLabel->show();
        return;
    }

    // 5. 调用控制器执行注册（内部：校验账号是否存在、密码 MD5 加密、入库）
    QString err;
    bool ok = m_authcontroller->registerUser(username, pwd, nickname, err);
    if (!ok) {
        // 控制器内部应对“账号已存在”给出 "该账号已存在" 提示
        m_errorLabel->setText(err.isEmpty() ? tr("注册失败") : err);
        m_errorLabel->show();
        return;
    }

    emit userRegistered(username);

    QMessageBox::information(this, tr("注册成功"),
                             tr("用户 %1 注册成功，请使用该账号登录。").arg(username));
    accept();  // 关闭注册窗口，返回登录界面
}

void RegisterWidget::applyStylesheet(const QString &stylesheetName)
{
    QFile file(stylesheetName);
    if (file.open(QFile::ReadOnly)) {
        QString styleSheet = QString::fromUtf8(file.readAll());
        this->setStyleSheet(styleSheet);
    }
}


void RegisterWidget::onCancelClicked()
{
    m_wantLogin=true;
    reject();
}

void RegisterWidget::closeEvent(QCloseEvent *event)
{
    m_wantLogin=false;
    reject();
}
