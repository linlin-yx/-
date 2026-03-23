#include "protocol_decoder.h"
#include <cstring>
#include <QDebug>
#include <arpa/inet.h>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <algorithm>

uint32_t ProtocolDecoder::currentTransId_ = 1;
ProtocolDecoder* ProtocolDecoder::instance = nullptr;
ProtocolDecoder::Garbo ProtocolDecoder::garbo;

ProtocolDecoder::ProtocolDecoder(QObject *parent)
    : QObject(parent), cleanupTimer_(nullptr)
{
    // 从配置文件加载 trans_id
    QFile file("config/add_trans_id.conf");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        uint32_t savedId = in.readLine().toUInt();
        if (savedId > 0) {
            currentTransId_ = savedId;
        }
        file.close();
    }

    // 初始化分片缓存清理定时器（每10秒清理一次）
    cleanupTimer_ = new QTimer(this);
    cleanupTimer_->setInterval(10000);
    connect(cleanupTimer_, &QTimer::timeout, this, &ProtocolDecoder::cleanupFragmentCache);
    cleanupTimer_->start();
}

ProtocolDecoder::~ProtocolDecoder()
{
    saveTransId();
    if (cleanupTimer_) {
        cleanupTimer_->stop();
    }
}

ProtocolDecoder* ProtocolDecoder::getInstance()
{
    if (instance == nullptr) {
        instance = new ProtocolDecoder();
    }
    return instance;
}

bool ProtocolDecoder::decode(const QByteArray& data, DecodedPacket& outPacket)
{
    if (data.size() < static_cast<int>(ProtocolShared::kPacketMinSize)) {
        qWarning() << "[网络通信][调试] 包太短，实际:" << data.size() << "最小:" << ProtocolShared::kPacketMinSize;
        emit decodeError("Packet too short");
        return false;
    }

    const uint8_t* raw = reinterpret_cast<const uint8_t*>(data.constData());
    size_t totalLen = data.size();

    // 解析包头
    ProtocolShared::PacketHeader header;
    if (!parseHeader(raw, totalLen, header)) {
        qWarning() << "[网络通信][调试] 解析包头失败";
        emit decodeError("Invalid header");
        return false;
    }

    // 验证 magic_head
    if (networkToHost16(header.magic_head) != ProtocolShared::kMagicHead) {
        qWarning() << "[网络通信][调试] magic_head无效，实际:" << hex << networkToHost16(header.magic_head)
                   << "期望:" << ProtocolShared::kMagicHead;
        emit decodeError("Invalid magic head");
        return false;
    }

    // 验证包长度
    uint16_t packetSize = networkToHost16(header.access.packet_size);
    if (packetSize > totalLen) {
        qWarning() << "[网络通信][调试] 包长度不完整，packetSize:" << packetSize << "totalLen:" << totalLen;
        emit decodeError("Incomplete packet");
        return false;
    }

    // 提取基本信息
    outPacket.trans_id = networkToHost32(header.access.trans_id);
    outPacket.packet_seq = header.access.packet_seq;
    outPacket.packet_sum = header.access.packet_sum;
    memcpy(outPacket.func_id, header.func_id, ProtocolShared::kFuncIdLen);

    // 提取 body
    size_t headerSize = ProtocolShared::kPacketHeaderSize;
    size_t bodySize = packetSize - headerSize - ProtocolShared::kPacketTailSize;

    if (bodySize > 0) {
        outPacket.body.assign(raw + headerSize, raw + headerSize + bodySize);
    }

    // CRC 校验：校验范围从 offset=2 到 crc32 之前（即 packet_size - 6）
    // 尾部：最后 6 字节 = crc32(4) + magic_tail(2)
    if (!verifyCRC(raw, totalLen)) {
        qWarning() << "[网络通信][调试] CRC校验失败";
        emit decodeError("CRC32 verification failed");
        return false;
    }

    // 解析包尾
    const uint8_t* tailStart = raw + headerSize + bodySize;
    ProtocolShared::PacketTailFixed tail;
    if (!parseTail(tailStart, ProtocolShared::kPacketTailSize, tail)) {
        emit decodeError("Invalid tail");
        return false;
    }

    // 验证 magic_tail
    if (networkToHost16(tail.magic_tail) != ProtocolShared::kMagicTail) {
        qWarning() << "[网络通信][调试] magic_tail无效，实际:" << hex << networkToHost16(tail.magic_tail)
                   << "期望:" << ProtocolShared::kMagicTail;
        emit decodeError("Invalid magic tail");
        return false;
    }

    // 提取错误信息
    memcpy(outPacket.err_code, tail.err_code, ProtocolShared::kErrCodeLen);
    memcpy(outPacket.err_msg, tail.err_msg, ProtocolShared::kErrMsgLen);

    // 检查是否分片包
    if (header.access.packet_sum > 1) {
        qDebug() << "[网络通信][调试] 检测到分片包，分片数:" << header.access.packet_sum
                 << "当前分片:" << header.access.packet_seq
                 << "trans_id:" << outPacket.trans_id;
        // 分片包：进入重装逻辑
        return assembleFragment(header, outPacket.body, outPacket);
    } else {
        qDebug() << "[网络通信][调试] 单包，func_id:" << QByteArray(header.func_id, 4).toHex()
                 << "bodyLen:" << outPacket.body.size();
        // 单包：直接解析 body 并发射信号
        if (!parseBody(header.func_id, outPacket.body, outPacket)) {
            emit decodeError("Failed to parse body");
            return false;
        }
        return true;
    }
}

