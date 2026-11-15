#include "worker.h"
#include "raven/commands.h"
#include "raven/message.h"
#include <chrono>
#include <iostream>
#include <thread>

namespace raven {

Worker::Worker(std::string worker_id, std::string server_host,
               uint16_t tcp_port, uint16_t udp_port)
    : worker_id_(std::move(worker_id))
    , server_host_(std::move(server_host))
    , tcp_port_(tcp_port)
    , udp_port_(udp_port) {}

Worker::~Worker() {
    stop();
}

void Worker::heartbeat_loop() {
    socket_t udp_sock = create_udp_client();
    if (udp_sock == INVALID_SOCK) {
        std::cerr << "[heartbeat] Failed to create UDP socket\n";
        return;
    }

    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    addrinfo* res = nullptr;
    std::string port_str = std::to_string(udp_port_);
    if (::getaddrinfo(server_host_.c_str(), port_str.c_str(), &hints, &res) != 0 || !res) {
        std::cerr << "[heartbeat] Could not resolve UDP target: " << server_host_ << ":" << udp_port_ << "\n";
        close_socket(udp_sock);
        return;
    }

    std::cout << "[heartbeat] Started UDP heartbeat thread (interval: "
              << constants::DEFAULT_HEARTBEAT_INTERVAL_SEC << "s) to "
              << server_host_ << ":" << udp_port_ << "\n";

    while (running_ && connected_) {
        int sent = ::sendto(udp_sock, worker_id_.c_str(), static_cast<int>(worker_id_.size()), 0,
                            res->ai_addr, static_cast<int>(res->ai_addrlen));
        if (sent <= 0) {
            std::cerr << "[heartbeat] Warning: sendto failed\n";
        }

        std::unique_lock<std::mutex> lk(stop_mu_);
        stop_cv_.wait_for(lk, std::chrono::seconds(constants::DEFAULT_HEARTBEAT_INTERVAL_SEC),
                          [this] { return !running_ || !connected_; });
    }

    freeaddrinfo(res);
    close_socket(udp_sock);
    std::cout << "[heartbeat] Heartbeat thread stopped\n";
}

void Worker::run() {
    running_ = true;
    std::cout << "[worker] Starting " << worker_id_ << "\n";

    int attempt = 0;
    while (running_ && attempt < 10) {
        if (connect_and_register()) {
            attempt = 0;
            connected_ = true;
            if (heartbeat_thread_.joinable()) {
                heartbeat_thread_.join();
            }
            heartbeat_thread_ = std::thread([this] { heartbeat_loop(); });

            fetch_loop();

            connected_ = false;
            stop_cv_.notify_all();
            if (heartbeat_thread_.joinable()) {
                heartbeat_thread_.join();
            }
        }
        if (!running_) break;

        ++attempt;
        int wait = std::min(1 << attempt, 32);
        std::cout << "[worker] Reconnecting in " << wait
                  << "s (attempt " << attempt << "/10)\n";

        std::unique_lock<std::mutex> lk(stop_mu_);
        stop_cv_.wait_for(lk, std::chrono::seconds(wait), [this] { return !running_; });
    }
    std::cout << "[worker] " << worker_id_ << " exited.\n";
}

void Worker::stop() {
    running_ = false;
    connected_ = false;
    stop_cv_.notify_all();

    if (sock_ != INVALID_SOCK) {
        close_socket(sock_);
        sock_ = INVALID_SOCK;
    }
    if (heartbeat_thread_.joinable()) {
        heartbeat_thread_.join();
    }
}

bool Worker::connect_and_register() {
    sock_ = create_tcp_client(server_host_, tcp_port_);
    if (sock_ == INVALID_SOCK) {
        std::cerr << "[worker] Cannot connect to server at "
                  << server_host_ << ":" << tcp_port_ << "\n";
        return false;
    }

    if (!send_message(sock_, CommandCode::REGISTER, worker_id_)) {
        std::cerr << "[worker] Failed to send REGISTER\n";
        close_socket(sock_);
        sock_ = INVALID_SOCK;
        return false;
    }

    Message resp;
    if (!recv_message(sock_, resp) || resp.command != CommandCode::OK) {
        std::cerr << "[worker] REGISTER failed: "
                  << (resp.command == CommandCode::ERR ? resp.payload : "no response")
                  << "\n";
        close_socket(sock_);
        sock_ = INVALID_SOCK;
        return false;
    }

    std::cout << "[worker] " << worker_id_ << " registered — ready\n";
    return true;
}

void Worker::fetch_loop() {
    while (running_) {
        if (!send_message(sock_, CommandCode::FETCH)) {
            std::cerr << "[worker] FETCH send failed — reconnecting\n";
            break;
        }

        Message msg;
        if (!recv_message(sock_, msg)) {
            std::cerr << "[worker] Lost connection waiting for job\n";
            break;
        }

        if (msg.command == CommandCode::NO_JOB) {
            std::cout << "[worker] Server shut down — stopping\n";
            running_ = false;
            break;
        }
        if (msg.command != CommandCode::JOB_DATA) {
            std::cerr << "[worker] Unexpected response: "
                      << command_name(msg.command) << "\n";
            break;
        }

        auto job = protocol::JobDataPayload::decode(msg.payload);
        if (!job) {
            std::cerr << "[worker] Malformed JOB_DATA payload: " << msg.payload << "\n";
            break;
        }

        std::cout << "[worker] Got " << job->job_id
                  << " task=" << job->task_type
                  << " payload='" << job->payload << "'\n";

        auto result = executor_.execute(job->task_type, job->payload);

        CommandCode reply_cmd = result.success ? CommandCode::DONE : CommandCode::FAIL;
        std::string reply_payload = result.success
            ? protocol::DonePayload{job->job_id, result.output}.encode()
            : protocol::FailPayload{job->job_id, result.output}.encode();

        if (!send_message(sock_, reply_cmd, reply_payload)) {
            std::cerr << "[worker] Failed to send DONE/FAIL\n";
            break;
        }

        Message ack;
        if (!recv_message(sock_, ack)) {
            std::cerr << "[worker] Lost connection waiting for ack\n";
            break;
        }
        if (ack.command == CommandCode::ERR) {
            std::cerr << "[worker] Server reported error: " << ack.payload << "\n";
        } else {
            std::cout << "[worker] " << job->job_id << " ack'd\n";
        }
    }

    if (sock_ != INVALID_SOCK) {
        close_socket(sock_);
        sock_ = INVALID_SOCK;
    }
}

} // namespace raven
