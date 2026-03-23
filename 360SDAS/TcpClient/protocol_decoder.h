#ifndef PROTOCOL_DECODER_H
#define PROTOCOL_DECODER_H

#include <QObject>
#include <QByteArray>
#include <QMutex>
#include <QWaitCondition>
#include <QMap>
#include <QVector>
#include <QTimer>
#include <vector>
#include <cstdint>
#include "protocol_share.h"
#include "protocol_body.h"

// 使用类型别名简化引用
using DecodedPacket = ProtocolShared::DecodedPacket;

// 分片缓存条目
struct FragmentCacheEntry {
    uint8_t packet_sum;                      // 分片总数
    QVector<QByteArray> fragments;           // 分片数据（按序号存储）
    qint64 timestamp;                       // 接收时间戳（用于超时清理）
};

class ProtocolDecoder : public QObject
{
    Q_OBJECT
public:
    static ProtocolDecoder* getInstance();

    // 解析接收到的数据
    // 返回：true=解析成功，false=解析失败
    bool decode(const QByteArray& data, DecodedPacket& outPacket);

    // 组装请求数据包（支持自动分片）
    // 返回：单个包或多个分片包的列表
    // trans_id: 可选参数，如果传入 0 则自动生成，否则使用传入的值
    QVector<QByteArray> encode(const char* func_id, const void* body, size_t body_size, uint32_t trans_id = 0);

    // 辅助函数：网络字节序转换
    static uint32_t hostToNetwork32(uint32_t value);
    static uint32_t networkToHost32(uint32_t value);
    static uint16_t hostToNetwork16(uint16_t value);
    static uint16_t networkToHost16(uint16_t value);

    // 辅助函数：计算 CRC32
    static uint32_t calculateCRC32(const uint8_t* data, size_t len);

    // CRC 校验函数
    static bool verifyCRC(const uint8_t* packet, size_t packet_size);

    // 辅助函数：比较 func_id
    static bool compareFuncId(const char* funcId, const char* expected);

    // 生成唯一交易号（持久化单增）
    static uint32_t generateTransId();
    static void saveTransId();

signals:
    // 解析后的数据包信号（根据 func_id 分发）
    void heartbeatRespReceived(const ProtocolBody::HeartbeatResp& resp);
    void loginRespReceived(const ProtocolBody::LoginResp& resp);
    void registerRespReceived(const ProtocolBody::RegisterResp& resp);
    void sendSmsCodeRespReceived(const ProtocolBody::SendSmsCodeResp& resp);
    void uploadFeatureRespReceived(const ProtocolBody::UploadFeatureResp& resp);
    void getPlayRecordRespReceived(const ProtocolBody::GetPlayRecordResp& resp);
    void getFeatureImageListRespReceived(const ProtocolBody::GetFeatureImageListRespHeader& header, const std::vector<ProtocolBody::FeatureImageItem>& items);
    void getFeatureImageRespReceived(uint32_t transId, const ProtocolBody::GetFeatureImageRespFixed& header, const std::vector<uint8_t>& imageData);
    void uploadPlayInfoRespReceived(const ProtocolBody::UploadPlayInfoResp& resp);
    void uploadVideoMetaRespReceived(const ProtocolBody::UploadVideoMetaResp& resp);
    void getVideoListRespReceived(const ProtocolBody::GetVideoListRespHeader& header, const std::vector<ProtocolBody::VideoItem>& items);
    void deleteVideoRespReceived(const ProtocolBody::DeleteVideoResp& resp);

    // 错误信号
    void decodeError(const QString& error);

private:
    // 内部解析函数
    bool parseHeader(const uint8_t* data, size_t len, ProtocolShared::PacketHeader& header);
    bool parseTail(const uint8_t* data, size_t len, ProtocolShared::PacketTailFixed& tail);
    bool parseBody(const char* func_id, const std::vector<uint8_t>& body, DecodedPacket& outPacket);

    // 分片重装
    bool assembleFragment(const ProtocolShared::PacketHeader& header, const std::vector<uint8_t>& fragment_body,
                         DecodedPacket& outPacket);

    // 超时清理分片缓存
    void cleanupFragmentCache();

    // 编码单个数据包（内部函数）
    QByteArray encodePacket(const char* func_id, const void* body, size_t body_size,
                            uint8_t packet_seq, uint8_t packet_sum, uint32_t trans_id);

    static uint32_t currentTransId_;

    // 分片缓存管理
    QMap<uint32_t, FragmentCacheEntry> fragmentCache_;  // trans_id -> 缓存条目
    QMutex fragmentMutex_;                               // 缓存互斥锁
    QTimer* cleanupTimer_;                                // 超时清理定时器

    static constexpr qint64 kFragmentTimeoutMs = 30000;  // 分片缓存超时时间：30秒

private:
    static ProtocolDecoder* instance;
    ProtocolDecoder(QObject *parent = nullptr);
    ~ProtocolDecoder();

    // --- GC 机制 ---
    class Garbo {
    public:
        ~Garbo() {
            if (ProtocolDecoder::instance) {
                delete ProtocolDecoder::instance;
                ProtocolDecoder::instance = nullptr;
            }
        }
    };
    static Garbo garbo;
    // --- GC 机制结束 ---
};

#endif // PROTOCOL_DECODER_H