bool ProtocolDecoder::assembleFragment(const ProtocolShared::PacketHeader& header,
                                        const std::vector<uint8_t>& fragment_body,
                                        DecodedPacket& outPacket)
{
    uint32_t transId = networkToHost32(header.access.trans_id);
    uint8_t packetSeq = header.access.packet_seq;
    uint8_t packetSum = header.access.packet_sum;

    QMutexLocker locker(&fragmentMutex_);

    // 创建或获取缓存条目
    FragmentCacheEntry& entry = fragmentCache_[transId];
    entry.timestamp = QDateTime::currentMSecsSinceEpoch();

    if (entry.packet_sum == 0) {
        // 首个分片：初始化
        entry.packet_sum = packetSum;
        entry.fragments.resize(packetSum);
    } else if (entry.packet_sum != packetSum) {
        // 分片总数不一致，丢弃旧缓存重新开始
        qWarning() << "[网络通信][错误] 分片总数不匹配，trans_id:" << transId;
        entry.packet_sum = packetSum;
        entry.fragments.clear();
        entry.fragments.resize(packetSum);
    }       

    // 只存储 fragment_body（纯净缓存）
    entry.fragments[packetSeq - 1] = QByteArray(
        reinterpret_cast<const char*>(fragment_body.data()),
        fragment_body.size()
    );

    // 检查是否收集完所有分片
    bool allReceived = true;
    for (int i = 0; i < entry.packet_sum; ++i) {
        if (entry.fragments[i].isEmpty()) {
            allReceived = false;
            break;
        }
    }

    if (!allReceived) {
        qDebug() << "[网络通信][信息] 正在接收分片 " << packetSeq << "/" << packetSum << " (trans_id:" << transId << ")，等待中...";
        return false; // 等待剩余分片
    }

    // 所有分片接收完成，拼接完整的业务 Body
    QByteArray fullBody;
    for (int i = 0; i < entry.packet_sum; ++i) {
        fullBody.append(entry.fragments[i]);
    }

    // 删除缓存
    fragmentCache_.remove(transId);

    // 绕过递归，直接解析 Body
    std::vector<uint8_t> fullBodyVector(fullBody.begin(), fullBody.end());
    if (!parseBody(header.func_id, fullBodyVector, outPacket)) {
        qWarning() << "[网络通信][错误] 分片包 Body 解析失败，trans_id:" << transId;
        return false;
    }

    return true;
}

void ProtocolDecoder::cleanupFragmentCache()
{
    QMutexLocker locker(&fragmentMutex_);
    qint64 now = QDateTime::currentMSecsSinceEpoch();

    QList<uint32_t> expiredIds;
    for (auto it = fragmentCache_.begin(); it != fragmentCache_.end(); ++it) {
        if (now - it.value().timestamp > kFragmentTimeoutMs) {
            expiredIds.append(it.key());
        }
    }

    for (uint32_t id : expiredIds) {
        qWarning() << "[网络通信][错误] 分片接收超时，已放弃组装 (trans_id:" << id << ")";
        fragmentCache_.remove(id);
    }

    if (!expiredIds.isEmpty()) {
        qDebug() << "[网络通信][信息] 已清理" << expiredIds.size() << "个过期分片缓存";
    }
}

