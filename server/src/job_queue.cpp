#include "job_queue.h"
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;

namespace raven {

string JobQueue::generate_id() {
    uint64_t n = next_id_.fetch_add(1, memory_order_relaxed);
    ostringstream ss;
    ss << "job-" << setw(6) << setfill('0') << n;
    return ss.str();
}

optional<Job> JobQueue::pop_pending(const string& worker_id) {
    while (!pending_ids_.empty()) {
        string id = pending_ids_.front();
        pending_ids_.pop();

        auto it = jobs_.find(id);
        if (it == jobs_.end() || it->second.status != JobStatus::PENDING) {
            continue;
        }

        it->second.status          = JobStatus::RUNNING;
        it->second.assigned_worker = worker_id;
        cout << "[queue] Dispatched " << id
             << " (" << it->second.task_type << ")"
             << " -> worker " << worker_id << "\n";
        return it->second;
    }
    return nullopt;
}

string JobQueue::submit(const string& task_type,
                        const string& payload) {
    lock_guard<mutex> lk(mu_);

    string id = generate_id();
    Job job;
    job.id        = id;
    job.task_type = task_type;
    job.payload   = payload;
    job.status    = JobStatus::PENDING;

    jobs_[id] = move(job);
    pending_ids_.push(id);

    cv_.notify_one();

    cout << "[queue] Queued " << id << " (" << task_type << ")"
         << "  queue_depth=" << pending_ids_.size() << "\n";
    return id;
}

optional<Job> JobQueue::fetch(const string& worker_id) {
    unique_lock<mutex> lk(mu_);
    while (!shutdown_) {
        cv_.wait(lk, [this] { return !pending_ids_.empty() || shutdown_; });
        if (shutdown_ && pending_ids_.empty()) return nullopt;
        auto job = pop_pending(worker_id);
        if (job.has_value()) return job;
    }
    return nullopt;
}

optional<Job> JobQueue::try_fetch(const string& worker_id) {
    lock_guard<mutex> lk(mu_);
    return pop_pending(worker_id);
}

bool JobQueue::complete(const string& job_id, const string& result) {
    lock_guard<mutex> lk(mu_);
    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) return false;

    it->second.status = JobStatus::COMPLETED;
    it->second.result = result;
    cout << "[queue] Completed " << job_id << "\n";
    return true;
}

bool JobQueue::fail(const string& job_id, const string& reason) {
    lock_guard<mutex> lk(mu_);
    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) return false;

    it->second.retry_count++;

    if (it->second.retry_count <= Job::MAX_RETRIES) {
        it->second.status          = JobStatus::PENDING;
        it->second.assigned_worker.clear();
        pending_ids_.push(job_id);
        cv_.notify_one();
        cout << "[queue] Re-queued " << job_id
             << " (retry " << it->second.retry_count
             << "/" << Job::MAX_RETRIES << ") — reason: " << reason << "\n";
    } else {
        it->second.status = JobStatus::FAILED;
        it->second.result = "FAILED(max retries): " + reason;
        cout << "[queue] Job " << job_id
             << " permanently failed after " << Job::MAX_RETRIES << " retries\n";
    }
    return true;
}

optional<Job> JobQueue::get_job(const string& job_id) const {
    lock_guard<mutex> lk(mu_);
    auto it = jobs_.find(job_id);
    if (it == jobs_.end()) return nullopt;
    return it->second;
}

void JobQueue::requeue_worker_jobs(const string& worker_id) {
    lock_guard<mutex> lk(mu_);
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
        cout << "[queue] Re-queued " << count
             << " in-flight job(s) from crashed worker " << worker_id << "\n";
    }
}

void JobQueue::shutdown() {
    lock_guard<mutex> lk(mu_);
    shutdown_ = true;
    cv_.notify_all();
}

size_t JobQueue::pending_count() const {
    lock_guard<mutex> lk(mu_);
    return pending_ids_.size();
}

size_t JobQueue::total_count() const {
    lock_guard<mutex> lk(mu_);
    return jobs_.size();
}

}
