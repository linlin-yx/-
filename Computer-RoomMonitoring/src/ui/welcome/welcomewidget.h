#ifndef WELCOMEWIDGET_H
#define WELCOMEWIDGET_H

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QTimer>
#include <QGraphicsTextItem>

#include "ui/welcome/myitem.h"
/**
 * @brief WelcomeWidget 启动欢迎界面，负责展示动画并在结束后通知主流程
 */
class WelcomeWidget : public QGraphicsView
{
    Q_OBJECT
public:
    explicit WelcomeWidget(QWidget *parent = nullptr);

signals:
    // 动画完成（碰撞 + 1.5 秒延时）后发出
    void animationFinished();

private slots:
    void onItemBoom();       // 图元碰撞
    void onDelayTimeout();   // 延时结束

private:
    void initScene();
    void initText();
    void initItems();

private:
    QGraphicsScene *m_scene     = nullptr;
    MyItem         *m_leftItem  = nullptr;
    MyItem         *m_rightItem = nullptr;
    MyItem         *m_endItem   = nullptr;
    QTimer         *m_moveTimer = nullptr;
    bool            m_boomHandled = false;
};

#endif // WELCOMEWIDGET_H