uint32_t ProtocolDecoder::generateTransId()
{
    return currentTransId_++;
}

void ProtocolDecoder::saveTransId()
{
    QFile file("config/add_trans_id.conf");
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << currentTransId_;
        file.close();
    }
}

QByteArray ProtocolDecoder::encodePacket(const char* func_id, const void* body, size_t body_size,
                                         uint8_t packet_seq, uint8_t packet_sum, uint32_t trans_id)
{
    // 构造包头
    ProtocolShared::PacketHeader header;
    header.magic_head = hostToNetwork16(ProtocolShared::kMagicHead);
    header.access.packet_size = hostToNetwork16(ProtocolShared::kPacketHeaderSize + body_size + ProtocolShared::kPacketTailSize);
    header.access.packet_seq = packet_seq;
    header.access.packet_sum = packet_sum;
    header.access.trans_id = hostToNetwork32(trans_id);
    header.access.proto_ver = ProtocolShared::kProtoVer;
    memset(header.access.reserved, 0, sizeof(header.access.reserved));
    memcpy(header.func_id, func_id, ProtocolShared::kFuncIdLen);

    // 构造包尾
    ProtocolShared::PacketTailFixed tail;
    tail.option = 0;
    memcpy(tail.err_code, ProtocolShared::ErrorCode::kOk, ProtocolShared::kErrCodeLen);
    memset(tail.err_msg, 0, ProtocolShared::kErrMsgLen);

    // 拼接完整包（不包括 crc32 和 magic_tail）
    QByteArray packet;
    packet.append(reinterpret_cast<const char*>(&header), sizeof(ProtocolShared::PacketHeader));
    packet.append(reinterpret_cast<const char*>(body), body_size);
    // 添加 option + err_code + err_msg
    packet.append(static_cast<char>(tail.option));
    packet.append(tail.err_code, ProtocolShared::kErrCodeLen);
    packet.append(tail.err_msg, ProtocolShared::kErrMsgLen);

    // 记录 crc32 字段位置，并先写占位 4 字节
    const size_t crc_pos = packet.size();
    packet.append(static_cast<char>(0));
    packet.append(static_cast<char>(0));
    packet.append(static_cast<char>(0));
    packet.append(static_cast<char>(0));

    // 写 magic_tail
    uint16_t magicTail = hostToNetwork16(ProtocolShared::kMagicTail);
    packet.append(reinterpret_cast<const char*>(&magicTail), sizeof(magicTail));

    // ===== CRC 计算范围：offset=2 到 crc32 之前 =====
    const size_t crc_begin = 2;
    const size_t crc_end_exclusive = crc_pos;
    const size_t crc_len = crc_end_exclusive - crc_begin;

    uint32_t crc = calculateCRC32(
        reinterpret_cast<const uint8_t*>(packet.constData()) + crc_begin,
        crc_len
    );

    // 回填 crc32（大端序）
    packet.data()[crc_pos + 0] = static_cast<char>((crc >> 24) & 0xFF);
    packet.data()[crc_pos + 1] = static_cast<char>((crc >> 16) & 0xFF);
    packet.data()[crc_pos + 2] = static_cast<char>((crc >> 8) & 0xFF);
    packet.data()[crc_pos + 3] = static_cast<char>((crc) & 0xFF);

    return packet;
}

