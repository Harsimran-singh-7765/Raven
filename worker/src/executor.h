#pragma once
#include <string>

namespace raven {

struct ExecutionResult {
    bool        success;
    std::string output;
};

class Executor {
public:
    ExecutionResult execute(const std::string& task_type,
                            const std::string& payload);
};

}
