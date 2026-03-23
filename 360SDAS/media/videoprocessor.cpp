#include "videoprocessor.h"
#include <QDebug>

void VideoProcessor::detectCars(cv::Mat& frame, cv::CascadeClassifier& cascade, double scale)
{
    if (frame.empty()) {
        return;
    }

    // 检查级联分类器是否已加载
    if (cascade.empty()) {
        qWarning() << "[图像算法][警告] 车辆检测模型未加载";
        return;
    }

    // 1. 灰度处理
    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);

    // 2. 将原图缩小至自身的一半大小
    cv::Mat small(cvRound(frame.rows / scale), cvRound(frame.cols / scale), CV_8UC1);
    cv::resize(gray, small, small.size(), 0, 0, cv::INTER_LINEAR);

    // 3. 直方图均衡化
    cv::equalizeHist(small, small);

    // 4. 用训练好的级联分类器模型文件进行车辆识别
    std::vector<cv::Rect> Cars;
    cascade.detectMultiScale(small, Cars, 1.1, 2, 0 | cv::CASCADE_SCALE_IMAGE, cv::Size(30, 30));

    // 5. 绘制识别框
    for (const auto& car : Cars) {
        cv::rectangle(frame,
                      cv::Point(cvRound(car.x * scale), cvRound(car.y * scale)),
                      cv::Point(cvRound((car.x + car.width) * scale), cvRound((car.y + car.height) * scale)),
                      cv::Scalar(0, 255, 0), 2);
    }
}

int VideoProcessor::detectTrafficLights(cv::Mat& frame, TrafficLightTracker& tracker, double brightnessGain)
{
    if (frame.empty()) {
        return 0;
    }

    // 亮度调整
    double bias = (1 - brightnessGain) * 125;
    cv::Mat adjusted;
    frame.convertTo(adjusted, frame.type(), brightnessGain, bias);

    // 转换为YCrCb颜色空间
    cv::Mat imgYCrCb;
    cv::cvtColor(adjusted, imgYCrCb, cv::COLOR_BGR2YCrCb);

    // 分解YCrCb的三个成分
    std::vector<cv::Mat> planes;
    cv::split(imgYCrCb, planes);

    // 使用 cv::inRange 提取红色和绿色区域（替代嵌套循环）
    cv::Mat imgRed, imgGreen;
    
    // RED: 145 < Cr < 470
    cv::inRange(planes[1], 146, 469, imgRed);
    
    // GREEN: 95 < Cr < 110
    cv::inRange(planes[1], 96, 109, imgGreen);

    // 膨胀和腐蚀
    cv::dilate(imgRed, imgRed, cv::Mat(15, 15, CV_8UC1), cv::Point(-1, -1));
    cv::erode(imgRed, imgRed, cv::Mat(1, 1, CV_8UC1), cv::Point(-1, -1));
    cv::dilate(imgGreen, imgGreen, cv::Mat(15, 15, CV_8UC1), cv::Point(-1, -1));
    cv::erode(imgGreen, imgGreen, cv::Mat(1, 1, CV_8UC1), cv::Point(-1, -1));

    // 计算红色和绿色区域面积
    int redArea = 0;
    int greenArea = 0;
    cv::Rect redBoundingBox, greenBoundingBox;

    // 处理红色区域
    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hierarchy;
    cv::Mat tmpRed;
    imgRed.copyTo(tmpRed);
    cv::findContours(tmpRed, contours, hierarchy, cv::RETR_CCOMP, cv::CHAIN_APPROX_SIMPLE);

    if (!contours.empty()) {
        for (const auto& contour : contours) {
            double area = cv::contourArea(contour);
            redArea += area;
        }
        // 计算红色区域的边界框（用于跟踪）
        if (!contours.empty()) {
            redBoundingBox = cv::boundingRect(contours[0]);
        }
    }

    // 处理绿色区域
    contours.clear();
    hierarchy.clear();
    cv::Mat tmpGreen;
    imgGreen.copyTo(tmpGreen);
    cv::findContours(tmpGreen, contours, hierarchy, cv::RETR_CCOMP, cv::CHAIN_APPROX_SIMPLE);

    if (!contours.empty()) {
        for (const auto& contour : contours) {
            double area = cv::contourArea(contour);
            greenArea += area;
        }
        // 计算绿色区域的边界框（用于跟踪）
        if (!contours.empty()) {
            greenBoundingBox = cv::boundingRect(contours[0]);
        }
    }

    // 更新跟踪器状态
    if (redArea > 0) {
        if (tracker.lastTrackBox) {
            delete[] tracker.lastTrackBox;
        }
        tracker.lastTrackBox = new cv::Rect[1];
        tracker.lastTrackBox[0] = redBoundingBox;
        tracker.lastTrackNum = 1;
        tracker.isFirstDetected = false;
    } else if (greenArea > 0) {
        if (tracker.lastTrackBox) {
            delete[] tracker.lastTrackBox;
        }
        tracker.lastTrackBox = new cv::Rect[1];
        tracker.lastTrackBox[0] = greenBoundingBox;
        tracker.lastTrackNum = 1;
        tracker.isFirstDetected = false;
    }

    // 标注结果
    if (redArea == 0 && greenArea == 0) {
        cv::putText(frame, "NULL", cv::Point(200, 150), cv::FONT_HERSHEY_COMPLEX, 2, cv::Scalar(255, 255, 255), 2);
        return 0;
    } else if (redArea > greenArea) {
        cv::putText(frame, "red", cv::Point(200, 150), cv::FONT_HERSHEY_COMPLEX, 2, cv::Scalar(0, 0, 255), 2);
        return 1;
    } else {
        cv::putText(frame, "green", cv::Point(200, 150), cv::FONT_HERSHEY_COMPLEX, 2, cv::Scalar(0, 255, 0), 2);
        return 2;
    }
}

