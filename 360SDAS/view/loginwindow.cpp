#include "loginwindow.h"
#include "registerwindow.h"
#include "ui_loginwindow.h"
#include "TcpClient/protocol_body.h"
#include "TcpClient/protocol_decoder.h"
#include "TcpClient/writethread.h"
#include "TcpClient/protocol_share.h"
#include <QPainter>
#include <QLinearGradient>
#include <QScreen>
#include <QRegularExpressionValidator>
#include <QMessageBox>
#include <QCryptographicHash>
#include <QByteArray>

LoginWindow::LoginWindow(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::LoginWindow)
{
    ui->setupUi(this);

    // 连接响应信号
    connect(ProtocolDecoder::getInstance(), &ProtocolDecoder::loginRespReceived,
            this, &LoginWindow::onLoginRespReceived);

    // 设置窗口大小
    this->resize(500, 450);

    // 手机号：仅允许输入数字，最多11位
    QRegularExpression phoneRegex("^[0-9]{1,11}$");
    QRegularExpressionValidator *phoneValidator = new QRegularExpressionValidator(phoneRegex, this);
    ui->phoneLineEdit->setValidator(phoneValidator);
    ui->phoneLineEdit->setMaxLength(11);

    // 密码：仅允许英文字母或数字，最多10位
    QRegularExpression passwordRegex("^[A-Za-z0-9]*$");
    QRegularExpressionValidator *passwordValidator = new QRegularExpressionValidator(passwordRegex, this);
    ui->passwordLineEdit->setValidator(passwordValidator);
    ui->passwordLineEdit->setMaxLength(10);

    // 窗口居中
    QScreen* screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->availableGeometry();
    int x = (screenGeometry.width() - this->width()) / 2;
    int y = (screenGeometry.height() - this->height()) / 2;
    this->move(x, y);

    // 连接信号槽
    setupConnections();
}

LoginWindow::~LoginWindow()
{
    disconnect(ProtocolDecoder::getInstance(), nullptr, this, nullptr);
    delete ui;
}

void LoginWindow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);

    QLinearGradient gradient(0, 0, width(), height());
    gradient.setColorAt(0, QColor(135, 206, 250));
    gradient.setColorAt(1, QColor(173, 216, 230));

    painter.fillRect(rect(), gradient);
}

void LoginWindow::setupConnections()
{
    // 连接按钮信号
    connect(ui->loginButton, &QPushButton::clicked, this, &LoginWindow::onLoginButtonClicked);
    connect(ui->registerButton, &QPushButton::clicked, this, &LoginWindow::onRegisterButtonClicked);
    connect(ui->cancelButton, &QPushButton::clicked, this, &LoginWindow::onCancelButtonClicked);
}

void LoginWindow::onRegisterButtonClicked()
{
    // 隐藏登录窗口
    this->hide();

    // 创建并显示注册窗口（不使用父窗口）
    RegisterWindow *registerWindow = new RegisterWindow();
    registerWindow->setAttribute(Qt::WA_DeleteOnClose);
    registerWindow->resize(500, 500);
    connect(registerWindow, &RegisterWindow::backToLoginWindow, this, [this]() {
        this->show();
    });
    registerWindow->show();
}

void LoginWindow::onLoginButtonClicked()
{
    QString phone = ui->phoneLineEdit->text().trimmed();
    QString password = ui->passwordLineEdit->text().trimmed();

    // 验证手机号非空
    if (phone.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "手机号不能为空");
        return;
    }

    // 验证密码非空
    if (password.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "密码不能为空");
        return;
    }

    // 验证手机号：必须是11位数字
    if (phone.length() != 11) {
        QMessageBox::warning(this, "输入错误", "手机号必须是11位数字");
        return;
    }

    // 验证密码：必须是10位及以内的英文字母或数字
    if (password.length() > 10) {
        QMessageBox::warning(this, "输入错误", "密码不能超过10位");
        return;
    }

    // 计算密码的 MD5
    QByteArray passwordMd5 = QCryptographicHash::hash(
        password.toUtf8(),
        QCryptographicHash::Md5
    ).toHex();

    // 构造登录请求包
    ProtocolBody::LoginReq req;
    ProtocolBody::FillFixed(req.soft_ver, sizeof(req.soft_ver), "000001");
    ProtocolBody::FillFixed(req.username, sizeof(req.username), phone.toUtf8().constData());
    ProtocolBody::FillFixed(req.pwd_md5, sizeof(req.pwd_md5), passwordMd5.constData());

    // 编码并发送（encode() 返回 QVector<QByteArray>）
    QVector<QByteArray> packets = ProtocolDecoder::getInstance()->encode(ProtocolBody::kFuncLogin, &req, sizeof(req));
    WriteThread::getInstance()->sendData(packets);

    qDebug() << "[系统界面][登录窗口][信息] 用户登录请求，手机号:" << phone;
}

void LoginWindow::onLoginRespReceived(const ProtocolBody::LoginResp& resp)
{
    // parseBody 中已经做了网络字节序转换，直接使用
    if (resp.login_ret == 1) {
        int32_t userId = resp.user_id;
        QMessageBox::information(this, "登录成功", "登录成功，user_id: " + QString::number(userId));
        // 登录成功，传递手机号和 user_id
        emit backToMainWindow(ui->phoneLineEdit->text(), userId);
        this->close();
    } else {
        QMessageBox::warning(this, "登录失败", "登录失败，请检查手机号和密码");
    }
}

void LoginWindow::onCancelButtonClicked()
{
    // 取消按钮直接返回，发射信号
    emit backToMainWindow();
    this->close();
}