QVector<QByteArray> ProtocolDecoder::encode(const char* func_id, const void* body, size_t body_size, uint32_t trans_id)
{
    QVector<QByteArray> packets;

    // 如果未传入 trans_id，则自动生成
    if (trans_id == 0) {
        trans_id = generateTransId();
    }

    // 计算单个包的最大 body 大小（减去头尾）
    const size_t maxBodySize = ProtocolShared::kMaxPacketSize
                                - ProtocolShared::kPacketHeaderSize
                                - ProtocolShared::kPacketTailSize;

    if (body_size <= maxBodySize) {
        // 不需要分片
        packets.append(encodePacket(func_id, body, body_size, 1, 1, trans_id));
        qDebug() << "[网络通信][信息] 编码单包完成，数据区大小:" << body_size << "字节";
    } else {
        // 需要分片
        const uint8_t* bodyPtr = reinterpret_cast<const uint8_t*>(body);
        size_t remaining = body_size;
        uint8_t packetSeq = 1;
        uint8_t packetSum = static_cast<uint8_t>((body_size + maxBodySize - 1) / maxBodySize);

        qDebug() << "[网络通信][信息] 数据需要分片传输，共" << packetSum << "个分片，总数据区大小:" << body_size << "字节";

        while (remaining > 0) {
            size_t fragSize = std::min(remaining, maxBodySize);
            packets.append(encodePacket(func_id, bodyPtr, fragSize, packetSeq, packetSum, trans_id));
            bodyPtr += fragSize;
            remaining -= fragSize;
            packetSeq++;
        }
    }

    return packets;
}

uint32_t ProtocolDecoder::hostToNetwork32(uint32_t value)
{
    return htonl(value);
}

uint32_t ProtocolDecoder::networkToHost32(uint32_t value)
{
    return ntohl(value);
}

uint16_t ProtocolDecoder::hostToNetwork16(uint16_t value)
{
    return htons(value);
}

uint16_t ProtocolDecoder::networkToHost16(uint16_t value)
{
    return ntohs(value);
}

uint32_t ProtocolDecoder::calculateCRC32(const uint8_t* data, size_t len)
{
    uint32_t crc = 0xFFFFFFFF;

    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ 0xEDB88320;
            } else {
                crc >>= 1;
            }
        }
    }

    return ~crc;
}

bool ProtocolDecoder::verifyCRC(const uint8_t* packet, size_t packet_size)
{
    if (packet_size < ProtocolShared::kPacketMinSize) {
        return false;
    }

    // 尾部：最后 6 字节 = crc32(4) + magic_tail(2)
    // 读取包中的 crc32（大端序）
    uint32_t crc_in = (packet[packet_size - 6] << 24) |
                     (packet[packet_size - 5] << 16) |
                     (packet[packet_size - 4] << 8) |
                     (packet[packet_size - 3]);

    // CRC 计算范围：offset=2 到 crc32 之前
    const size_t crc_begin = 2;
    const size_t crc_end_exclusive = packet_size - 6; // crc32 起始位置
    const size_t crc_len = crc_end_exclusive - crc_begin; // = packet_size - 8

    uint32_t crc_calc = calculateCRC32(packet + crc_begin, crc_len);
    return crc_calc == crc_in;
}

bool ProtocolDecoder::compareFuncId(const char* funcId, const char* expected)
{
    return memcmp(funcId, expected, ProtocolShared::kFuncIdLen) == 0;
}

bool ProtocolDecoder::parseHeader(const uint8_t* data, size_t len, ProtocolShared::PacketHeader& header)
{
    if (len < ProtocolShared::kPacketHeaderSize) {
        return false;
    }

    memcpy(&header, data, sizeof(ProtocolShared::PacketHeader));
    return true;
}

bool ProtocolDecoder::parseTail(const uint8_t* data, size_t len, ProtocolShared::PacketTailFixed& tail)
{
    if (len < ProtocolShared::kPacketTailSize) {
        return false;
    }

    memcpy(&tail, data, sizeof(ProtocolShared::PacketTailFixed));
    return true;
}