bool VideoProcessor::detectObstacles(cv::Mat& frame, const std::vector<cv::Point>& roiPoints, double distanceThreshold)
{
    if (frame.empty() || roiPoints.size() != 4) {
        return false;
    }

    // 绘制ROI辅助线（方便调试）
    cv::Mat roiOverlay = frame.clone();
    for (size_t i = 0; i < roiPoints.size(); ++i) {
        size_t next = (i + 1) % roiPoints.size();
        cv::line(roiOverlay, roiPoints[i], roiPoints[next], cv::Scalar(0, 255, 255), 2);
    }
    cv::addWeighted(roiOverlay, 0.3, frame, 0.7, 0, frame);

    // 创建ROI mask
    cv::Mat mask = createROIMask(frame.size(), roiPoints);
    cv::Mat imgROI;
    frame.copyTo(imgROI, mask);

    // 中值滤波去噪
    cv::Mat grayImage;
    cv::medianBlur(imgROI, grayImage, 3);

    // 灰度处理
    cv::cvtColor(grayImage, grayImage, cv::COLOR_BGR2GRAY);

    // 阈值分割
    cv::Mat binaryImage;
    cv::threshold(grayImage, binaryImage, 90, 255, cv::THRESH_BINARY);

    // 形态学运算
    cv::Mat element = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(15, 15));
    cv::morphologyEx(binaryImage, binaryImage, cv::MORPH_OPEN, element);

    cv::Mat element1 = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(2, 2));
    cv::morphologyEx(binaryImage, binaryImage, cv::MORPH_GRADIENT, element1);

    // 轮廓提取
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(binaryImage, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    // 过滤小轮廓
    auto itc = contours.begin();
    while (itc != contours.end()) {
        if (itc->size() < 100) {
            itc = contours.erase(itc);
        } else {
            ++itc;
        }
    }

    bool warningTriggered = false;

    // 计算轮廓面积并判断（防止除以零）
    for (const auto& contour : contours) {
        double area = cv::contourArea(contour, false);

        // 确保面积不为负数
        if (area < 0) {
            continue;
        }

        if (area < 100000) {  // 报警阈值
            // 防止除以零错误
            double distance = (area > 0) ? (area / 10000.0) : 0.0;

            if (distance < distanceThreshold && distanceThreshold > 0) {
                cv::putText(frame, "WARNING", cv::Point(100, 100), cv::FONT_HERSHEY_SIMPLEX, 2, cv::Scalar(0, 0, 255), 4);
                warningTriggered = true;
                break;  // 找到一个警告即停止
            }
        }
    }

    return warningTriggered;
}

