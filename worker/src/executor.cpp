#include "executor.h"
#include <cctype>
#include <chrono>
#include <iostream>
#include <sstream>
#include <thread>

namespace raven {

ExecutionResult Executor::execute(const std::string& task_type,
                                   const std::string& payload) {
    std::cout << "[executor] task=" << task_type
              << " payload='" << payload << "'\n";

    if (task_type == "ECHO") {
        return {true, payload};
    }

    if (task_type == "SLEEP") {
        int secs = 1;
        if (!payload.empty()) {
            try {
                secs = std::stoi(payload);
            } catch (const std::exception&) {
                secs = 1;
            }
        }
        secs = std::max(0, std::min(secs, 30));
        std::this_thread::sleep_for(std::chrono::seconds(secs));
        return {true, "slept " + std::to_string(secs) + "s"};
    }

    if (task_type == "FAIL") {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        return {false, "task type FAIL always fails (retry test)"};
    }

    if (task_type == "HASH") {
        unsigned long hash = 5381;
        for (unsigned char c : payload) {
            hash = ((hash << 5) + hash) + c;
        }
        std::ostringstream ss;
        ss << "djb2=" << hash << " input_len=" << payload.size();
        return {true, ss.str()};
    }

    if (task_type == "TOUPPER") {
        std::string out = payload;
        for (char& c : out) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        return {true, out};
    }

    if (task_type == "COUNT") {
        size_t words = 0;
        bool in_word = false;
        for (char c : payload) {
            if (std::isspace(static_cast<unsigned char>(c))) {
                in_word = false;
            } else if (!in_word) {
                in_word = true;
                ++words;
            }
        }
        std::ostringstream ss;
        ss << "chars=" << payload.size() << " words=" << words;
        return {true, ss.str()};
    }

    std::this_thread::sleep_for(std::chrono::seconds(1));
    return {true, "processed: " + task_type + "(" + payload + ")"};
}

} // namespace raven
