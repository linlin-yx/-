#include "registerwindow.h"
#include "ui_registerwindow.h"
#include "TcpClient/writethread.h"
#include "TcpClient/protocol_decoder.h"
#include <QPainter>
#include <QLinearGradient>
#include <QScreen>
#include <QDebug>
#include <QIntValidator>
#include <QRegularExpressionValidator>
#include <QMessageBox>
#include <QCryptographicHash>
#include <QByteArray>
#include <arpa/inet.h>

RegisterWindow::RegisterWindow(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::RegisterWindow)
{
    ui->setupUi(this);

    // 连接响应信号
    connect(ProtocolDecoder::getInstance(), &ProtocolDecoder::sendSmsCodeRespReceived,
            this, &RegisterWindow::onSmsCodeRespReceived);
    connect(ProtocolDecoder::getInstance(), &ProtocolDecoder::registerRespReceived,
            this, &RegisterWindow::onRegisterRespReceived);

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
    ui->confirmPasswordLineEdit->setValidator(passwordValidator);
    ui->confirmPasswordLineEdit->setMaxLength(10);

    // 验证码：仅允许输入数字
    QIntValidator *captchaValidator = new QIntValidator(0, 999999, this);
    ui->captchaLineEdit->setValidator(captchaValidator);
    ui->captchaLineEdit->setMaxLength(6);

    // 窗口居中
    QScreen* screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->availableGeometry();
    int x = (screenGeometry.width() - this->width()) / 2;
    int y = (screenGeometry.height() - this->height()) / 2;
    this->move(x, y);

    // 连接信号槽
    setupConnections();
}

RegisterWindow::~RegisterWindow()
{
    disconnect(ProtocolDecoder::getInstance(), nullptr, this, nullptr);
    delete ui;
}

void RegisterWindow::setupConnections()
{
    // 连接按钮信号
    connect(ui->getSmsCodeButton, &QPushButton::clicked, this, &RegisterWindow::onGetSmsCodeButtonClicked);
    connect(ui->confirmButton, &QPushButton::clicked, this, &RegisterWindow::onConfirmButtonClicked);
    connect(ui->cancelButton, &QPushButton::clicked, this, &RegisterWindow::onCancelButtonClicked);
}

void RegisterWindow::onGetSmsCodeButtonClicked()
{
    QString phone = ui->phoneLineEdit->text().trimmed();

    // 验证手机号非空且为11位
    if (phone.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "请先输入手机号");
        return;
    }

    if (phone.length() != 11) {
        QMessageBox::warning(this, "输入错误", "手机号必须是11位数字");
        return;
    }

    // 构造请求包
    ProtocolBody::SendSmsCodeReq req;
    ProtocolBody::FillFixed(req.mobile, sizeof(req.mobile), phone.toUtf8().constData());

    // 编码并发送（encode() 返回 QVector<QByteArray>）
    QVector<QByteArray> packets = ProtocolDecoder::getInstance()->encode(ProtocolBody::kFuncSendSmsCode, &req, sizeof(req));
    WriteThread::getInstance()->sendData(packets);

    qDebug() << "[系统界面][注册窗口][信息] 发送短信验证码请求，手机号:" << phone;
}

void RegisterWindow::onSmsCodeRespReceived(const ProtocolBody::SendSmsCodeResp& resp)
{
    if (resp.result == 1) {
        QMessageBox::information(this, "验证码发送成功",
                               QString("验证码已发送，有效期：%1 秒").arg(resp.expire_sec));
    } else {
        QMessageBox::warning(this, "验证码发送失败", "验证码发送失败，请稍后重试");
    }
}

void RegisterWindow::onRegisterRespReceived(const ProtocolBody::RegisterResp& resp)
{
    if (resp.reg_ret == 1) {
        QMessageBox::information(this, "注册成功", "注册成功，请登录");
        this->close();
        emit backToLoginWindow();
    } else {
        QMessageBox::warning(this, "注册失败", "注册失败，请检查信息后重试");
    }
}

void RegisterWindow::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);

    QLinearGradient gradient(0, 0, width(), height());
    gradient.setColorAt(0, QColor(135, 206, 250));
    gradient.setColorAt(1, QColor(173, 216, 230));

    painter.fillRect(rect(), gradient);
}

void RegisterWindow::onConfirmButtonClicked()
{
    QString phone = ui->phoneLineEdit->text().trimmed();
    QString password = ui->passwordLineEdit->text().trimmed();
    QString confirmPassword = ui->confirmPasswordLineEdit->text().trimmed();
    QString captcha = ui->captchaLineEdit->text().trimmed();

    // 验证所有字段非空
    if (phone.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "手机号不能为空");
        return;
    }

    if (password.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "密码不能为空");
        return;
    }

    if (confirmPassword.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "确认密码不能为空");
        return;
    }

    if (captcha.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "验证码不能为空");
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

    // 验证确认密码与密码一致
    if (password != confirmPassword) {
        QMessageBox::warning(this, "输入错误", "两次输入的密码不一致");
        return;
    }

    // 验证验证码非空且为数字
    bool captchaOk;
    int captchaValue = captcha.toInt(&captchaOk);
    if (captcha.isEmpty() || !captchaOk || captchaValue < 0 || captchaValue > 999999) {
        QMessageBox::warning(this, "输入错误", "验证码必须是6位数字");
        return;
    }

    // 计算密码的 MD5
    QByteArray passwordMd5 = QCryptographicHash::hash(
        password.toUtf8(),
        QCryptographicHash::Md5
    ).toHex();

    // 构造注册请求包
    ProtocolBody::RegisterReq req;
    ProtocolBody::FillFixed(req.mobile, sizeof(req.mobile), phone.toUtf8().constData());
    ProtocolBody::FillFixed(req.pwd_md5, sizeof(req.pwd_md5), passwordMd5.constData());
    req.Verifycode = htonl(captchaValue);  // 转换为网络字节序

    // 编码并发送（encode() 返回 QVector<QByteArray>）
    QVector<QByteArray> packets = ProtocolDecoder::getInstance()->encode(ProtocolBody::kFuncRegister, &req, sizeof(req));
    WriteThread::getInstance()->sendData(packets);

    qDebug() << "[系统界面][注册窗口][信息] 用户注册请求，手机号:" << phone;
}

void RegisterWindow::onCancelButtonClicked()
{
    // 取消注册，返回登录窗口
    this->close();
    emit backToLoginWindow();
}