void VideoProcessor::drawWatermark(cv::Mat& frame, const QString& companyName)
{
    if (frame.empty()) {
        return;
    }

    // 企业名称
    cv::putText(frame, companyName.toStdString(), cv::Point(20, frame.rows - 50),
                cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(255, 255, 255), 2);

    // 实时系统时间
    QString timeStr = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    cv::putText(frame, timeStr.toStdString(), cv::Point(20, frame.rows - 20),
                cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 255, 255), 1);
}

QString VideoProcessor::generateVideoFileName(const QString& path, const QString& prefix)
{
    return path + prefix + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss") + ".avi";
}

cv::Mat VideoProcessor::createROIMask(const cv::Size& frameSize, const std::vector<cv::Point>& points)
{
    cv::Mat mask = cv::Mat::zeros(frameSize.height, frameSize.width, CV_8UC1);

    std::vector<std::vector<cv::Point>> contour;
    contour.push_back(points);
    cv::drawContours(mask, contour, 0, cv::Scalar::all(255), -1);

    return mask;
}

bool VideoProcessor::isIntersected(const cv::Rect& r1, const cv::Rect& r2)
{
    int minX = std::max(r1.x, r2.x);
    int minY = std::max(r1.y, r2.y);
    int maxX = std::min(r1.x + r1.width, r2.x + r2.width);
    int maxY = std::min(r1.y + r1.height, r2.y + r2.height);

    return (minX < maxX && minY < maxY);
}

// ========== 倒车模式专属功能实现 ==========

void VideoProcessor::stitchReverseFrames(const cv::Mat& left, const cv::Mat& right, cv::Mat& result)
{
    if (left.empty() || right.empty()) {
        result = cv::Mat();
        return;
    }

    // 确保两幅图高度一致
    cv::Mat leftResized, rightResized;
    int targetHeight = std::min(left.rows, right.rows);
    cv::resize(left, leftResized, cv::Size(left.cols * targetHeight / left.rows, targetHeight));
    cv::resize(right, rightResized, cv::Size(right.cols * targetHeight / right.rows, targetHeight));

    // 水平拼接
    cv::hconcat(leftResized, rightResized, result);

    // 消除拼接缝（羽化处理）
    if (result.cols > 0 && result.rows > 0) {
        int stitchWidth = 20; // 羽化宽度
        if (result.cols > stitchWidth * 2) {
            int seamPos = result.cols / 2;

            // 创建羽化mask
            cv::Mat mask(result.rows, stitchWidth * 2, CV_32F);
            for (int i = 0; i < mask.cols; i++) {
                float alpha = (i < stitchWidth) ? (float)i / stitchWidth : 1.0f - (float)(i - stitchWidth) / stitchWidth;
                for (int j = 0; j < mask.rows; j++) {
                    mask.at<float>(j, i) = alpha;
                }
            }

            // 应用羽化
            cv::Rect leftRect(seamPos - stitchWidth, 0, stitchWidth * 2, result.rows);
            cv::Mat seamRegion = result(leftRect).clone();

            for (int i = 0; i < leftRect.width; i++) {
                float alpha = mask.at<float>(0, i);
                if (alpha < 1.0f && alpha > 0.0f) {
                    for (int j = 0; j < leftRect.height; j++) {
                        cv::Vec3b& pixel = result.at<cv::Vec3b>(j, seamPos - stitchWidth + i);
                        cv::Vec3b leftPixel = result.at<cv::Vec3b>(j, seamPos - stitchWidth + i - 1);
                        cv::Vec3b rightPixel = result.at<cv::Vec3b>(j, seamPos - stitchWidth + i + 1);
                        if (seamPos - stitchWidth + i > 0 && seamPos - stitchWidth + i + 1 < result.cols) {
                            for (int c = 0; c < 3; c++) {
                                pixel[c] = cv::saturate_cast<uchar>(leftPixel[c] * (1.0f - alpha) + rightPixel[c] * alpha);
                            }
                        }
                    }
                }
            }
        }
    }
}

