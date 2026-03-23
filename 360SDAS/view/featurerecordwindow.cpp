#include "featurerecordwindow.h"
#include "ui_featurerecordwindow.h"
#include "TcpClient/protocol_body.h"
#include "TcpClient/protocol_decoder.h"
#include "TcpClient/writethread.h"
#include <QPainter>
#include <QLinearGradient>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPixmap>
#include <QMessageBox>
#include <QDebug>
#include <QApplication>

FeatureRecordWindow::FeatureRecordWindow(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FeatureRecordWindow)
{
    ui->setupUi(this);

    // 初始化 QListWidget
    ui->featureListWidget->setSelectionMode(QAbstractItemView::NoSelection);
    ui->featureListWidget->setFocusPolicy(Qt::NoFocus);
    ui->featureListWidget->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    ui->featureListWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->featureListWidget->setSpacing(10);

    // 创建"加载更多"按钮
    btnLoadMore_ = new QPushButton("加载更多", ui->listPage);
    btnLoadMore_->setStyleSheet(
        "QPushButton {"
        "background-color: #5DADE2;"
        "color: white;"
        "border: none;"
        "border-radius: 5px;"
        "padding: 10px 20px;"
        "font-size: 14px;"
        "font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "background-color: #4AC8E0;"
        "}"
        "QPushButton:pressed {"
        "background-color: #3BB0C8;"
        "}"
    );
    connect(btnLoadMore_, &QPushButton::clicked, this, &FeatureRecordWindow::onLoadMoreClicked);

    // 创建状态标签
    statusLabel_ = new QLabel("", ui->listPage);
    statusLabel_->setAlignment(Qt::AlignCenter);
    statusLabel_->setStyleSheet("color: #7F8C8D; font-size: 12px; padding: 5px;");
    statusLabel_->setVisible(false);

    // 将按钮和标签添加到布局底部
    QVBoxLayout* listLayout = qobject_cast<QVBoxLayout*>(ui->listPage->layout());
    if (listLayout) {
        listLayout->insertWidget(listLayout->count() - 1, statusLabel_);
        listLayout->addWidget(btnLoadMore_);
        btnLoadMore_->setVisible(false);  // 初始隐藏，有数据时才显示
    }

    // 连接 ProtocolDecoder 信号
    connect(ProtocolDecoder::getInstance(), &ProtocolDecoder::getFeatureImageListRespReceived,
            this, &FeatureRecordWindow::onFeatureImageListRespReceived);
    connect(ProtocolDecoder::getInstance(), &ProtocolDecoder::getFeatureImageRespReceived,
            this, &FeatureRecordWindow::onFeatureImageRespReceived);

    // 连接返回按钮信号
    connect(ui->btnBackToList, &QPushButton::clicked, this, &FeatureRecordWindow::onBackToListClicked);

    qDebug() << "[系统界面][特征回放][信息] 特征回放窗口初始化完成";
}

FeatureRecordWindow::~FeatureRecordWindow()
{
    delete ui;
}

void FeatureRecordWindow::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);

    // 未登录时提示用户
    if (userId_ <= 0) {
        statusLabel_->setText("请先登录");
        statusLabel_->setVisible(true);
        btnLoadMore_->setVisible(false);
        return;
    }

    // 防止重复加载：如果正在加载或已加载过数据，则跳过
    if (isLoading_ || ui->featureListWidget->count() > 0) {
        return;
    }

    // 窗口显示时，如果列表为空且已登录，则加载第一页数据
    if (currentOffset_ == 0) {
        requestFeatureImageList(currentOffset_, pageSize_);
    }
}

void FeatureRecordWindow::paintEvent(QPaintEvent *event)
{
    QWidget::paintEvent(event);

    QPainter painter(this);

    // 绘制浅蓝色渐变背景
    QLinearGradient gradient(0, 0, width(), height());
    gradient.setColorAt(0, QColor(135, 206, 250));
    gradient.setColorAt(1, QColor(173, 216, 230));

    painter.fillRect(rect(), gradient);
}

