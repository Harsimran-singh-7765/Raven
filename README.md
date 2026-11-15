# RAVEN: Reliable Asynchronous Virtual Execution Network

A high-performance, fault-tolerant distributed job queue system engineered from first principles across all layers of the TCP/IP network stack in C++17.

---

## Table of Contents

- [Overview](#overview)
- [Architecture](#architecture)
- [Network Protocol Specification](#network-protocol-specification)
- [Interactive Course & Documentation](#interactive-course--documentation)
- [Experimental Benchmarks](#experimental-benchmarks)
- [Repository Structure](#repository-structure)
- [Building and Running](#building-and-running)
- [Automated Verification Suite](#automated-verification-suite)
- [License](#license)

---

## Overview

RAVEN is a distributed task orchestration framework designed to demonstrate end-to-end computer networking and operating systems principles:

- **Application Layer Protocol:** Custom 8-byte length-prefixed binary wire framing with pipe-delimited payload marshaling and atomic single-buffer socket transmission.
- **Hybrid Transport Layer:**
  - **TCP (Port 7777):** Connection-oriented, persistent communication for reliable job submission, worker dispatch, status polling, and result acknowledgments.
  - **UDP (Port 7778):** Low-overhead, connectionless datagram channel for 1-second periodic worker liveness heartbeats.
- **Concurrency & Synchronization:** Thread-per-connection architecture on the central dispatcher utilizing `std::mutex` and `std::condition_variable` to eliminate CPU spinning and race conditions.
- **Fault Tolerance & Watchdog:** Background watchdog daemon monitoring worker liveness timestamps. Disconnects or missed heartbeats exceeding 4 seconds trigger automatic in-flight task failover and queue re-insertion (with exponential retry budgeting up to 3 attempts).
- **Network Security Suite:**
  - **Diffie-Hellman Key Agreement:** Dynamic shared secret establishment over untrusted subnets.
  - **AES-128 (CBC Mode):** Full encryption/decryption with PKCS#7 block padding for payload confidentiality.
  - **RSA Digital Signatures:** Server authentication to prevent Man-in-the-Middle (MITM) key substitution attacks.

---

## Architecture

```
                    +---------------------------+
                    |    Producer Client CLI    |
                    |      (client/src/)        |
                    +-------------+-------------+
                                  |
                   TCP:7777       |  SUBMIT / STATUS
                                  v
                    +-------------+-------------+
                    |    Central RAVEN Server   |
                    |      (server/src/)        |
                    |                           |
                    |  - Thread-per-connection  |
                    |  - FIFO Thread-Safe Queue |
                    |  - 4s Watchdog Daemon     |
                    +-------+-------------+-----+
                            |             ^
             TCP:7777       |             |  UDP:7778
             JOB_DATA / DONE|             |  1s Heartbeat Pulse
                            v             |
                    +-------+-------------+-----+
                    |   Distributed Worker(s)   |
                    |      (worker/src/)        |
                    |  - Local Task Executor    |
                    |  - Auto Reconnect Backoff |
                    +---------------------------+
```

---

## Network Protocol Specification

### Wire Frame Structure

Each application-layer frame consists of an exact 8-byte packed binary header followed immediately by `payload_len` bytes:

| Offset (Bytes) | Field | Type | Description |
|---|---|---|---|
| 0 - 1 | `magic[2]` | `uint8_t[2]` | Magic identification bytes `0x52`, `0x41` (`'R'`, `'A'`) |
| 2 | `version` | `uint8_t` | Protocol version (`0x01`) |
| 3 | `command` | `uint8_t` | Command opcode identifier |
| 4 - 7 | `payload_len` | `uint32_t` | Big-endian payload size in bytes (`htonl` encoded) |
| 8 - N | `payload` | `char[]` | Pipe-delimited UTF-8 payload data |

### Command Opcodes

| Opcode | Identifier | Direction | Payload Schema | Description |
|---|---|---|---|---|
| `0x01` | `SUBMIT` | Client -> Server | `task_type\|data` | Submit new work to the FIFO queue |
| `0x02` | `STATUS` | Client -> Server | `job_id` | Query current status of a job |
| `0x03` | `REGISTER` | Worker -> Server | `worker_id` | Register worker instance in server table |
| `0x04` | `FETCH` | Worker -> Server | (empty) | Block worker socket until work is available |
| `0x05` | `DONE` | Worker -> Server | `job_id\|result` | Report successful task completion |
| `0x06` | `FAIL` | Worker -> Server | `job_id\|reason` | Report execution error triggering retry |
| `0x07` | `HEARTBEAT`| Worker -> Server | `worker_id` | Periodic UDP datagram to port 7778 |
| `0x10` | `JOB_ID` | Server -> Client | `job_id` | Returns newly allocated task identifier |
| `0x11` | `JOB_DATA` | Server -> Worker | `job_id\|task_type\|data`| Dispatches job for local execution |
| `0x12` | `JOB_STATUS_RESP`| Server -> Client | `status\|result` | Returns snapshot of task state |
| `0x13` | `OK` | Server -> Peer | `message` | General success acknowledgment |
| `0x14` | `ERR` | Server -> Peer | `error_details` | Protocol error notification |
| `0x15` | `NO_JOB` | Server -> Worker | (empty) | Notification of server shutdown |

---

## Interactive Course & Documentation

An interactive single-page visual course is bundled in `raven-course/index.html`. It provides step-by-step packet flow animations, group communication traces, code-with-English side-by-side translations, and interactive quizzes.

![Course Preview](docs/images/course_preview.png)

To open the course locally:

```bash
xdg-open raven-course/index.html
```

---

## Experimental Benchmarks

Empirical performance evaluation across workloads, link latency, packet loss, and routing failover.

| Experiment | Metric Evaluated | Observed Characteristic |
|---|---|---|
| **E1: Workload Scaling** | Worker Pool vs. Throughput | Near-linear scaling across 1 to 8 workers with socket scheduling overhead. |
| **E2: Link Latency** | Network Delay vs. Completion | Completion time scales proportionally with propagation delay. |
| **E3: Packet Loss** | Drop Rate vs. TCP Retransmissions | Retransmission counts scale predictably under congested subnets. |
| **E4: Router Convergence**| Static vs. Dynamic Failover | Dynamic link recovery converges significantly faster during routing disruption. |

### Performance Evaluation Charts

| E1: Workload Scaling | E2: Delay vs Completion |
|---|---|
| ![E1 Load Throughput](experiments/E1_load_throughput.png) | ![E2 Delay Completion](experiments/E2_delay_completion_time.png) |

| E3: Packet Loss Retransmissions | E4: Routing Link Failover |
|---|---|
| ![E3 Packet Loss](experiments/E3_packet_loss_retransmissions.png) | ![E4 Routing Failover](experiments/E4_routing_failover.png) |

---

## Repository Structure

```
RAVEN/
├── CMakeLists.txt              # Top-level CMake configuration
├── build.sh                    # Linux / POSIX compilation script
├── build.bat                   # Windows MSYS2 UCRT64 compilation script
├── run_demo.bat                # Automated multi-terminal cluster launcher (Windows)
├── LICENSE                     # MIT License
├── README.md                   # Project documentation
│
├── common/                     # Core framing and network abstraction
│   ├── include/raven/
│   │   ├── commands.h          # Command codes and opcode definitions
│   │   ├── protocol.h          # Centralized payload serializers and codecs
│   │   ├── job.h               # Job structure and lifecycle states
│   │   ├── message.h           # Packed binary header definition
│   │   └── socket_utils.h      # Cross-platform socket wrapper
│   └── src/
│       ├── message.cpp         # Atomic single-buffer send/receive logic
│       └── socket_utils.cpp    # POSIX / Winsock socket implementation
│
├── server/                     # Dispatcher and queue server
│   └── src/
│       ├── main.cpp            # Server entry point
│       ├── server.h / .cpp     # TCP accept loop, thread management, UDP listener
│       ├── job_queue.h / .cpp  # Mutex and condition-variable protected queue
│       ├── worker_manager.h / .cpp # Worker registry and heartbeat tracking
│       └── protocol_parser.h / .cpp # Dispatcher and payload routing
│
├── worker/                     # Distributed execution node
│   └── src/
│       ├── main.cpp            # Worker entry point
│       ├── worker.h / .cpp     # Fetch loop and background UDP heartbeat thread
│       └── executor.h / .cpp   # Task executors (ECHO, TOUPPER, HASH, SLEEP, FAIL)
│
├── client/                     # Producer CLI client
│   └── src/
│       ├── main.cpp            # CLI interface (submit, status, poll)
│       └── raven_client.h / .cpp # Synchronous network client API
│
├── security/                   # Phase 4 cryptographic suite
│   ├── include/
│   │   └── raven_security.h    # Cryptographic API definitions
│   └── src/
│       ├── dh_key_exchange.cpp # Modular exponentiation and Diffie-Hellman
│       ├── aes.cpp             # AES-128 CBC encryption with PKCS#7 padding
│       ├── rsa_auth.cpp        # RSA digital signature generation and verification
│       └── main.cpp            # Standalone security verification CLI
│
├── tests/                      # Automated unit and integration test suite
│   ├── CMakeLists.txt          # Test build target configuration
│   └── main.cpp                # Comprehensive verification scenarios
│
├── experiments/                # Benchmark artifacts and plots
├── raven-course/               # Interactive educational course and visualizer
└── scripts/                    # Benchmark generation and NS-2 simulation scripts
```

---

## Building and Running

### Prerequisites

- C++17 compatible compiler (`g++` >= 9.0 or `clang++` >= 10.0)
- CMake >= 3.16
- Standard POSIX sockets (Linux / macOS) or Winsock2 (Windows)

### Linux Build

```bash
chmod +x build.sh
./build.sh
```

All compiled binaries will be output to `build/bin/`.

### Starting the Cluster

#### Terminal 1 — Server
```bash
./build/bin/raven_server
```

#### Terminal 2 — Worker
```bash
./build/bin/raven_worker worker-1 localhost 7777
```

#### Terminal 3 — Client
```bash
# Submit a job
./build/bin/raven_client submit localhost 7777 TOUPPER "computer networks"

# Poll until completion
./build/bin/raven_client poll localhost 7777 job-000001
```

---

## Automated Verification Suite

RAVEN includes a standalone test executable verifying protocol codecs, queue synchronization, crash failover, worker stale detection, and cryptographic primitives without requiring a live cluster setup:

```bash
./build/bin/raven_tests
```

Expected output:

```
========================================================
  RAVEN Unit & Integration Test Suite
========================================================
[TEST] Protocol payload codecs roundtrip...             -> PASSED
[TEST] JobQueue lifecycle and FIFO dispatch...         -> PASSED
[TEST] JobQueue retries and crashed worker requeue...   -> PASSED
[TEST] WorkerManager registry and stale detection...    -> PASSED
[TEST] Security module (DH, AES-128, RSA)...            -> PASSED
[TEST] Executor tasks execution...                      -> PASSED

[SUCCESS] All 6 test suites passed flawlessly!
```

---

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.
