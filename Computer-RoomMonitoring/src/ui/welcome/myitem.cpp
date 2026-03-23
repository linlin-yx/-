#include "myitem.h"


MyItem::MyItem(QString path, bool status,Direction dir)
{
    this->img.load(path);
    this->status=status;
    this->direction=dir;
}

QRectF MyItem::boundingRect() const
{
    return QRectF(-this->img.width()/2,-this->img.height()/2,
                  this->img.width(),this->img.height());
}

void MyItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    painter->drawPixmap(-this->img.width()/2,-this->img.height()/2,
                        this->img.width(),this->img.height(),this->img);
}

void MyItem::advance(int phase)
{
    if(status)
    {
        if(this->collidingItems().size()>0)
        {
            qDebug()<<"boom";
            this->status=false;
            emit boom();
            return;

        }
        switch (direction) {
            case Left:
                this->setPos(mapToScene(-5, 0));  // 向左移动
                break;
            case Right:
                this->setPos(mapToScene(5, 0));   // 向右移动
                break;
            case Up:
                this->setPos(mapToScene(0, -5));  // 向上移动
                break;
            case Down:
                this->setPos(mapToScene(0, 5));   // 向下移动
                break;
        }
    }
}

