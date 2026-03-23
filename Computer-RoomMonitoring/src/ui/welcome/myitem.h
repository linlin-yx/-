#ifndef MYITEM_H
#define MYITEM_H

#include <QObject>
#include <QWidget>
#include <QGraphicsItem>
#include <QPixmap>
#include <QPainter>
#include <QDebug>

/**
 * @brief MyItem 场景中的动画图元（带方向、碰撞信号）
 */

class MyItem:public QObject,public QGraphicsItem
{
    Q_OBJECT
public:
    /**
     * @brief 方向枚举，控制图元移动方向
     */
    enum Direction {
            Left,   ///< 向左移动
            Right,  ///< 向右移动
            Up,     ///< 向上移动
            Down,   ///< 向下移动
            none    ///< 不移动
    };
    /**
     * @brief MyItem 构造函数，创建一个带图片的图元
     * @param path 输入：图片资源路径
     * @param status 输入：初始是否处于运动状态
     * @param dir 输入：初始移动方向
     */
    explicit MyItem(QString path, bool status, Direction dir=none);

    /**
     * @brief boundingRect 返回图元的包围矩形，用于碰撞检测和重绘区域计算
     * @return 输出：以图元中心为原点的矩形区域
     */
    QRectF boundingRect() const;
    /**
     * @brief paint 绘制当前图元
     * @param painter 输入：用于绘制的 QPainter 对象
     * @param option 输入：样式选项（本类中未使用）
     * @param widget 输入：目标绘制窗口（本类中未使用）
     */
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget);

    /**
     * @brief advance 动画推进一步（由 QGraphicsScene::advance 驱动）
     * @param phase 输入：阶段参数，0 表示准备，1 表示真正更新
     */
    void advance(int phase);
private:
    QPixmap img;
    bool status;
    Direction direction;
signals:
    void boom();
};

#endif // MYITEM_H