void FeatureRecordWindow::addEmptyRow()
{
    // 1. 创建一个新的 FeatureCardRow 结构体对象（栈内存）
    FeatureCardRow row;

    // 2. 创建行的容器Widget，父控件是 featureListWidget（确保UI归属）
    row.container = new QWidget(ui->featureListWidget);
    // 3. 为容器创建水平布局（HBoxLayout），用于放3个卡片（横向排列）
    auto *h = new QHBoxLayout(row.container);
    // 4. 清空布局的内外边距（避免默认边距导致卡片间距不一致）
    h->setContentsMargins(0, 0, 0, 0);
    // 5. 设置3个卡片之间的横向间距为15像素
    h->setSpacing(15);

    // 6. 循环创建3个空卡片（每行固定3个）
    for (int i = 0; i < 3; ++i) {
        // 6.1 创建单个卡片的Widget，父控件是行容器（row.container）
        row.cards[i] = new QWidget(row.container);
        // 6.2 设置卡片的最小尺寸（宽350px，高280px），确保卡片不会被压缩
        row.cards[i]->setMinimumSize(350, 280);
        // 6.3 设置卡片的样式：白色背景、圆角、鼠标悬浮时浅灰色背景
        row.cards[i]->setStyleSheet("QWidget {"
                                     "background-color: white;"  // 正常状态白色背景
                                     "border-radius: 10px;"      // 10px圆角，美化UI
                                     "}"
                                     "QWidget:hover {"           // 鼠标悬浮时
                                     "background-color: #F8F9F9;"// 浅灰色背景（视觉反馈）
                                     "}");

        // 6.4 将卡片添加到水平布局中，参数1是控件，参数2是拉伸因子（1表示均分宽度）
        h->addWidget(row.cards[i], 1);
    }

    // 7. 创建 QListWidgetItem（QListWidget 的核心项，用于承载自定义Widget）
    row.item = new QListWidgetItem(ui->featureListWidget);
    // 8. 设置Item的尺寸为容器Widget的推荐尺寸（避免Item尺寸适配问题）
    row.item->setSizeHint(row.container->sizeHint());

    // 9. 将Item添加到QListWidget中
    ui->featureListWidget->addItem(row.item);
    // 10. 将自定义的容器Widget绑定到Item上（QListWidget显示自定义UI的核心操作）
    ui->featureListWidget->setItemWidget(row.item, row.container);
}

bool FeatureRecordWindow::eventFilter(QObject *obj, QEvent *event)
{
    // 1. 把传入的对象（obj）强转为 QWidget 类型（只处理卡片控件的事件）
    // qobject_cast 是Qt安全的类型转换，非QWidget类型会返回nullptr
    QWidget *card = qobject_cast<QWidget*>(obj);

    // 2. 核心判断：① 是卡片控件 ② 事件类型是鼠标双击
    if (card && event->type() == QEvent::MouseButtonDblClick) {
        // 3. 读取卡片上存储的自定义属性：featureImage（特征图片）
        QVariant imgVariant = card->property("featureImage");
        // 4. 读取卡片上存储的自定义属性：featureTime（时间戳）
        QVariant timeVariant = card->property("featureTime");

        // 5. 检查属性是否有效（避免空值导致崩溃）
        if (imgVariant.isValid() && timeVariant.isValid()) {
            // 6. 将 QVariant 类型的图片转换为 QImage 类型（Qt属性存储的通用写法）
            QImage img = imgVariant.value<QImage>();
            // 7. 将 QVariant 类型的时间转换为 QString 类型
            QString time = timeVariant.toString();

            // 8. 再次校验图片非空（防止无效图片）
            if (!img.isNull()) {
                // 9. 调用详情页展示函数，传入图片和时间
                showDetailPage(img, time);
                // 10. 返回true：表示事件已处理，不再传递给其他控件
                return true;
            }
        }
    }

    // 11. 如果不是卡片双击事件，调用父类的事件过滤器，让事件继续传递
    return QWidget::eventFilter(obj, event);
}

void FeatureRecordWindow::showDetailPage(const QImage& img, const QString& time)
{
    if (img.isNull()) {
        qWarning() << "[系统界面][特征回放][警告] 显示详情页失败：图片为空";
        return;
    }

    // 如果 label 尺寸过小，先切换页面并刷新布局
    if (ui->imageDetailLabel->width() < 10 || ui->imageDetailLabel->height() < 10) {
        ui->stackedWidget->setCurrentIndex(1);
        qApp->processEvents();
    }

    // 设置详情页图片（保持比例缩放以适应窗口）
    QPixmap scaledPixmap = QPixmap::fromImage(img).scaled(
        ui->imageDetailLabel->size(),
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
    );
    ui->imageDetailLabel->setPixmap(scaledPixmap);
    ui->imageDetailLabel->setText("");  // 清除"暂无图片"文本

    // 设置时间戳
    ui->timeDetailLabel->setText("时间: " + time);

    // 切换到详情页
    ui->stackedWidget->setCurrentIndex(1);

    qDebug() << "[系统界面][特征回放][信息] 显示特征详情页，时间:" << time;
}

