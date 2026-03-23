#include "transcoder.h"

Transcoder::Transcoder(const QString &inputFilePath, const QString &outputFilePath)
    : m_inPath(inputFilePath), m_outPath(outputFilePath)
{
    av_register_all();
    avdevice_register_all();
    m_ifmtCtx=avformat_alloc_context();
     //目标视频信息结构体初始化
    m_ofmtCtx=avformat_alloc_context();
}

Transcoder::~Transcoder()
{
}



void Transcoder::initDecode()
{

    int ret = avformat_open_input(&m_ifmtCtx,m_inPath.toUtf8().constData(),nullptr,nullptr);
    if (ret < 0) {
        qDebug() << "avformat_open_input failed, ret =" << ret;
        return ;
    }
    qDebug() << "avformat_open_input success" ;

    //  查找流信息
    ret = avformat_find_stream_info(m_ifmtCtx, nullptr);
    if (ret < 0) {
        qDebug() << "avformat_find_stream_info failed, ret =" << ret;
        return ;
    }
    qDebug() << "avformat_find_stream_info success";
    //找到视频流
    m_videoIndex = -1;
    for (unsigned int i = 0; i < m_ifmtCtx->nb_streams; ++i) {
        AVStream *st = m_ifmtCtx->streams[i];
        if (st->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            m_videoIndex = static_cast<int>(i);
            m_inVideo = st;
            break;
        }
    }

    if (m_videoIndex < 0 || !m_inVideo) {
        qDebug() << "no video stream found in input file";
        return ;
    }

    qDebug() << "video stream found in input file";
}

void Transcoder::initEncode()
{
    if (!m_ifmtCtx || !m_inVideo) {
        qDebug() << "[initEncode] input not inited";
        return ;
    }

    // 1) 猜测输出格式
    AVOutputFormat *ofmt = av_guess_format(nullptr,m_outPath.toUtf8().constData(), nullptr);
    if (!ofmt) {
        qDebug() << "av_guess_format failed for" << m_outPath;
        return ;
    }

    // 2) 分配输出上下文
    int ret = avformat_alloc_output_context2(&m_ofmtCtx,ofmt,nullptr, m_outPath.toUtf8().constData());
    if (ret < 0 || !m_ofmtCtx) {
        qDebug() << "avformat_alloc_output_context2 failed, ret =" << ret;
        return ;
    }

    // 3) 打开输出文件流
    ret = avio_open(&m_ofmtCtx->pb,m_outPath.toUtf8().constData(),AVIO_FLAG_WRITE);
    if (ret < 0) {
        qDebug() << "avio_open failed, ret =" << ret;
        return ;
    }
    qDebug() << "avio_open success";
    // 4) 新建视频流
    m_outVideo = avformat_new_stream(m_ofmtCtx, nullptr);
    if (!m_outVideo) {
        qDebug() << "avformat_new_stream failed";
        return ;
    }
    qDebug() << "avformat_new_stream success";
    // 5) avcodec_parameters_copy 拷贝参数
    ret = avcodec_parameters_copy(m_outVideo->codecpar,  m_ifmtCtx->streams[m_videoIndex]->codecpar);
    if (ret < 0) {
        qDebug() << "avcodec_parameters_copy failed, ret =" << ret;
        return ;
    }
     m_outVideo->codecpar->codec_tag=0;

    // 6) 写文件头
    ret = avformat_write_header(m_ofmtCtx, nullptr);
    if (ret < 0) {
        qDebug() << "avformat_write_header failed, ret =" << ret;
        return ;
    }

    qDebug() << "avformat_write_header success";
}



bool Transcoder::transcode()
{
    int framecount=0;

    m_pkt=(AVPacket*)malloc(sizeof (AVPacket));
    while(av_read_frame(m_ifmtCtx,m_pkt)==0)
    {
        if (m_pkt-> stream_index == m_videoIndex) {

            framecount++;
            if(m_pkt->pts==AV_NOPTS_VALUE){
                AVRational time_base1=m_ifmtCtx->streams[m_videoIndex]->time_base;
                int64_t duration=(double)AV_TIME_BASE/
                        av_q2d(m_ifmtCtx->streams[m_videoIndex]->r_frame_rate);
                m_pkt->pts=(double)(framecount*duration)/
                 (double)(av_q2d(time_base1)*AV_TIME_BASE);
                 //解码时间基=显示时间基：
                m_pkt->dts=m_pkt->pts;
                 //
                 m_pkt->duration=duration/(double)(av_q2d(time_base1)*AV_TIME_BASE);
            }
            //有设置的情况下：显示时间基大于解码时间基不做处理
            else if(m_pkt->pts<m_pkt->dts)
             {
             continue;
             }
             //时间基的转换：参数1：要换算的值；参数2：原来的时间基，参数3：现在 的时间基
            //参数4：换算的规则
            //显示时间基的转化
            m_pkt->pts=av_rescale_q_rnd(m_pkt->pts,
                                         m_ifmtCtx->streams[m_videoIndex]->time_base,
                                         m_outVideo->time_base,
                                         (AVRounding)(AV_ROUND_INF|AV_ROUND_PASS_MINMAX));

            m_pkt->dts=av_rescale_q_rnd(m_pkt->dts,
                                        m_ifmtCtx->streams[m_videoIndex]->time_base,
                                        m_outVideo->time_base,
                                        (AVRounding)(AV_ROUND_INF|AV_ROUND_PASS_MINMAX));

            m_pkt->duration=av_rescale_q(m_pkt->duration,
                                         m_ifmtCtx->streams[m_videoIndex]->time_base,
                                         m_outVideo->time_base);
            m_pkt->pos=-1;
            m_pkt->flags|=AV_PKT_FLAG_KEY;
            m_pkt->stream_index=0;
             //写入数据到输出视频信息结构体汇总
            av_interleaved_write_frame(m_ofmtCtx,m_pkt);
        }

         av_packet_unref(m_pkt);
    }
    //写入尾巴帧
    av_write_trailer(m_ofmtCtx);
    if (m_ofmtCtx) {
        if (m_ofmtCtx->pb) {
            avio_closep(&m_ofmtCtx->pb);
        }
        avformat_free_context(m_ofmtCtx);
        m_ofmtCtx = nullptr;
    }

    if (m_ifmtCtx) {
        avformat_close_input(&m_ifmtCtx);
    }

    qDebug() << "[transcode] done, frames =" << framecount;
    if(framecount==0)
    {
        return false;
    }
    return true;
}
