#include "encodetoh264.h"
#include <QDateTime>
#include <QCoreApplication>
#include <QDir>
EncodeToH264::EncodeToH264()
{
    av_register_all();
    pkt=av_packet_alloc();
    pkt_index=0;
    fileOutputPath=nullptr;
}

void EncodeToH264::setHY(int w, int h)
{

    this->w = w;
    this->h = h;
}


void EncodeToH264::prepareEncode()
{
    pFormatContext = avformat_alloc_context();
    // 1. 先决定最终的文件名（含路径）
    QString filename;
//    qDebug()<<"EncodeToH264::prepareEncode"<<fileOutputPath;
    if (!fileOutputPath.isEmpty()) {
        // 外部已经指定了完整路径
        filename = fileOutputPath;
    } else {
        // 没有指定，就用一个默认目录（比如 bin/videos）
        QString dirPath = QCoreApplication::applicationDirPath() + "/videos";
        QDir dir(dirPath);
        if (!dir.exists()) {
            dir.mkpath(".");
        }
        QString baseName = QDateTime::currentDateTime().toString("yyyyMMddhhmmss");
        filename = dir.absoluteFilePath(baseName + ".h264");
        fileOutputPath = filename;   // 记一下真实输出路径
    }
//    QString filename = QString("../fileOut/%1.h264").arg(QDateTime::currentDateTime().toString("yyyyMMddhhmmss"));

    //1. 猜测合适的封装格式
    outputformat = av_guess_format(nullptr, filename.toUtf8(), nullptr);
    if (nullptr == outputformat)
    {
        qDebug() << "av_guess_format fail";
        return;
    }

//    qDebug() << "av_guess_format success";

    // 2. 为封装格式上下文结构体设置输出格式
    pFormatContext->oformat = outputformat;

    // 3. 打开视频文件流，不存在就新建
    // AVIOContext**输入输出结构体指针的地址 视频名称 打开方式
    int res = avio_open(&pFormatContext->pb, filename.toUtf8(), AVIO_FLAG_WRITE);
    if (res < 0)
    {
        qDebug() << "avio_open fail";
        return;
    }

//    qDebug() << "avio_open success";

    // 4. 新建视频流
    newStream = avformat_new_stream(pFormatContext, nullptr);
    if (nullptr == newStream)
    {
        qDebug() << "avformat_new_stream fail";
        return;
    }

//    qDebug() << "avformat_new_stream success";

    pCodecContext = newStream->codec;
    // 编码准备
    pCodecContext->width = w;     //这个宽是解码器获取的宽--变量
    pCodecContext->height = h;
    pCodecContext->time_base = {1,25};  //帧率1s播放25帧
    pCodecContext->bit_rate = 400000;   //码率
    pCodecContext->framerate = {25,1};  //帧率
    pCodecContext->gop_size = 10;       //1组10帧
    //-----------影响清晰度
    pCodecContext->qmax = 51;                //
    pCodecContext->qmin = 10;
    pCodecContext->max_b_frames = 0;         //没有B帧  I红  P蓝 B绿
    pCodecContext->pix_fmt = AV_PIX_FMT_YUV420P; //编码器格式
    pCodecContext->codec_type = AVMEDIA_TYPE_VIDEO;  //设置为视频流
    pCodecContext->codec_id = outputformat->video_codec;//编码器id

    // 5.查找编码器
    encoder = avcodec_find_encoder(pCodecContext->codec_id);
    if (nullptr == encoder)
    {
        qDebug() << "avcodec_find_encoder fail";
        return;
    }
//    qDebug() << "avcodec_find_encoder success";

    // 6. 打开编码器
    res = avcodec_open2(pCodecContext, encoder, nullptr);
    if (res != 0)
    {
        qDebug() << "avcodec_open2 encoder fail";
        return;
    }
//    qDebug() << "avcodec_open2 encoder success";

    // 7. 写入头部信息
    res = avformat_write_header(pFormatContext, nullptr);
    if (res < 0)
    {
        qDebug() << "avformat_write_header fail";
    }
//    qDebug() << "avformat_write_header success";
}

void EncodeToH264::encodeFrame(AVFrame *YUVFrame)
{
    int res =avcodec_send_frame(pCodecContext,YUVFrame);

    if(res !=0)
    {
        qDebug()<<"avcodec_send_frame fail";
        return;
    }
//    qDebug()<<"avcodec_send_frame success";
    while (res>=0) {
//        pkt->pts=pkt_index++;
        res=avcodec_receive_packet(pCodecContext,this->pkt);
        if(res==AVERROR(EAGAIN)||res == AVERROR_EOF)
        {
            break;
        }
        res = av_interleaved_write_frame(pFormatContext,this->pkt);
//        if(res== 0)
//        {
//            qDebug()<<"write_frame success"<<this->pkt_index;
//        }
    }
}

void EncodeToH264::wirteTailer()
{
    av_write_trailer(pFormatContext);
    avio_close(pFormatContext->pb);
    avformat_free_context(pFormatContext);
//    qDebug()<<"av_write_trailer success"<<this->pkt_index;
}

QString EncodeToH264::getFileOutputPath() const
{
    return fileOutputPath;
}

void EncodeToH264::setFileOutputPath(const QString &value)
{
    fileOutputPath = value;
}


void EncodeToH264::flush()
{
    int res = avcodec_send_frame(pCodecContext, nullptr);
    if (res < 0) {
        return;
    }

    while (res >= 0) {
        res = avcodec_receive_packet(pCodecContext, this->pkt);
        if (res == AVERROR(EAGAIN) || res == AVERROR_EOF) {
            break;
        }
        av_interleaved_write_frame(pFormatContext, this->pkt);
        av_packet_unref(this->pkt);
    }
}

