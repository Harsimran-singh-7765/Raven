#include "raven/protocol.h"
#include "raven/message.h"
#include "raven/commands.h"
#include "raven_security.h"
#include "job_queue.h"
#include "worker_manager.h"
#include "executor.h"

#include <cassert>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cerr << "[-] Assertion FAILED: " << msg \
                      << " (" << __FILE__ << ":" << __LINE__ << ")\n"; \
            std::exit(1); \
        } \
    } while (0)

static int g_tests_run = 0;

static void test_protocol_codecs() {
    std::cout << "[TEST] Protocol payload codecs roundtrip...\n";

    // 1. SubmitPayload
    {
        raven::protocol::SubmitPayload sub{"HASH", "data|with|pipes"};
        std::string wire = sub.encode();
        auto dec = raven::protocol::SubmitPayload::decode(wire);
        TEST_ASSERT(dec.has_value(), "SubmitPayload decode should succeed");
        TEST_ASSERT(dec->task_type == "HASH", "Task type must match");
        TEST_ASSERT(dec->data == "data|with|pipes", "Payload with pipes must be preserved");

        auto malformed = raven::protocol::SubmitPayload::decode("");
        TEST_ASSERT(!malformed.has_value(), "Empty payload should fail to decode");
    }

    // 2. JobDataPayload
    {
        raven::protocol::JobDataPayload job{"job-000042", "ECHO", "hello world"};
        std::string wire = job.encode();
        auto dec = raven::protocol::JobDataPayload::decode(wire);
        TEST_ASSERT(dec.has_value(), "JobDataPayload decode should succeed");
        TEST_ASSERT(dec->job_id == "job-000042", "Job ID must match");
        TEST_ASSERT(dec->task_type == "ECHO", "Task type must match");
        TEST_ASSERT(dec->payload == "hello world", "Data must match");
    }

    // 3. JobStatusPayload
    {
        raven::protocol::JobStatusPayload st{"COMPLETED", "result_data_here"};
        std::string wire = st.encode();
        auto dec = raven::protocol::JobStatusPayload::decode(wire);
        TEST_ASSERT(dec.has_value(), "JobStatusPayload decode should succeed");
        TEST_ASSERT(dec->status == "COMPLETED", "Status must match");
        TEST_ASSERT(dec->result == "result_data_here", "Result must match");
    }

    // 4. DonePayload & FailPayload
    {
        raven::protocol::DonePayload done{"job-001", "success-output"};
        auto dec_done = raven::protocol::DonePayload::decode(done.encode());
        TEST_ASSERT(dec_done.has_value() && dec_done->job_id == "job-001", "Done decode");

        raven::protocol::FailPayload fail{"job-002", "timeout-error"};
        auto dec_fail = raven::protocol::FailPayload::decode(fail.encode());
        TEST_ASSERT(dec_fail.has_value() && dec_fail->reason == "timeout-error", "Fail decode");
    }

    g_tests_run++;
    std::cout << "       -> PASSED\n";
}

static void test_job_queue_lifecycle() {
    std::cout << "[TEST] JobQueue lifecycle and FIFO dispatch...\n";

    raven::JobQueue queue;
    std::string id1 = queue.submit("ECHO", "item-1");
    std::string id2 = queue.submit("TOUPPER", "item-2");

    TEST_ASSERT(queue.pending_count() == 2, "Pending count should be 2");

    auto job1 = queue.try_fetch("worker-a");
    TEST_ASSERT(job1.has_value(), "Worker A should fetch job 1");
    TEST_ASSERT(job1->id == id1, "FIFO order expected for job 1");
    TEST_ASSERT(job1->status == raven::JobStatus::RUNNING, "Status must be RUNNING");
    TEST_ASSERT(job1->assigned_worker == "worker-a", "Worker assignment mismatch");

    auto job2 = queue.try_fetch("worker-b");
    TEST_ASSERT(job2.has_value() && job2->id == id2, "Worker B should fetch job 2");

    TEST_ASSERT(!queue.try_fetch("worker-c").has_value(), "Queue should be empty now");

    // Complete job 1
    bool ok1 = queue.complete(id1, "item-1-done");
    TEST_ASSERT(ok1, "Complete job 1 should succeed");
    auto res1 = queue.get_job(id1);
    TEST_ASSERT(res1.has_value() && res1->status == raven::JobStatus::COMPLETED, "Status COMPLETED");
    TEST_ASSERT(res1->result == "item-1-done", "Result verified");

    g_tests_run++;
    std::cout << "       -> PASSED\n";
}