void FeatureRecordWindow::onBackToListClicked()
{
    // 清空详情页的图片和时间
    ui->imageDetailLabel->clear();
    ui->imageDetailLabel->setText("暂无图片");
    ui->timeDetailLabel->setText("时间: -");

    // 切换回列表页
    ui->stackedWidget->setCurrentIndex(0);

    qDebug() << "[系统界面][特征回放][信息] 返回特征列表页";
}

void FeatureRecordWindow::requestFeatureImageList(int offset, int limit)
{
    if (userId_ <= 0) {
        QMessageBox::warning(this, "错误", "请先登录");
        return;
    }

    // 构造 2003 请求
    ProtocolBody::GetFeatureImageListReq req;
    req.user_id = ProtocolDecoder::hostToNetwork32(userId_);
    req.offset = ProtocolDecoder::hostToNetwork32(offset);
    req.limit = ProtocolDecoder::hostToNetwork32(limit);

    // 编码并发送
    QVector<QByteArray> packets = ProtocolDecoder::getInstance()->encode(
        ProtocolBody::kFuncGetFeatureImageList, &req, sizeof(req)
    );
    WriteThread::getInstance()->sendData(packets);

    qDebug() << "[系统界面][特征回放][信息] 请求特征图片列表，offset:" << offset << "limit:" << limit;
}

void FeatureRecordWindow::requestFeatureImage(const QString& flowId)
{
    if (flowId.isEmpty()) {
        qWarning() << "[系统界面][特征回放][警告] flowId 为空，跳过图片下载";
        return;
    }

    // 生成唯一的 trans_id
    uint32_t transId = ProtocolDecoder::generateTransId();

    // 将 trans_id 与 flowId 的映射关系存入表格
    m_transToFlowId.insert(transId, flowId);

    // 构造 2004 请求：update_flowid (23 字节)
    QByteArray reqBody = flowId.toUtf8();
    reqBody.resize(23);  // 确保固定 23 字节

    // 编码并发送（传入指定的 trans_id，由 encode 内部完成 CRC 计算）
    QVector<QByteArray> packets = ProtocolDecoder::getInstance()->encode(
        ProtocolBody::kFuncGetFeatureImage, reqBody.constData(), reqBody.size(), transId
    );
    WriteThread::getInstance()->sendData(packets);

    qDebug() << "[系统界面][特征回放][信息] 请求特征图片，flowId:" << flowId << "trans_id:" << transId;
}

void FeatureRecordWindow::updateCardImage(const QString& flowId, const QImage& image)
{
    // 遍历所有卡片，查找匹配的 flowId
    for (int i = 0; i < ui->featureListWidget->count(); ++i) {
        QListWidgetItem* item = ui->featureListWidget->item(i);
        QWidget* container = ui->featureListWidget->itemWidget(item);
        if (!container) continue;

        QHBoxLayout* hLayout = qobject_cast<QHBoxLayout*>(container->layout());
        if (!hLayout) continue;

        for (int j = 0; j < 3; ++j) {
            QWidget* card = hLayout->itemAt(j)->widget();
            if (!card) continue;

            // 检查 flowId 是否匹配
            QVariant flowIdVar = card->property("featureImageId");
            if (flowIdVar.isValid() && flowIdVar.toString() == flowId) {
                // 找到匹配的卡片，更新图片
                QLabel* iconLabel = card->findChild<QLabel*>();
                if (iconLabel) {
                    QPixmap scaledPixmap = QPixmap::fromImage(image).scaled(
                        iconLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation
                    );
                    iconLabel->setPixmap(scaledPixmap);

                    // 保存完整图片到属性
                    card->setProperty("featureImage", QVariant::fromValue<QImage>(image.copy()));

                    qDebug() << "[系统界面][特征回放][信息] 更新卡片图片成功，flowId:" << flowId;
                }
                return;
            }
        }
    }

    qWarning() << "[系统界面][特征回放][警告] 未找到匹配的卡片，flowId:" << flowId;
}

