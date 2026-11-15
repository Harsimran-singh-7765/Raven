#pragma once
#include <string>

namespace raven {

struct ExecutionResult {
    bool        success;
    std::string output;
};

/*
 * Executor — runs a task given its type and input payload.
 *
 * Phase 1: All task types are SIMULATED (no real external processes).
 * Future:  Can fork real processes or load dynamic libraries per task_type.
 *
 * Supported task types:
 *   ECHO   — returns payload unchanged (round-trip test)
 *   SLEEP  — sleeps N seconds (payload="N"), tests timeout/heartbeat
 *   HASH   — computes djb2 hash of payload (demonstrates computation)
 *   FAIL   — always reports failure (tests retry logic)
 *   <any>  — 1-second sleep then "processed: <type>(<payload>)"
 */
class Executor {
public:
    ExecutionResult execute(const std::string& task_type,
                            const std::string& payload);
};

} // namespace raven

