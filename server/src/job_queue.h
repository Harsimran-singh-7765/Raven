#pragma once
#include "raven/job.h"
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <unordered_map>

namespace raven {

class JobQueue {
public:
    std::string submit(const std::string& task_type, const std::string& payload);
    std::optional<Job> fetch(const std::string& worker_id);
    std::optional<Job> try_fetch(const std::string& worker_id);
    bool complete(const std::string& job_id, const std::string& result);
    bool fail(const std::string& job_id, const std::string& reason);
    std::optional<Job> get_job(const std::string& job_id) const;
    void requeue_worker_jobs(const std::string& worker_id);
    void shutdown();
    size_t pending_count() const;
    size_t total_count() const;

private:
    std::string generate_id();
    std::optional<Job> pop_pending(const std::string& worker_id);

    mutable std::mutex                  mu_;
    std::condition_variable             cv_;
    std::queue<std::string>             pending_ids_;
    std::unordered_map<std::string, Job> jobs_;
    std::atomic<uint64_t>               next_id_{1};
    bool                                shutdown_{false};
};

} // namespace raven