void FeatureRecordWindow::createPlaceholderCard(const QString& flowId, const QString& time, int row, int col)
{
    // 确保有足够的行
    while (row >= ui->featureListWidget->count()) {
        addEmptyRow();
    }

    // 获取对应行的容器
    QListWidgetItem *item = ui->featureListWidget->item(row);
    QWidget *container = ui->featureListWidget->itemWidget(item);

    if (!container) {
        qWarning() << "[系统界面][特征回放][警告] 创建卡片失败：找不到行容器";
        return;
    }

    // 获取对应的卡片
    QHBoxLayout *hLayout = qobject_cast<QHBoxLayout*>(container->layout());
    if (!hLayout) {
        qWarning() << "[系统界面][特征回放][警告] 创建卡片失败：找不到水平布局";
        return;
    }

    QWidget *card = hLayout->itemAt(col)->widget();
    if (!card) {
        qWarning() << "[系统界面][特征回放][警告] 创建卡片失败：找不到卡片控件";
        return;
    }

    // 设置对象名称（在任何情况下优先设置，方便调试识别）
    card->setObjectName("FeatureCard_" + flowId);

    // 检查是否已有 iconLabel（通过 objectName 查找）
    QLabel *iconLabel = card->findChild<QLabel*>("featureIconLabel");
    if (!iconLabel) {
        // 创建卡片内容布局（仅当卡片为空时）
        QVBoxLayout *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(10, 10, 10, 10);
        cardLayout->setSpacing(5);

        // 设置卡片鼠标形状为手型
        card->setCursor(Qt::PointingHandCursor);

        // 缩略图（显示占位图）
        iconLabel = new QLabel();
        iconLabel->setObjectName("featureIconLabel");  // 设置 objectName 以便后续查找
        iconLabel->setFixedSize(320, 220);
        iconLabel->setAlignment(Qt::AlignCenter);
        iconLabel->setStyleSheet("QLabel {"
                                 "background-color: #E8F6F3;"
                                 "border-radius: 8px;"
                                 "}");
        // 设置鼠标穿透，让点击事件传递给父控件 card
        iconLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

        // 显示占位图
        QImage placeholder = getPlaceholderImage();
        QPixmap scaledPixmap = QPixmap::fromImage(placeholder).scaled(
            iconLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation
        );
        iconLabel->setPixmap(scaledPixmap);

        // 保存属性（flowId、图片、时间）
        card->setProperty("featureImageId", flowId);
        card->setProperty("featureImage", QVariant::fromValue<QImage>(placeholder.copy()));
        card->setProperty("featureTime", time);  // 关键：设置时间属性供双击跳转使用

        // 时间戳标签
        QLabel *timeLabel = new QLabel(time);
        timeLabel->setFont(QFont("Arial", 10));
        timeLabel->setStyleSheet("color: #7F8C8D;");
        timeLabel->setAlignment(Qt::AlignBottom);
        // 设置鼠标穿透，让点击事件传递给父控件 card
        timeLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

        cardLayout->addWidget(iconLabel);
        cardLayout->addWidget(timeLabel);
        cardLayout->addStretch();

        // 安装事件过滤器
        card->installEventFilter(this);

        qDebug() << "[系统界面][特征回放][信息] 创建占位卡片成功，flowId:" << flowId << "time:" << time;
    } else {
        // 卡片已存在，仅更新属性
        card->setProperty("featureImageId", flowId);
        card->setProperty("featureTime", time);  // 更新时间属性
        // 不要重新设置 featureImage，避免覆盖已下载的真实图片
        // 确保已有卡片也设置鼠标形状
        card->setCursor(Qt::PointingHandCursor);

        qDebug() << "[系统界面][特征回放][信息] 更新占位卡片属性，flowId:" << flowId << "time:" << time;
    }
}

QImage FeatureRecordWindow::getPlaceholderImage()
{
    // 创建简单的占位图（浅蓝色背景 + "加载中"文字）
    QImage placeholder(320, 220, QImage::Format_RGB888);
    placeholder.fill(QColor(224, 246, 243));  // #E0F6F3

    QPainter painter(&placeholder);
    painter.setPen(QColor(127, 140, 141));
    painter.setFont(QFont("Arial", 14));
    painter.drawText(placeholder.rect(), Qt::AlignCenter, "加载中...");

    return placeholder;
}

