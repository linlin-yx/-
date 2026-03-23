#include "welcomewidget.h"

#include <QBrush>
#include <QLinearGradient>
#include <QGraphicsDropShadowEffect>
#include <QDebug>

WelcomeWidget::WelcomeWidget(QWidget *parent)
    : QGraphicsView(parent)
{
    // 窗口基本属性
    this->setFixedSize(900, 500);
    this->setWindowTitle(tr("智能机房环境监测系统 - 启动中"));
    this->setRenderHint(QPainter::Antialiasing, true);
    this->setFrameStyle(QFrame::NoFrame);

    initScene();
    initText();
    initItems();

    // 启动动画计时器
    m_moveTimer = new QTimer(this);
    connect(m_moveTimer, &QTimer::timeout, m_scene, &QGraphicsScene::advance);
    m_moveTimer->start(16); // 大约 60 FPS
}

void WelcomeWidget::initScene()
{
    m_scene = new QGraphicsScene(this);

    // 设置 scene 区域比窗口略小一点
    this->setScene(m_scene);
    this->setSceneRect(0, 0, this->width() - 2, this->height() - 2);

    // 背景渐变美化
    QLinearGradient bgGrad(0, 0, 0, this->height());
    bgGrad.setColorAt(0.0, QColor(10, 35, 80));
    bgGrad.setColorAt(0.5, QColor(25, 60, 120));
    bgGrad.setColorAt(1.0, QColor(10, 30, 70));
    this->setBackgroundBrush(bgGrad);
}

void WelcomeWidget::initText()
{
    // 顶部欢迎文字
    QFont titleFont;
    titleFont.setFamily("Microsoft YaHei");
    titleFont.setPointSize(20);
    titleFont.setBold(true);

    QGraphicsTextItem *titleItem = m_scene->addText(
                tr("智能机房环境监测系统"), titleFont);
    titleItem->setDefaultTextColor(QColor(230, 240, 255));

    // 居中对齐
    QRectF textRect = titleItem->boundingRect();
    titleItem->setPos( (sceneRect().width() - textRect.width()) / 2,
                       40 );

    // 副标题
    QFont subFont;
    subFont.setFamily("Microsoft YaHei");
    subFont.setPointSize(10);

    QGraphicsTextItem *subItem = m_scene->addText(
                tr("欢迎使用 · 系统正在启动，请稍候..."), subFont);
    subItem->setDefaultTextColor(QColor(180, 200, 230));

    QRectF subRect = subItem->boundingRect();
    subItem->setPos( (sceneRect().width() - subRect.width()) / 2,
                     80 );
}

void WelcomeWidget::initItems()
{
    // 底部区域：两个图元从左右向中间移动
    qreal centerY = sceneRect().height() * 0.7;  // 稍微靠下

    // 左侧 item
    m_leftItem = new MyItem(":/image/机房.png", true, MyItem::Right);
    m_leftItem->setPos(50, centerY);

    // 右侧 item
    m_rightItem = new MyItem(":/image/监控.png", true, MyItem::Left);
    m_rightItem->setPos(sceneRect().width() - 50, centerY);

    // 碰撞后显示的合成 item（可以是 Logo）
    m_endItem = new MyItem(":/image/welcome (1).png", false, MyItem::none);
    m_endItem->setPos(sceneRect().width() / 2, centerY-64);

    m_scene->addItem(m_leftItem);
    m_scene->addItem(m_rightItem);

    // 任意一个发生 boom，则停止 + 延时 1.5 秒
    connect(m_leftItem,  &MyItem::boom, this, &WelcomeWidget::onItemBoom);
    connect(m_rightItem, &MyItem::boom, this, &WelcomeWidget::onItemBoom);
}

void WelcomeWidget::onItemBoom()
{
    if (m_boomHandled)
        return; // 防止重复处理
    m_boomHandled = true;

    if (m_moveTimer) {
        m_moveTimer->stop();
    }

    qDebug() << "[MyView] items collided, show end item";

    // 显示合并后的 endItem
    if (m_endItem && !m_endItem->scene()) {
        m_scene->addItem(m_endItem);
    }

    // 1.5 秒后发出 animationFinished 信号
    QTimer::singleShot(1500, this, SLOT(onDelayTimeout()));
}

void WelcomeWidget::onDelayTimeout()
{
    emit animationFinished();
}
