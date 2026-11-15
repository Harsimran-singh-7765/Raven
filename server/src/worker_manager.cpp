#include "worker_manager.h"
#include <iomanip>
#include <iostream>

namespace raven {

bool WorkerManager::register_worker(const std::string& worker_id,
                                     const std::string& ip) {
    std::lock_guard<std::mutex> lk(mu_);
    if (workers_.count(worker_id)) {
        std::cerr << "[workers] Duplicate ID: " << worker_id << " — rejected\n";
        return false;
    }
    WorkerInfo w;
    w.id             = worker_id;
    w.ip             = ip;
    w.state          = WorkerState::IDLE;
    w.last_heartbeat = std::chrono::steady_clock::now();
    workers_[worker_id] = std::move(w);
    std::cout << "[workers] Registered " << worker_id << " @ " << ip << "\n";
    return true;
}

void WorkerManager::remove_worker(const std::string& worker_id) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = workers_.find(worker_id);
    if (it == workers_.end()) return;
    std::cout << "[workers] Removed " << worker_id
              << " (done=" << it->second.jobs_done
              << " fail=" << it->second.jobs_failed << ")\n";
    workers_.erase(it);
}

void WorkerManager::heartbeat(const std::string& worker_id) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = workers_.find(worker_id);
    if (it != workers_.end()) {
        it->second.last_heartbeat = std::chrono::steady_clock::now();
    }
}

void WorkerManager::set_busy(const std::string& worker_id) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = workers_.find(worker_id);
    if (it != workers_.end()) it->second.state = WorkerState::BUSY;
}

void WorkerManager::set_idle(const std::string& worker_id) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = workers_.find(worker_id);
    if (it != workers_.end()) it->second.state = WorkerState::IDLE;
}

void WorkerManager::record_done(const std::string& worker_id) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = workers_.find(worker_id);
    if (it != workers_.end()) it->second.jobs_done++;
}

void WorkerManager::record_fail(const std::string& worker_id) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = workers_.find(worker_id);
    if (it != workers_.end()) it->second.jobs_failed++;
}

bool WorkerManager::is_registered(const std::string& worker_id) const {
    std::lock_guard<std::mutex> lk(mu_);
    return workers_.count(worker_id) > 0;
}

std::vector<std::string> WorkerManager::stale_workers(
    std::chrono::seconds timeout) const {
    std::lock_guard<std::mutex> lk(mu_);
    auto now = std::chrono::steady_clock::now();
    std::vector<std::string> stale;
    for (auto& [id, w] : workers_) {
        if (now - w.last_heartbeat > timeout) {
            stale.push_back(id);
        }
    }
    return stale;
}

size_t WorkerManager::worker_count() const {
    std::lock_guard<std::mutex> lk(mu_);
    return workers_.size();
}

void WorkerManager::print_status() const {
    std::lock_guard<std::mutex> lk(mu_);
    std::cout << "\n[workers] ── Status ──────────────────────────────\n";
    std::cout << std::left
              << std::setw(16) << "ID"
              << std::setw(16) << "IP"
              << std::setw(8)  << "State"
              << std::setw(6)  << "Done"
              << std::setw(6)  << "Fail" << "\n";
    for (auto& [id, w] : workers_) {
        const char* state_str = w.state == WorkerState::IDLE ? "IDLE"
                              : w.state == WorkerState::BUSY ? "BUSY" : "DEAD";
        std::cout << std::setw(16) << w.id
                  << std::setw(16) << w.ip
                  << std::setw(8)  << state_str
                  << std::setw(6)  << w.jobs_done
                  << std::setw(6)  << w.jobs_failed << "\n";
    }
    std::cout << "─────────────────────────────────────────────────\n";
}

} // namespace raven