static void test_job_queue_retry_and_failover() {
    std::cout << "[TEST] JobQueue retries and crashed worker requeue...\n";

    raven::JobQueue queue;
    std::string id = queue.submit("FAIL_TASK", "payload");

    auto j = queue.try_fetch("worker-1");
    TEST_ASSERT(j.has_value(), "Fetched job");

    // Fail attempt 1
    queue.fail(id, "network error");
    auto j_retry1 = queue.try_fetch("worker-2");
    TEST_ASSERT(j_retry1.has_value() && j_retry1->retry_count == 1, "Retry 1");

    // Fail attempt 2
    queue.fail(id, "network error");
    auto j_retry2 = queue.try_fetch("worker-3");
    TEST_ASSERT(j_retry2.has_value() && j_retry2->retry_count == 2, "Retry 2");

    // Fail attempt 3
    queue.fail(id, "network error");
    auto j_retry3 = queue.try_fetch("worker-4");
    TEST_ASSERT(j_retry3.has_value() && j_retry3->retry_count == 3, "Retry 3");

    // Fail attempt 4 -> Max retries exhausted
    queue.fail(id, "fatal error");
    auto dead_state = queue.get_job(id);
    TEST_ASSERT(dead_state->status == raven::JobStatus::FAILED, "Job should be permanently FAILED");

    // Failover test
    std::string id_inflight = queue.submit("SLEEP", "10");
    queue.try_fetch("worker-doomed");
    TEST_ASSERT(queue.pending_count() == 0, "No pending items");

    // Simulate worker-doomed crashing
    queue.requeue_worker_jobs("worker-doomed");
    TEST_ASSERT(queue.pending_count() == 1, "In-flight job must be re-queued");

    auto recovered = queue.try_fetch("worker-savior");
    TEST_ASSERT(recovered.has_value() && recovered->id == id_inflight, "Recovered by new worker");

    g_tests_run++;
    std::cout << "       -> PASSED\n";
}

static void test_worker_manager() {
    std::cout << "[TEST] WorkerManager registry and stale detection...\n";

    raven::WorkerManager mgr;
    TEST_ASSERT(mgr.register_worker("w-1", "192.168.10.2"), "Register w-1");
    TEST_ASSERT(!mgr.register_worker("w-1", "192.168.10.2"), "Duplicate rejected");
    TEST_ASSERT(mgr.is_registered("w-1"), "w-1 is registered");

    // Initially not stale
    auto stale0 = mgr.stale_workers(std::chrono::seconds(1));
    TEST_ASSERT(stale0.empty(), "Worker should not be stale immediately");

    // Stale with 0 second timeout
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    auto stale1 = mgr.stale_workers(std::chrono::seconds(0));
    TEST_ASSERT(stale1.size() == 1 && stale1[0] == "w-1", "w-1 detected stale");

    mgr.heartbeat("w-1");
    auto fresh = mgr.stale_workers(std::chrono::seconds(1));
    TEST_ASSERT(fresh.empty(), "Heartbeat refreshed timestamp");

    mgr.remove_worker("w-1");
    TEST_ASSERT(!mgr.is_registered("w-1"), "w-1 removed");

    g_tests_run++;
    std::cout << "       -> PASSED\n";
}

static void test_security_cryptography() {
    std::cout << "[TEST] Security module (DH, AES-128, RSA)...\n";

    using namespace raven::security;

    // 1. Diffie-Hellman
    DHParams params = default_dh_params();
    DHKeyPair alice = dh_generate(params);
    DHKeyPair bob   = dh_generate(params);
    uint64_t s_alice = dh_compute_shared(params, bob.public_key, alice.private_key);
    uint64_t s_bob   = dh_compute_shared(params, alice.public_key, bob.private_key);
    TEST_ASSERT(s_alice == s_bob, "DH shared secrets must agree");

    // 2. AES-128 CBC Encrypt / Decrypt
    auto key = derive_aes_key(s_alice);
    std::string original = "SUBMIT|HASH|Sensitive Network Task";
    auto encrypted = aes_encrypt(key, original);
    TEST_ASSERT(!encrypted.empty() && encrypted.size() % 16 == 0, "AES ciphertext block aligned");
    std::string decrypted = aes_decrypt(key, encrypted);
    TEST_ASSERT(decrypted == original, "AES decrypted text must match original");

    // 3. RSA Sign & Verify
    RSAKeyPair rsa = rsa_generate_demo_keypair();
    uint64_t data_hash = simple_hash("RAVEN Public Key Exchange Authentication");
    uint64_t sig = rsa_sign(rsa, data_hash);
    TEST_ASSERT(rsa_verify(rsa.n, rsa.e, data_hash, sig), "RSA signature verification succeeds");
    TEST_ASSERT(!rsa_verify(rsa.n, rsa.e, data_hash + 1, sig), "Tampered hash fails verification");

    g_tests_run++;
    std::cout << "       -> PASSED\n";
}

static void test_executor_tasks() {
    std::cout << "[TEST] Executor tasks execution...\n";

    raven::Executor exec;

    auto r_echo = exec.execute("ECHO", "ping");
    TEST_ASSERT(r_echo.success && r_echo.output == "ping", "ECHO test");

    auto r_upper = exec.execute("TOUPPER", "raven network");
    TEST_ASSERT(r_upper.success && r_upper.output == "RAVEN NETWORK", "TOUPPER test");

    auto r_count = exec.execute("COUNT", "hello world foo");
    TEST_ASSERT(r_count.success && r_count.output.find("words=3") != std::string::npos, "COUNT test");

    auto r_fail = exec.execute("FAIL", "");
    TEST_ASSERT(!r_fail.success, "FAIL test returns false");

    g_tests_run++;
    std::cout << "       -> PASSED\n";
}

int main() {
    std::cout << "========================================================\n"
              << "  RAVEN Unit & Integration Test Suite\n"
              << "========================================================\n";

    test_protocol_codecs();
    test_job_queue_lifecycle();
    test_job_queue_retry_and_failover();
    test_worker_manager();
    test_security_cryptography();
    test_executor_tasks();

    std::cout << "\n[SUCCESS] All " << g_tests_run << " test suites passed flawlessly!\n";
    return 0;
}
