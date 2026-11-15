#include "job_queue.h"
#include <iomanip>
#include <iostream>
#include <sstream>

namespace raven {

std::string JobQueue::generate_id() {
    uint64_t n = next_id_.fetch_add(1, std::memory_order_relaxed);
    std::ostringstream ss;
    ss << "job-" << std::setw(6) << std::setfill('0') << n;
    return ss.str();
}

std::optional<Job> JobQueue::pop_pending(const std::string& worker_id) {
    while (!pending_ids_.empty()) {
        std::string id = pending_ids_.front();
        pending_ids_.pop();

        auto it = jobs_.find(id);
        if (it == jobs_.end() || it->second.status != JobStatus::PENDING) {
            continue;
        }

        it->second.status          = JobStatus::RUNNING;
        it->second.assigned_worker = worker_id;
        std::cout << "[queue] Dispatched " << id
                  << " (" << it->second.task_type << ")"
                  << " -> worker " << worker_id << "\n";
        return it->second;
    }
    return std::nullopt;
}

std::string JobQueue::submit(const std::string& task_type,
                              const std::string& payload) {
    std::lock_guard<std::mutex> lk(mu_);

    std::string id = generate_id();
    Job job;
    job.id        = id;
    job.task_type = task_type;
    job.payload   = payload;
    job.status    = JobStatus::PENDING;

    jobs_[id] = std::move(job);
    pending_ids_.push(id);

    cv_.notify_one();

    std::cout << "[queue] Queued " << id << " (" << task_type << ")"
              << "  queue_depth=" << pending_ids_.size() << "\n";
    return id;
}

std::optional<Job> JobQueue::fetch(const std::string& worker_id) {
    std::unique_lock<std::mutex> lk(mu_);
    while (!shutdown_) {
        cv_.wait(lk, [this] { return !pending_ids_.empty() || shutdown_; });
        if (shutdown_ && pending_ids_.empty()) return std::nullopt;
        auto job = pop_pending(worker_id);
        if (job.has_value()) return job;
    }
    return std::nullopt;
}

std::optional<Job> JobQueue::try_fetch(const std::string& worker_id) {
    std::lock_guard<std::mutex> lk(mu_);
    return pop_pending(worker_id);
}

bool JobQueue::complete(const std::string& job_id, const std::string& result) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) return false;

    it->second.status = JobStatus::COMPLETED;
    it->second.result = result;
    std::cout << "[queue] Completed " << job_id << "\n";
    return true;
}

bool JobQueue::fail(const std::string& job_id, const std::string& reason) {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) return false;

    it->second.retry_count++;

    if (it->second.retry_count <= Job::MAX_RETRIES) {
        it->second.status          = JobStatus::PENDING;
        it->second.assigned_worker.clear();
        pending_ids_.push(job_id);
        cv_.notify_one();
        std::cout << "[queue] Re-queued " << job_id
                  << " (retry " << it->second.retry_count
                  << "/" << Job::MAX_RETRIES << ") — reason: " << reason << "\n";
    } else {
        it->second.status = JobStatus::FAILED;
        it->second.result = "FAILED(max retries): " + reason;
        std::cout << "[queue] Job " << job_id
                  << " permanently failed after " << Job::MAX_RETRIES << " retries\n";
    }
    return true;
}

std::optional<Job> JobQueue::get_job(const std::string& job_id) const {
    std::lock_guard<std::mutex> lk(mu_);
    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) return std::nullopt;
    return it->second;
}

void JobQueue::requeue_worker_jobs(const std::string& worker_id) {
    std::lock_guard<std::mutex> lk(mu_);
    int count = 0;
    for (auto& [id, job] : jobs_) {
        if (job.status == JobStatus::RUNNING && job.assigned_worker == worker_id) {
            job.status          = JobStatus::PENDING;
            job.assigned_worker.clear();
            pending_ids_.push(id);
            ++count;
        }
    }
    if (count > 0) {
        cv_.notify_all();
        std::cout << "[queue] Re-queued " << count
                  << " in-flight job(s) from crashed worker " << worker_id << "\n";
    }
}

void JobQueue::shutdown() {
    std::lock_guard<std::mutex> lk(mu_);
    shutdown_ = true;
    cv_.notify_all();
}

size_t JobQueue::pending_count() const {
    std::lock_guard<std::mutex> lk(mu_);
    return pending_ids_.size();
}

size_t JobQueue::total_count() const {
    std::lock_guard<std::mutex> lk(mu_);
    return jobs_.size();
}

} // namespace raven