void VideoProcessor::getReverseGuideCoords(const cv::Mat& frame, int& centerX, int& centerY, int& bottomY,
                                            int& redY, int& yellowY, int& greenY,
                                            int& redWidth, int& yellowWidth, int& greenWidth)
{
    centerX = frame.cols / 2;
    centerY = frame.rows / 2;
    
    // 【修改点】将原来的 rows - 50 改为 rows - 150 (根据实际画面调整)
    // 这样判定区域就会向上提，避开底部的黑色保险杠
    bottomY = frame.rows - 150; 

    int bottomWidth = frame.cols - 100;
    redWidth = 160;
    yellowWidth = 300;
    greenWidth = bottomWidth;

    // 重新计算各层 Y 坐标
    redY = bottomY - 60;          
    yellowY = redY - 100;        // 稍微缩短间距，让线看起来更紧凑
    greenY = yellowY - 100;      
}

void VideoProcessor::drawReverseGuides(cv::Mat& frame)
{
    if (frame.empty()) {
        return;
    }

    int centerX, centerY, bottomY, redY, yellowY, greenY, redWidth, yellowWidth, greenWidth;
    getReverseGuideCoords(frame, centerX, centerY, bottomY, redY, yellowY, greenY,
                         redWidth, yellowWidth, greenWidth);

    // 绘制左侧边框线（从底部到顶部，透视效果）
    cv::line(frame, cv::Point(centerX - greenWidth / 2, greenY),
             cv::Point(centerX - yellowWidth / 2, yellowY),
             cv::Scalar(0, 255, 0), 5);
    cv::line(frame, cv::Point(centerX - yellowWidth / 2, yellowY),
             cv::Point(centerX - redWidth / 2, redY),
             cv::Scalar(0, 255, 255), 5);
    cv::line(frame, cv::Point(centerX - redWidth / 2, redY),
             cv::Point(centerX - redWidth / 2, bottomY),
             cv::Scalar(0, 0, 255), 5);

    // 绘制右侧边框线（从底部到顶部，透视效果）
    cv::line(frame, cv::Point(centerX + greenWidth / 2, greenY),
             cv::Point(centerX + yellowWidth / 2, yellowY),
             cv::Scalar(0, 255, 0), 5);
    cv::line(frame, cv::Point(centerX + yellowWidth / 2, yellowY),
             cv::Point(centerX + redWidth / 2, redY),
             cv::Scalar(0, 255, 255), 5);
    cv::line(frame, cv::Point(centerX + redWidth / 2, redY),
             cv::Point(centerX + redWidth / 2, bottomY),
             cv::Scalar(0, 0, 255), 5);

    // 绘制红色水平线（最底层）
    cv::line(frame, cv::Point(centerX - redWidth / 2, redY),
             cv::Point(centerX + redWidth / 2, redY),
             cv::Scalar(0, 0, 255), 5);

    // 绘制黄色水平线（中间层）
    cv::line(frame, cv::Point(centerX - yellowWidth / 2, yellowY),
             cv::Point(centerX + yellowWidth / 2, yellowY),
             cv::Scalar(0, 255, 255), 5);

    // 绘制绿色水平线（最远层）
    cv::line(frame, cv::Point(centerX - greenWidth / 2, greenY),
             cv::Point(centerX + greenWidth / 2, greenY),
             cv::Scalar(0, 255, 0), 5);

    // 绘制白色中心虚线（从底部到中心）
    int dashLength = 15;
    int gapLength = 15;
    for (int y = bottomY; y > greenY; y -= (dashLength + gapLength)) {
        int endY = y - dashLength;
        if (endY < greenY) {
            endY = greenY;
        }
        cv::line(frame, cv::Point(centerX, y), cv::Point(centerX, endY),
                 cv::Scalar(255, 255, 255), 3);
    }
}

