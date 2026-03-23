#ifndef VIDEOFILEDAO_H
#define VIDEOFILEDAO_H

#include <QString>
#include <QDateTime>

#include "singledb.h"
#include "model/entity/videofileentity.h"
/**
 * @brief VideoFileDao 视频文件记录表 t_video_file 的数据访问对象
 *
 * 负责：
 * - 插入录像文件记录（路径、时间段、时长、大小、设备 id）
 * - 按日期分页查询录像列表
 * - 根据 id 删除录像记录
 */
class VideoFileDao
{
public:
    explicit VideoFileDao();

    /**
    * @brief insert 插入一条视频记录到 t_video_file
    * @param entity 输入：封装好的录像文件实体（包含路径、时间、大小等）
    * @param outError 输出：失败时返回错误信息（可为空）
    * @return true=插入成功，false=插入失败
    */
    bool insert(const VideoFileEntity &entity, QString *outError = nullptr);

    /**
     * @brief queryByDate 按日期分页查询录像记录
     * @param date 输入：要查询的日期（只按 start_time 的日期部分过滤）
     * @param page 输入：页码（从 1 开始，<=0 时自动纠正为 1）
     * @param pageSize 输入：每页条数（<=0 时自动纠正为 10）
     * @param outList 输出：当前页的录像记录列表
     * @param outTotalCount 输出：该日期下录像记录总条数
     * @param outError 输出：失败时返回错误信息（可为空）
     * @return true=查询成功（包括无数据），false=查询失败
     */
    bool queryByDate(const QDate &date,
                        int page,
                        int pageSize,
                        QVector<VideoFileEntity> &outList,
                        int &outTotalCount,
                        QString *outError = nullptr);
    /**
     * @brief deleteById 根据主键 id 删除一条录像记录
     * @param id 输入：待删除记录的 id（>0）
     * @param outError 输出：失败时返回错误信息（可为空）
     * @return true=删除成功，false=删除失败
     */
    bool deleteById(int id, QString *outError = nullptr);

private:
    QString escapeSqlString(const QString &s) const;
    SingleDB *m_db = nullptr;
};

#endif // VIDEOFILEDAO_H
