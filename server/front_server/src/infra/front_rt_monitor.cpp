#include "infra/front_rt_monitor.h"
#include <algorithm>
#include <sstream>
#include <vector>
#include <iostream>

void FrontRtMonitor::OnAccept(int conn_id, const std::string& peer_ip) {
    if (stats_) {
        stats_->curr_conns.fetch_add(1);
        stats_->total_accept.fetch_add(1);
    }
    std::lock_guard<std::mutex> lk(mu_);
    Session& s = sessions_[conn_id];
    s.peer_ip = peer_ip;
    dirty_.store(true);
    std::cerr << "[DBG] OnAccept dirty=true\n";
}

void FrontRtMonitor::OnClose(int conn_id) {
    if (stats_) {
        stats_->curr_conns.fetch_sub(1);
        stats_->total_close.fetch_add(1);
    }
    std::lock_guard<std::mutex> lk(mu_);
    sessions_.erase(conn_id);
    dirty_.store(true);
}

static std::string ToPrintableFuncId(const std::string& s) {
    // 期望 s.size()==4，但也兼容其它长度
    bool all_print = true;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = (unsigned char)s[i];
        if (c < 32 || c > 126) { all_print = false; break; }
    }
    if (all_print) return s;

    // 转 hex
    static const char* kHex = "0123456789ABCDEF";
    std::string out;
    out.reserve(s.size() * 2);
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = (unsigned char)s[i];
        out.push_back(kHex[(c >> 4) & 0xF]);
        out.push_back(kHex[c & 0xF]);
    }
    return out;
}


void FrontRtMonitor::OnRecvPacket(int conn_id, const std::string& func_id, uint32_t body_len,
    const std::string& peer_ip) {
    if (stats_) stats_->req_total.fetch_add(1);

    std::lock_guard<std::mutex> lk(mu_);
    Session& s = sessions_[conn_id];      // 如果极端情况下先收到再 accept（很少见），也能插入
    if (s.peer_ip.empty()) s.peer_ip = peer_ip;
    s.last_func = func_id;
    s.last_body_len = body_len;
    s.req_cnt++;
    dirty_.store(true);
}

void FrontRtMonitor::OnSendBytes(int conn_id, uint32_t nbytes) {
    if (stats_) stats_->bytes_out.fetch_add(nbytes);

    std::lock_guard<std::mutex> lk(mu_);
    auto it = sessions_.find(conn_id);
    if (it == sessions_.end()) return;
    it->second.last_send_bytes = nbytes;
    dirty_.store(true);
}

std::string FrontRtMonitor::DumpTopN(size_t n) const {
    std::vector<std::pair<int, Session>> v;
    {
        std::lock_guard<std::mutex> lk(mu_);
        v.reserve(sessions_.size());
        for (auto& kv : sessions_) v.push_back(kv);
    }
    std::sort(v.begin(), v.end(),
        [](const std::pair<int, FrontRtMonitor::Session>& a,
            const std::pair<int, FrontRtMonitor::Session>& b) {
                return a.first < b.first;
        });


    std::ostringstream oss;
    oss << "===== FRONT RT =====\n";
    if (stats_) {
        oss << "curr_conns=" << stats_->curr_conns.load()
            << " total_accept=" << stats_->total_accept.load()
            << " total_close=" << stats_->total_close.load()
            << " req_total=" << stats_->req_total.load()
            << " bytes_out=" << stats_->bytes_out.load()
            << "\n";
    }

    size_t cnt = 0;
    for (auto& it : v) {
        if (cnt++ >= n) break;
        oss << "conn=" << it.first
            << " ip=" << (it.second.peer_ip.empty() ? "-" : it.second.peer_ip)
            << " last_func=" << (it.second.last_func.empty() ? "-" : ToPrintableFuncId(it.second.last_func))
            << " last_body=" << it.second.last_body_len
            << " last_send=" << it.second.last_send_bytes
            << " req_cnt=" << it.second.req_cnt
            << "\n";
    }
    return oss.str();
}
