#ifndef VIDEOPROCESSOR_H
#define VIDEOPROCESSOR_H

#include <opencv2/opencv.hpp>
#include <QString>
#include <QDateTime>

// 红绿灯跟踪状态
struct TrafficLightTracker {
    bool isFirstDetected;
    cv::Rect* lastTrackBox;
    int lastTrackNum;

    TrafficLightTracker() : isFirstDetected(true), lastTrackBox(nullptr), lastTrackNum(0) {}
    ~TrafficLightTracker() { if (lastTrackBox) delete[] lastTrackBox; }
};

class VideoProcessor
{
public:
    /**
     * @brief 车辆检测
     * @param frame 输入/输出帧（绘制绿色矩形框）
     * @param cascade 级联分类器
     * @param scale 缩放比例
     */
    static void detectCars(cv::Mat& frame, cv::CascadeClassifier& cascade, double scale = 2.0);

    /**
     * @brief 红绿灯检测
     * @param frame 输入/输出帧（标注 "red"/"green"/"NULL"）
     * @param tracker 跟踪器状态（持久化）
     * @param brightnessGain 亮度增益（默认0.3）
     * @return 检测结果：0=无，1=红色，2=绿色
     */
    static int detectTrafficLights(cv::Mat& frame, TrafficLightTracker& tracker, double brightnessGain = 0.3);

    /**
     * @brief 车距与障碍物预警
     * @param frame 输入/输出帧（绘制 "WARNING"）
     * @param roiPoints ROI区域坐标（4个点）
     * @param distanceThreshold 距离阈值（默认1.5米）
     * @return 是否触发预警
     */
    static bool detectObstacles(cv::Mat& frame, const std::vector<cv::Point>& roiPoints, double distanceThreshold = 1.5);

    /**
     * @brief 水印叠加
     * @param frame 输入/输出帧
     * @param companyName 企业名称
     */
    static void drawWatermark(cv::Mat& frame, const QString& companyName = "jin33::360SDAS");

    /**
     * @brief 生成录像文件名
     * @param path 存储路径（如 "RecordSave/DriveModel/"）
     * @param prefix 前缀
     * @return 完整文件路径
     */
    static QString generateVideoFileName(const QString& path, const QString& prefix = "recording_");

    /**
     * @brief 创建梯形ROI mask
     * @param frameSize 帧大小
     * @param points 梯形4个顶点
     * @return mask
     */
    static cv::Mat createROIMask(const cv::Size& frameSize, const std::vector<cv::Point>& points);

    /**
     * @brief 检测两个矩形是否相交
     * @param r1 矩形1
     * @param r2 矩形2
     * @return 是否相交
     */
    static bool isIntersected(const cv::Rect& r1, const cv::Rect& r2);

    // ========== 倒车模式专属功能 ==========

    /**
     * @brief 两路画面拼接（消除缝隙）
     * @param left 左侧画面
     * @param right 右侧画面
     * @param result 输出拼接后的画面
     */
    static void stitchReverseFrames(const cv::Mat& left, const cv::Mat& right, cv::Mat& result);

    /**
     * @brief 绘制倒车三色辅助线
     * @param frame 输入/输出帧
     */
    static void drawReverseGuides(cv::Mat& frame);

    /**
     * @brief 倒车区域报警逻辑
     * @param frame 输入/输出帧
     * @param obstacleTracker 障碍物跟踪器状态（持久化）
     */
    static void processReverseLogic(cv::Mat& frame, TrafficLightTracker& obstacleTracker);

private:
    /**
     * @brief 获取倒车辅助线坐标参数
     * @param frame 输入帧
     * @param centerX 输出中心X坐标
     * @param centerY 输出中心Y坐标
     * @param bottomY 输出底部Y坐标
     * @param redY 输出红色线Y坐标
     * @param yellowY 输出黄色线Y坐标
     * @param greenY 输出绿色线Y坐标
     * @param redWidth 输出红色线宽度
     * @param yellowWidth 输出黄色线宽度
     * @param greenWidth 输出绿色线宽度
     */
    static void getReverseGuideCoords(const cv::Mat& frame, int& centerX, int& centerY, int& bottomY,
                                       int& redY, int& yellowY, int& greenY,
                                       int& redWidth, int& yellowWidth, int& greenWidth);
};

#endif // VIDEOPROCESSOR_H
