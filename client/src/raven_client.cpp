#include "raven_client.h"
#include <iostream>

namespace raven {

RavenClient::RavenClient(std::string host, uint16_t port)
    : host_(std::move(host)), port_(port) {}

RavenClient::~RavenClient() {
    disconnect();
}

bool RavenClient::connect() {
    sock_ = create_tcp_client(host_, port_);
    if (sock_ == INVALID_SOCK) {
        std::cerr << "[client] Cannot connect to " << host_ << ":" << port_ << "\n";
        return false;
    }
    std::cerr << "[client] Connected to RAVEN server at "
              << host_ << ":" << port_ << "\n";
    return true;
}

void RavenClient::disconnect() {
    if (sock_ != INVALID_SOCK) {
        close_socket(sock_);
        sock_ = INVALID_SOCK;
    }
}

std::string RavenClient::submit(const std::string& task_type,
                                 const std::string& payload) {
    if (!is_connected()) {
        std::cerr << "[client] Not connected\n";
        return "";
    }

    protocol::SubmitPayload req{task_type, payload};
    if (!send_message(sock_, CommandCode::SUBMIT, req.encode())) {
        std::cerr << "[client] Failed to send SUBMIT\n";
        return "";
    }

    Message resp;
    if (!recv_message(sock_, resp)) {
        std::cerr << "[client] No response to SUBMIT\n";
        return "";
    }

    if (resp.command == CommandCode::JOB_ID) {
        std::cerr << "[client] Job queued: " << resp.payload << "\n";
        return resp.payload;
    }
    if (resp.command == CommandCode::ERR) {
        std::cerr << "[client] Server error: " << resp.payload << "\n";
    }
    return "";
}

std::optional<JobResult> RavenClient::status(const std::string& job_id) {
    if (!is_connected()) return std::nullopt;

    if (!send_message(sock_, CommandCode::STATUS, job_id)) {
        std::cerr << "[client] Failed to send STATUS\n";
        return std::nullopt;
    }

    Message resp;
    if (!recv_message(sock_, resp)) {
        std::cerr << "[client] No response to STATUS\n";
        return std::nullopt;
    }

    if (resp.command == CommandCode::JOB_STATUS_RESP) {
        auto parsed = protocol::JobStatusPayload::decode(resp.payload);
        if (parsed) {
            return JobResult{parsed->status, parsed->result};
        }
    }
    if (resp.command == CommandCode::ERR) {
        std::cerr << "[client] Server error: " << resp.payload << "\n";
    }
    return std::nullopt;
}

} // namespace raven
