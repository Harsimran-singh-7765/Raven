#pragma once
#include <string>
#include <cstdint>

namespace raven {

enum class JobStatus : uint8_t {
    PENDING   = 0,
    RUNNING   = 1,
    COMPLETED = 2,
    FAILED    = 3,
};

inline const char* job_status_name(JobStatus s) {
    switch (s) {
        case JobStatus::PENDING:   return "PENDING";
        case JobStatus::RUNNING:   return "RUNNING";
        case JobStatus::COMPLETED: return "COMPLETED";
        case JobStatus::FAILED:    return "FAILED";
        default:                   return "UNKNOWN";
    }
}

struct Job {
    std::string id;
    std::string task_type;
    std::string payload;
    JobStatus   status          = JobStatus::PENDING;
    std::string result;
    int         retry_count     = 0;
    std::string assigned_worker;

    static constexpr int MAX_RETRIES = 3;
};

} // namespace raven
