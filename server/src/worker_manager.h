#pragma once
#include <chrono>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace raven {

enum class WorkerState { IDLE, BUSY, DEAD };

struct WorkerInfo {
    std::string   id;
    std::string   ip;
    WorkerState   state          = WorkerState::IDLE;
    std::chrono::steady_clock::time_point last_heartbeat;
    int           jobs_done      = 0;
    int           jobs_failed    = 0;
};

class WorkerManager {
public:
    bool register_worker(const std::string& worker_id, const std::string& ip);
    void remove_worker(const std::string& worker_id);
    void heartbeat(const std::string& worker_id);
    void set_busy(const std::string& worker_id);
    void set_idle(const std::string& worker_id);
    void record_done(const std::string& worker_id);
    void record_fail(const std::string& worker_id);
    bool is_registered(const std::string& worker_id) const;
    std::vector<std::string> stale_workers(std::chrono::seconds timeout) const;
    size_t worker_count() const;
    void print_status() const;

private:
    mutable std::mutex                          mu_;
    std::unordered_map<std::string, WorkerInfo> workers_;
};

} // namespace raven