void FeatureRecordWindow::onLoadMoreClicked()
{
    if (userId_ <= 0) {
        return;
    }

    // 防止重复请求：如果正在加载，直接返回
    if (isLoading_) {
        return;
    }

    if (loadedCount_ >= totalRecords_) {
        statusLabel_->setText("已加载全部数据");
        btnLoadMore_->setVisible(false);
        return;
    }

    // 设置加载状态锁
    isLoading_ = true;

    // 禁用按钮并提供视觉反馈
    btnLoadMore_->setEnabled(false);
    btnLoadMore_->setText("加载中...");

    // 加载更多（每次加载 3 条）
    requestFeatureImageList(loadedCount_, 3);
}

void FeatureRecordWindow::onFeatureImageListRespReceived(const ProtocolBody::GetFeatureImageListRespHeader& header,
                                                         const std::vector<ProtocolBody::FeatureImageItem>& items)
{
    // 无论成功或失败，都要重置状态锁并恢复按钮状态
    bool success = false;

    if (header.result != 1) {
        statusLabel_->setText("获取特征图片列表失败");
        statusLabel_->setVisible(true);
        qWarning() << "[系统界面][特征回放][错误] 获取特征图片列表失败，result:" << header.result;
    } else if (header.count == 0) {
        statusLabel_->setText("暂无特征图片");
        statusLabel_->setVisible(true);
        btnLoadMore_->setVisible(false);
    } else {
        // 成功获取数据
        success = true;

        // 更新总记录数
        totalRecords_ = header.total;
        loadedCount_ += header.count;

        // 清空状态提示
        statusLabel_->setVisible(false);

        // 为每个 item 创建占位卡片
        int startIndex = loadedCount_ - header.count;  // 本次添加的起始索引
        for (int i = 0; i < header.count; ++i) {
            const auto& item = items[i];
            QString flowId = QString::fromUtf8(item.update_flowid, 23).trimmed();
            QString time = QString::fromUtf8(item.created_at, 19).trimmed();

            int currentIndex = startIndex + i;
            int row = currentIndex / 3;
            int col = currentIndex % 3;

            createPlaceholderCard(flowId, time, row, col);

            // 异步请求图片数据（2004）
            requestFeatureImage(flowId);
        }

        // 更新"加载更多"按钮状态
        btnLoadMore_->setVisible(loadedCount_ < totalRecords_);
        if (loadedCount_ >= totalRecords_) {
            statusLabel_->setText("已加载全部数据");
            statusLabel_->setVisible(true);
        } else {
            statusLabel_->setText(QString("已加载 %1 / %2").arg(loadedCount_).arg(totalRecords_));
            statusLabel_->setVisible(true);
        }

        qDebug() << "[系统界面][特征回放][信息] 收到特征图片列表，本次" << header.count << "条，总计" << totalRecords_ << "条";
    }

    // 重置状态锁
    isLoading_ = false;

    // 恢复按钮状态
    if (success && loadedCount_ < totalRecords_) {
        btnLoadMore_->setEnabled(true);
        btnLoadMore_->setText("加载更多");
    } else {
        btnLoadMore_->setEnabled(false);
    }
}

void FeatureRecordWindow::onFeatureImageRespReceived(uint32_t transId,
                                                       const ProtocolBody::GetFeatureImageRespFixed& header,
                                                       const std::vector<uint8_t>& imageData)
{
    if (header.result != 1) {
        qWarning() << "[系统界面][特征回放][错误] 获取特征图片失败，result:" << header.result
                   << "img_len:" << header.img_len << "trans_id:" << transId;
        return;
    }

    // 检查 img_len 是否有效
    if (header.img_len == 0 || imageData.empty()) {
        qWarning() << "[系统界面][特征回放][错误] 图片数据为空，img_len:" << header.img_len
                   << "imageData.size:" << imageData.size() << "trans_id:" << transId;
        return;
    }

    // 从映射表中获取对应的 flowId（take 会自动移除）
    QString flowId = m_transToFlowId.take(transId);
    if (flowId.isEmpty()) {
        qWarning() << "[系统界面][特征回放][错误] 收到图片响应但没有匹配的 trans_id:" << transId;
        return;
    }

    // 加载图片数据
    QImage image;
    if (!image.loadFromData(imageData.data(), static_cast<int>(imageData.size()))) {
        qWarning() << "[系统界面][特征回放][错误] 图片加载失败，flowId:" << flowId;
        return;
    }

    // 更新对应卡片的图片
    updateCardImage(flowId, image);

    qDebug() << "[系统界面][特征回放][信息] 图片下载完成，flowId:" << flowId << "trans_id:" << transId << "大小:" << imageData.size() << "字节";
}