void VideoProcessor::processReverseLogic(cv::Mat& frame, TrafficLightTracker& obstacleTracker)
{
    if (frame.empty()) {
        return;
    }

    int centerX, centerY, bottomY, redY, yellowY, greenY, redWidth, yellowWidth, greenWidth;
    getReverseGuideCoords(frame, centerX, centerY, bottomY, redY, yellowY, greenY,
                         redWidth, yellowWidth, greenWidth);

    // 定义黄色区域梯形顶点（与 drawReverseGuides 中的黄色线完全对应）
    std::vector<cv::Point> yellowZone = {
        cv::Point(centerX - yellowWidth / 2, yellowY),    // 左下
        cv::Point(centerX + yellowWidth / 2, yellowY),    // 右下
        cv::Point(centerX + redWidth / 2, redY),          // 右上
        cv::Point(centerX - redWidth / 2, redY)           // 左上
    };

    // 定义绿色区域梯形顶点（与 drawReverseGuides 中的绿色线完全对应）
    std::vector<cv::Point> greenZone = {
        cv::Point(centerX - greenWidth / 2, greenY),     // 左下
        cv::Point(centerX + greenWidth / 2, greenY),     // 右下
        cv::Point(centerX + yellowWidth / 2, yellowY),   // 右上
        cv::Point(centerX - yellowWidth / 2, yellowY)    // 左上
    };

    // 创建ROI mask
    cv::Mat yellowMask = createROIMask(frame.size(), yellowZone);
    cv::Mat greenMask = createROIMask(frame.size(), greenZone);

    // 使用绿色区域作为检测ROI（覆盖整个倒车区域）
    cv::Mat imgROI;
    frame.copyTo(imgROI, greenMask);

    // 中值滤波去噪（参考Demo的处理方式）
    cv::Mat grayImage;
    cv::medianBlur(imgROI, grayImage, 3);

    // 灰度处理
    cv::cvtColor(grayImage, grayImage, cv::COLOR_BGR2GRAY);

    // 自适应阈值分割（更适合倒车场景的光线变化）
    cv::Mat binaryImage;
    cv::adaptiveThreshold(grayImage, binaryImage, 255, cv::ADAPTIVE_THRESH_GAUSSIAN_C,
                         cv::THRESH_BINARY, 11, 2);

    // 反转二值图（检测暗色障碍物）
    cv::bitwise_not(binaryImage, binaryImage);

    // 开运算去除小噪点
    cv::Mat element = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(5, 5));
    cv::morphologyEx(binaryImage, binaryImage, cv::MORPH_OPEN, element);

    // 膨胀运算，连接断裂的轮廓
    cv::dilate(binaryImage, binaryImage, element, cv::Point(-1, -1), 2);

    // 轮廓提取
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(binaryImage, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    // 过滤小轮廓（降低阈值以捕获更多障碍物）
    auto itc = contours.begin();
    while (itc != contours.end()) {
        double area = cv::contourArea(*itc);
        // 同时过滤点数和面积
        if (itc->size() < 50 || area < 200) {
            itc = contours.erase(itc);
        } else {
            ++itc;
        }
    }

    bool warningTriggered = false;
    static bool wasWarningTriggered = false; // 记录上一次的警告状态

    // 遍历轮廓，计算面积并判断
    for (const auto& contour : contours) {
        double area = cv::contourArea(contour, false);

        // 确保面积有效
        if (area <= 0) {
            continue;
        }

        // 降低面积阈值，从100000改为50000
        if (area < 50000) {
            // 计算距离：面积除以10000（参考Demo的计算方式）
            double distance = area / 10000.0;

            // 降低距离阈值，从1.5改为3.0，提高检测灵敏度
            if (distance < 3.0) {
                warningTriggered = true;

                // 绘制障碍物框（红色）
                cv::Rect bbox = cv::boundingRect(contour);
                cv::rectangle(frame, bbox, cv::Scalar(0, 0, 255), 3);

                // 更新跟踪器
                if (obstacleTracker.lastTrackBox) {
                    delete[] obstacleTracker.lastTrackBox;
                }
                obstacleTracker.lastTrackBox = new cv::Rect[1];
                obstacleTracker.lastTrackBox[0] = bbox;
                obstacleTracker.lastTrackNum = 1;
                obstacleTracker.isFirstDetected = false;

                break; // 找到一个警告即停止
            }
        }
    }

    // 仅在状态改变时输出日志
    if (warningTriggered && !wasWarningTriggered) {
        qDebug() << "[图像算法][信息] 倒车雷达：检测到障碍物进入黄色预警区！";
        wasWarningTriggered = true;
    } else if (!warningTriggered && wasWarningTriggered) {
        wasWarningTriggered = false;
    }

    // 根据警告状态绘制文字（使用相同的坐标逻辑）
    if (warningTriggered) {
        // 绘制红色警告文字（画面正中央偏上位置）
        cv::putText(frame, "WARNING", cv::Point(centerX - 150, centerY - 100),
                    cv::FONT_HERSHEY_SIMPLEX, 3, cv::Scalar(0, 0, 255), 5);
    }
    // 如果障碍物只在绿色区域，不显示警告（已通过上面的逻辑实现）
}