bool ProtocolDecoder::parseBody(const char* func_id, const std::vector<uint8_t>& body, DecodedPacket& outPacket)
{
    (void)outPacket; // 抑制未使用参数警告
    const uint8_t* bodyPtr = body.data();
    size_t bodyLen = body.size();

    if (compareFuncId(func_id, ProtocolBody::kFuncHeartbeat)) {
        if (bodyLen < sizeof(ProtocolBody::HeartbeatResp)) return false;
        ProtocolBody::HeartbeatResp resp;
        memcpy(&resp, bodyPtr, sizeof(ProtocolBody::HeartbeatResp));
        resp.ok = networkToHost32(resp.ok);
        emit heartbeatRespReceived(resp);
    }
    else if (compareFuncId(func_id, ProtocolBody::kFuncLogin)) {
        if (bodyLen < sizeof(ProtocolBody::LoginResp)) return false;
        ProtocolBody::LoginResp resp;
        memcpy(&resp, bodyPtr, sizeof(ProtocolBody::LoginResp));
        resp.user_id = networkToHost32(resp.user_id);
        resp.login_ret = networkToHost32(resp.login_ret);
        emit loginRespReceived(resp);
    }
    else if (compareFuncId(func_id, ProtocolBody::kFuncRegister)) {
        if (bodyLen < sizeof(ProtocolBody::RegisterResp)) return false;
        ProtocolBody::RegisterResp resp;
        memcpy(&resp, bodyPtr, sizeof(ProtocolBody::RegisterResp));
        resp.reg_ret = networkToHost32(resp.reg_ret);
        emit registerRespReceived(resp);
    }
    else if (compareFuncId(func_id, ProtocolBody::kFuncSendSmsCode)) {
        if (bodyLen < sizeof(ProtocolBody::SendSmsCodeResp)) return false;
        ProtocolBody::SendSmsCodeResp resp;
        memcpy(&resp, bodyPtr, sizeof(ProtocolBody::SendSmsCodeResp));
        resp.result = networkToHost32(resp.result);
        resp.expire_sec = networkToHost32(resp.expire_sec);
        resp.retry_after_sec = networkToHost32(resp.retry_after_sec);
        emit sendSmsCodeRespReceived(resp);
    }
    else if (compareFuncId(func_id, ProtocolBody::kFuncUploadFeature)) {
        if (bodyLen < sizeof(ProtocolBody::UploadFeatureResp)) return false;
        ProtocolBody::UploadFeatureResp resp;
        memcpy(&resp, bodyPtr, sizeof(ProtocolBody::UploadFeatureResp));
        resp.result = networkToHost32(resp.result);
        emit uploadFeatureRespReceived(resp);
    }
    else if (compareFuncId(func_id, ProtocolBody::kFuncGetPlayRecord)) {
        if (bodyLen < sizeof(ProtocolBody::GetPlayRecordResp)) return false;
        ProtocolBody::GetPlayRecordResp resp;
        memcpy(&resp, bodyPtr, sizeof(ProtocolBody::GetPlayRecordResp));
        resp.user_id = networkToHost32(resp.user_id);
        resp.video_id = networkToHost32(resp.video_id);
        resp.video_seek = networkToHost32(resp.video_seek);
        resp.video_duration = networkToHost32(resp.video_duration);
        emit getPlayRecordRespReceived(resp);
    }
    else if (compareFuncId(func_id, ProtocolBody::kFuncGetFeatureImageList)) {
        if (bodyLen < sizeof(ProtocolBody::GetFeatureImageListRespHeader)) return false;
        ProtocolBody::GetFeatureImageListRespHeader header;
        memcpy(&header, bodyPtr, sizeof(ProtocolBody::GetFeatureImageListRespHeader));
        header.result = networkToHost32(header.result);
        header.total = networkToHost32(header.total);
        header.count = networkToHost32(header.count);

        std::vector<ProtocolBody::FeatureImageItem> items;
        if (header.count > 0 && bodyLen >= sizeof(ProtocolBody::GetFeatureImageListRespHeader) + sizeof(ProtocolBody::FeatureImageItem) * header.count) {
            const ProtocolBody::FeatureImageItem* itemPtr = reinterpret_cast<const ProtocolBody::FeatureImageItem*>(
                bodyPtr + sizeof(ProtocolBody::GetFeatureImageListRespHeader));
            for (int32_t i = 0; i < header.count; i++) {
                ProtocolBody::FeatureImageItem item;
                memcpy(&item, itemPtr + i, sizeof(ProtocolBody::FeatureImageItem));
                items.push_back(item);
            }
        }

        emit getFeatureImageListRespReceived(header, items);
    }
    else if (compareFuncId(func_id, ProtocolBody::kFuncGetFeatureImage)) {
        qDebug() << "[网络通信][调试] 2004响应解析，bodyLen:" << bodyLen << "sizeof(RespFixed):" << sizeof(ProtocolBody::GetFeatureImageRespFixed);
        if (bodyLen < sizeof(ProtocolBody::GetFeatureImageRespFixed)) {
            qWarning() << "[网络通信][错误] 2004响应body太短，需要至少" << sizeof(ProtocolBody::GetFeatureImageRespFixed) << "字节";
            return false;
        }
        ProtocolBody::GetFeatureImageRespFixed header;
        memcpy(&header, bodyPtr, sizeof(ProtocolBody::GetFeatureImageRespFixed));
        header.result = networkToHost32(header.result);
        header.img_len = networkToHost32(header.img_len);

        qDebug() << "[网络通信][调试] 2004响应：result=" << header.result << " img_len=" << header.img_len << " trans_id=" << outPacket.trans_id;

        // 提取图片数据
        std::vector<uint8_t> imageData;
        if (header.img_len > 0 && bodyLen >= sizeof(ProtocolBody::GetFeatureImageRespFixed) + header.img_len) {
            const uint8_t* imgDataPtr = bodyPtr + sizeof(ProtocolBody::GetFeatureImageRespFixed);
            imageData.assign(imgDataPtr, imgDataPtr + header.img_len);
            qDebug() << "[网络通信][调试] 提取图片数据成功，大小:" << imageData.size();
        } else {
            qWarning() << "[网络通信][错误] 2004响应图片数据不完整，bodyLen=" << bodyLen << " 需要=" << (sizeof(ProtocolBody::GetFeatureImageRespFixed) + header.img_len);
        }

        emit getFeatureImageRespReceived(outPacket.trans_id, header, imageData);
    }
    else if (compareFuncId(func_id, ProtocolBody::kFuncUploadPlayInfo)) {
        if (bodyLen < sizeof(ProtocolBody::UploadPlayInfoResp)) return false;
        ProtocolBody::UploadPlayInfoResp resp;
        memcpy(&resp, bodyPtr, sizeof(ProtocolBody::UploadPlayInfoResp));
        resp.result = networkToHost32(resp.result);
        emit uploadPlayInfoRespReceived(resp);
    }
    else if (compareFuncId(func_id, ProtocolBody::kFuncUploadVideoMeta)) {
        if (bodyLen < sizeof(ProtocolBody::UploadVideoMetaResp)) return false;
        ProtocolBody::UploadVideoMetaResp resp;
        memcpy(&resp, bodyPtr, sizeof(ProtocolBody::UploadVideoMetaResp));
        resp.result = networkToHost32(resp.result);
        resp.video_id = networkToHost32(resp.video_id);
        emit uploadVideoMetaRespReceived(resp);
    }
    else if (compareFuncId(func_id, ProtocolBody::kFuncGetVideoList)) {
        if (bodyLen < sizeof(ProtocolBody::GetVideoListRespHeader)) return false;
        ProtocolBody::GetVideoListRespHeader header;
        memcpy(&header, bodyPtr, sizeof(ProtocolBody::GetVideoListRespHeader));
        header.result = networkToHost32(header.result);
        header.count = networkToHost32(header.count);

        std::vector<ProtocolBody::VideoItem> items;
        if (header.count > 0 && bodyLen >= sizeof(ProtocolBody::GetVideoListRespHeader) + sizeof(ProtocolBody::VideoItem) * header.count) {
            const ProtocolBody::VideoItem* itemPtr = reinterpret_cast<const ProtocolBody::VideoItem*>(
                bodyPtr + sizeof(ProtocolBody::GetVideoListRespHeader));
            for (int32_t i = 0; i < header.count; i++) {
                ProtocolBody::VideoItem item;
                memcpy(&item, itemPtr + i, sizeof(ProtocolBody::VideoItem));
                item.video_id = networkToHost32(item.video_id);
                items.push_back(item);
            }
        }

        emit getVideoListRespReceived(header, items);
    }
    else if (compareFuncId(func_id, ProtocolBody::kFuncDeleteVideo)) {
        if (bodyLen < sizeof(ProtocolBody::DeleteVideoResp)) return false;
        ProtocolBody::DeleteVideoResp resp;
        memcpy(&resp, bodyPtr, sizeof(ProtocolBody::DeleteVideoResp));
        resp.result = networkToHost32(resp.result);
        emit deleteVideoRespReceived(resp);
    }
    else {
        // 未知的 func_id
        return false;
    }

    return true;
}

