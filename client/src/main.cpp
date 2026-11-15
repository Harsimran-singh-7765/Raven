#include "raven_client.h"
#include "raven/protocol.h"
#include "raven/socket_utils.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>

static void print_usage(const char* prog) {
    std::cerr
        << "Usage:\n"
        << "  " << prog << "                                 (runs automated test suite)\n"
        << "  " << prog << " submit <host> <port> <task_type> [payload]\n"
        << "  " << prog << " status <host> <port> <job_id>\n"
        << "  " << prog << " poll   <host> <port> <job_id> [interval_ms]\n\n"
        << "Task types: ECHO  SLEEP  HASH  TOUPPER  COUNT  FAIL\n";
}

static int run_automated_suite(const std::string& host, uint16_t port) {
    std::cout << "\n========================================================\n"
              << "  RAVEN Client — Running Automated Test Tasks\n"
              << "  Connecting to Server: " << host << ":" << port << "\n"
              << "========================================================\n";

    raven::RavenClient client(host, port);
    if (!client.connect()) {
        std::cerr << "\n[client] ERROR: Could not connect to RAVEN server at " << host << ":" << port << "!\n";
        std::cerr << "         Please ensure 'raven_server' is running first.\n\n";
        return 1;
    }

    struct TestCase {
        std::string task_type;
        std::string payload;
        std::string description;
    };

    std::vector<TestCase> cases = {
        {"ECHO",    "Hello RAVEN Distributed Network",        "01. Round-Trip Echo Test"},
        {"TOUPPER", "computer networks pbl project",          "02. String Transformation (TOUPPER)"},
        {"HASH",    "diffie-hellman-aes-rsa",                 "03. djb2 Hash Checksum Test"},
        {"COUNT",   "the quick brown fox jumps over the dog", "04. Word and Character Count Test"},
        {"SLEEP",   "1",                                       "05. Short Async Delay Test (1s)"},
        {"FAIL",    "fail-test",                              "06. Worker Failure & Retry Re-queue Test"},
    };

    for (size_t i = 0; i < cases.size(); ++i) {
        std::cout << "\n[" << (i + 1) << "/" << cases.size() << "] " << cases[i].description << "\n";
        std::cout << "    Task Type : " << cases[i].task_type << "\n";
        std::cout << "    Payload   : \"" << cases[i].payload << "\"\n";

        std::string job_id = client.submit(cases[i].task_type, cases[i].payload);
        if (job_id.empty()) {
            std::cerr << "    >>> FAILED to submit task!\n";
            continue;
        }
        std::cout << "    Job ID    : " << job_id << "\n";
        std::cout << "    Status    : In flight (waiting for worker response)...";
        std::cout.flush();

        bool done = false;
        for (int p = 0; p < 20; ++p) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            auto res = client.status(job_id);
            if (res && (res->status == "COMPLETED" || res->status == "FAILED")) {
                std::cout << "\n    Completed : [" << res->status << "] " << res->result << "\n";
                done = true;
                break;
            }
        }
        if (!done) {
            std::cout << "\n    Timeout waiting for job completion. Ensure raven_worker is active.\n";
        }
    }

    std::cout << "\n========================================================\n"
              << "  All test tasks dispatched!\n"
              << "========================================================\n\n";
    return 0;
}

int main(int argc, char* argv[]) {
    if (!raven::init_sockets()) return 1;

    if (argc == 1) {
        int rc = run_automated_suite("localhost", raven::constants::DEFAULT_TCP_PORT);
        raven::cleanup_sockets();
        return rc;
    }

    if (argc < 4) {
        print_usage(argv[0]);
        raven::cleanup_sockets();
        return 1;
    }

    std::string cmd  = argv[1];
    std::string host = argv[2];
    uint16_t    port = static_cast<uint16_t>(std::atoi(argv[3]));
    int rc = 0;

    if (cmd == "submit") {
        if (argc < 5) { print_usage(argv[0]); return 1; }
        std::string task_type = argv[4];
        std::string payload   = argc >= 6 ? argv[5] : "";

        raven::RavenClient client(host, port);
        if (!client.connect()) return 1;

        std::string job_id = client.submit(task_type, payload);
        if (job_id.empty()) {
            rc = 1;
        } else {
            std::cout << job_id << "\n";
        }
    } else if (cmd == "status") {
        if (argc < 5) { print_usage(argv[0]); return 1; }
        std::string job_id = argv[4];

        raven::RavenClient client(host, port);
        if (!client.connect()) return 1;

        auto res = client.status(job_id);
        if (!res) {
            rc = 1;
        } else {
            std::cout << "Status : " << res->status << "\n";
            if (!res->result.empty()) {
                std::cout << "Result : " << res->result << "\n";
            }
        }
    } else if (cmd == "poll") {
        if (argc < 5) { print_usage(argv[0]); return 1; }
        std::string job_id      = argv[4];
        int         interval_ms = argc >= 6 ? std::atoi(argv[5]) : 1000;

        raven::RavenClient client(host, port);
        if (!client.connect()) return 1;

        std::cout << "[poll] Watching job " << job_id
                  << " (interval=" << interval_ms << "ms)\n";

        while (true) {
            auto res = client.status(job_id);
            if (!res) { rc = 1; break; }

            std::cout << "[poll] " << res->status;
            if (!res->result.empty()) std::cout << " | " << res->result;
            std::cout << "\n";

            if (res->status == "COMPLETED" || res->status == "FAILED") break;
            std::this_thread::sleep_for(std::chrono::milliseconds(interval_ms));
        }
    } else {
        print_usage(argv[0]);
        rc = 1;
    }

    raven::cleanup_sockets();
    return rc;
}
