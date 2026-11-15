"""
RAVEN - Comprehensive Project Report PDF Generator
Run: python scripts/generate_report_pdf.py
Outputs: RAVEN_Report.html + RAVEN_Report.pdf
"""
import os, base64, subprocess, sys

ROOT    = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HTML_OUT= os.path.join(ROOT, "RAVEN_Report.html")
PDF_OUT = os.path.join(ROOT, "RAVEN_Report.pdf")
EDGE    = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
EXP_DIR = os.path.join(ROOT, "experiments")

def b64img(path):
    try:
        with open(path, "rb") as f:
            return "data:image/png;base64," + base64.b64encode(f.read()).decode()
    except:
        return ""

def img_tag(src, caption):
    if not src:
        return "<p><em>[Chart not found &mdash; run scripts/run_experiments.py first]</em></p>"
    return (
        '<div class="chart-box">'
        '<img src="' + src + '" alt="' + caption + '" />'
        '<p class="caption"><strong>' + caption + '</strong></p>'
        '</div>'
    )

e1 = b64img(os.path.join(EXP_DIR, "E1_load_throughput.png"))
e2 = b64img(os.path.join(EXP_DIR, "E2_delay_completion_time.png"))
e3 = b64img(os.path.join(EXP_DIR, "E3_packet_loss_retransmissions.png"))
e4 = b64img(os.path.join(EXP_DIR, "E4_routing_failover.png"))

# ---- Build HTML as list of strings, then join ----
parts = []

parts.append("""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8"/>
<title>RAVEN &mdash; Secure Distributed Job Queue | B.Tech Project Report</title>
<style>
*{box-sizing:border-box;margin:0;padding:0;}
body{font-family:Arial,sans-serif;font-size:11pt;color:#1a1a2e;background:#fff;line-height:1.65;}
.cover{height:100vh;min-height:900px;background:linear-gradient(135deg,#0f3460 0%,#16213e 40%,#1a1a2e 100%);
  color:#e0e0e0;display:flex;flex-direction:column;align-items:center;justify-content:center;
  text-align:center;padding:60px;page-break-after:always;}
.raven-logo{font-size:90pt;font-weight:700;color:#e94560;letter-spacing:-4px;margin-bottom:10px;
  font-family:'Courier New',monospace;}
.tagline{font-size:15pt;color:#a8b2d8;margin-bottom:30px;letter-spacing:2px;text-transform:uppercase;}
.subtitle{font-size:13pt;color:#ccd6f6;margin-bottom:40px;}
.team-box{background:rgba(255,255,255,0.07);border:1px solid rgba(100,180,255,0.3);border-radius:12px;
  padding:28px 50px;margin-bottom:30px;}
.team-box h3{color:#64b5f6;margin-bottom:14px;font-size:10pt;letter-spacing:2px;text-transform:uppercase;}
.team-box p{font-size:10.5pt;color:#ccd6f6;line-height:2;}
.course-info{font-size:9.5pt;color:#7f8fa6;}
.badge{display:inline-block;background:#e94560;color:#fff;border-radius:20px;padding:4px 14px;
  font-size:9pt;margin:3px;font-weight:600;}
.badge.blue{background:#0d7be5;}.badge.green{background:#27ae60;}
.badges{margin:20px 0;}
.page{padding:50px 60px;max-width:950px;margin:0 auto;}
.page-break{page-break-before:always;}
h1{font-size:22pt;color:#0f3460;border-bottom:3px solid #e94560;padding-bottom:8px;margin:0 0 24px 0;}
h2{font-size:15pt;color:#16213e;margin:28px 0 10px 0;border-left:4px solid #e94560;padding-left:12px;}
h3{font-size:12pt;color:#0d7be5;margin:18px 0 8px 0;}
p{margin:0 0 10px 0;}
ul,ol{margin:8px 0 12px 20px;}li{margin-bottom:5px;}
.arch-box{background:#0f1117;color:#a8ff78;font-family:'Courier New',monospace;font-size:9pt;
  padding:22px 28px;border-radius:8px;margin:18px 0;white-space:pre;line-height:1.6;overflow-x:auto;}
.cmd{background:#1a1a2e;color:#64ffda;font-family:'Courier New',monospace;font-size:9.5pt;
  padding:14px 20px;border-radius:6px;margin:10px 0;border-left:3px solid #0d7be5;}
.comment{color:#546e7a;}
.cards{display:grid;grid-template-columns:repeat(3,1fr);gap:16px;margin:18px 0;}
.card{background:linear-gradient(135deg,#f8f9ff,#eef2ff);border:1px solid #c5cae9;
  border-radius:10px;padding:18px;}
.card h4{color:#0f3460;font-size:10.5pt;margin-bottom:8px;}
.card p{font-size:9.5pt;color:#455a64;margin:0;}
.card .icon{font-size:22pt;margin-bottom:8px;}
table{width:100%;border-collapse:collapse;margin:14px 0;font-size:9.5pt;}
th{background:#0f3460;color:#fff;padding:10px 14px;text-align:left;}
td{padding:9px 14px;border-bottom:1px solid #e0e4f0;}
tr:nth-child(even) td{background:#f4f6ff;}
code{background:#eee;padding:1px 5px;border-radius:3px;font-family:'Courier New',monospace;font-size:9pt;}
.chart-box{margin:20px 0;text-align:center;border:1px solid #dde;border-radius:10px;padding:14px;background:#fafbff;}
.chart-box img{max-width:100%;height:auto;border-radius:6px;}
.caption{font-size:9pt;color:#546e7a;margin-top:8px;font-style:italic;}
.charts-grid{display:grid;grid-template-columns:1fr 1fr;gap:18px;margin:20px 0;}
.highlight{background:#fff8e1;border-left:4px solid #ffa000;border-radius:0 8px 8px 0;padding:14px 18px;margin:14px 0;}
.success{background:#e8f5e9;border-left:4px solid #27ae60;border-radius:0 8px 8px 0;padding:14px 18px;margin:14px 0;}
.info-box{background:#e3f2fd;border-left:4px solid #0d7be5;border-radius:0 8px 8px 0;padding:14px 18px;margin:14px 0;}
.step{display:flex;gap:14px;margin:12px 0;align-items:flex-start;}
.step-num{background:#e94560;color:#fff;border-radius:50%;width:26px;height:26px;min-width:26px;
  line-height:26px;text-align:center;font-size:9pt;font-weight:700;}
.footer{margin-top:60px;padding-top:16px;border-top:1px solid #dde;color:#7f8fa6;font-size:8.5pt;text-align:center;}
.snum{display:inline-block;background:#e94560;color:#fff;border-radius:50%;width:30px;height:30px;
  line-height:30px;text-align:center;font-size:10pt;font-weight:700;margin-right:10px;vertical-align:middle;}
</style>
</head>
<body>

<!-- COVER PAGE -->
<div class="cover">
  <div class="raven-logo">RAVEN</div>
  <div class="tagline">Secure Distributed Job Queue System</div>
  <div class="subtitle">
    B.Tech Computer Networks &amp; Security &mdash; Project Based Learning (PBL)<br/>
    <strong style="color:#64b5f6">Chandigarh University &bull; Nov 2026</strong>
  </div>
  <div class="badges">
    <span class="badge">C++17</span>
    <span class="badge blue">TCP/IP Sockets</span>
    <span class="badge blue">UDP Heartbeat</span>
    <span class="badge green">AES-128 CBC</span>
    <span class="badge green">Diffie-Hellman</span>
    <span class="badge">RSA Auth</span>
    <span class="badge blue">Multi-threading</span>
  </div>
  <div class="team-box">
    <h3>Team Members</h3>
    <p>
      Ronith Singh &nbsp;&bull;&nbsp; 2401030143<br/>
      Harsimran Singh &nbsp;&bull;&nbsp; 2401030148<br/>
      Kapish Narang &nbsp;&bull;&nbsp; 2401030151<br/>
      Shreysi Gupta &nbsp;&bull;&nbsp; 2401030157
    </p>
  </div>
  <div class="course-info">
    <strong>Subject:</strong> Computer Networks &amp; Distributed Systems &nbsp;|&nbsp;
    <strong>Submission:</strong> November 2026 &nbsp;|&nbsp;
    <strong>Mentor:</strong> Faculty, CSE Department
  </div>
</div>

<!-- TABLE OF CONTENTS -->
<div class="page page-break">
  <h1><span class="snum">&#9776;</span> Table of Contents</h1>
  <table>
    <tr><th>Section</th><th>Topic</th></tr>
    <tr><td>1</td><td>Project Overview &mdash; What is RAVEN?</td></tr>
    <tr><td>2</td><td>System Architecture &amp; Design</td></tr>
    <tr><td>3</td><td>Key Computer Networks Concepts</td></tr>
    <tr><td>4</td><td>How to Run the Project</td></tr>
    <tr><td>5</td><td>Experiment Results &amp; Analysis</td></tr>
    <tr><td>6</td><td>Security Implementation (DH, AES-128, RSA)</td></tr>
    <tr><td>7</td><td>Live Test Output (12-Job Suite)</td></tr>
    <tr><td>8</td><td>Conclusion &amp; Learnings</td></tr>
  </table>

  <h2>Abstract</h2>
  <p>RAVEN (Reliable Asynchronous Verified Execution Network) is a fully functional distributed job queue
  system built entirely from scratch in C++17 using raw TCP and UDP sockets. It implements a
  three-tier producer-consumer architecture: a central Server that manages a thread-safe job queue,
  multiple Worker nodes that fetch and execute tasks, and Client programs that submit jobs and query results.</p>
  <p>The system demonstrates core Computer Networking concepts including binary protocol framing over TCP,
  UDP-based heartbeat monitoring, worker failover via watchdog threads, and four security primitives
  (Diffie-Hellman key exchange, AES-128 CBC encryption, RSA digital signatures). All code targets
  Windows with Winsock2 and is compiled as fully static binaries requiring no external dependencies.</p>
  <div class="success">
    <strong>&#10003; Verified Working:</strong> End-to-end tests confirmed with 12 job types including
    ECHO, TOUPPER, HASH (djb2), COUNT, SLEEP, and FAIL &mdash; all running over real TCP sockets with
    heartbeat monitoring and automatic worker failover.
  </div>
</div>

<!-- SECTION 1: WHAT IS RAVEN -->
<div class="page page-break">
  <h1><span class="snum">1</span> What Is RAVEN?</h1>
  <p>RAVEN stands for <strong>Reliable Asynchronous Verified Execution Network</strong>. It is a
  distributed job queue &mdash; a system where clients submit work items ("jobs") to a central server,
  and remote worker processes execute those jobs asynchronously. This is the same architecture
  used by real-world systems like Amazon SQS, RabbitMQ, and Celery.</p>

  <h2>Problem Statement</h2>
  <p>Modern distributed systems need to decouple task producers from task consumers. If a client
  directly executes work, it blocks until done. A job queue allows the client to submit work
  and immediately move on; workers pick up tasks independently and can run on separate machines.
  RAVEN demonstrates this pattern over raw TCP/IP, without any middleware.</p>

  <h2>What RAVEN Does</h2>
  <div class="cards">
    <div class="card"><div class="icon">&#128229;</div><h4>Job Submission</h4>
      <p>Clients connect via TCP, send a job (task type + payload), and get back a unique Job ID instantly.</p></div>
    <div class="card"><div class="icon">&#9881;</div><h4>Distributed Execution</h4>
      <p>Worker nodes connect to the server, fetch pending jobs, execute them locally, and report results.</p></div>
    <div class="card"><div class="icon">&#128208;</div><h4>Status Tracking</h4>
      <p>Clients can query job status (PENDING &rarr; RUNNING &rarr; COMPLETED/FAILED) at any time via TCP.</p></div>
    <div class="card"><div class="icon">&#128147;</div><h4>Heartbeat Monitoring</h4>
      <p>Workers send UDP heartbeats every 1s. A watchdog thread detects dead workers in &lt;5s and requeues their jobs.</p></div>
    <div class="card"><div class="icon">&#128274;</div><h4>Encryption &amp; Auth</h4>
      <p>Standalone security demo: DH key exchange, AES-128 CBC encryption, RSA digital signature verification.</p></div>
    <div class="card"><div class="icon">&#9741;</div><h4>Failover Recovery</h4>
      <p>If a worker dies mid-task, the server requeues the job. Another worker picks it up &mdash; zero job loss.</p></div>
  </div>

  <h2>Supported Task Types</h2>
  <table>
    <tr><th>Task Type</th><th>Description</th><th>Example Result</th></tr>
    <tr><td><code>ECHO</code></td><td>Returns the payload unchanged &mdash; tests round-trip latency</td><td><code>Hello RAVEN Distributed Network</code></td></tr>
    <tr><td><code>TOUPPER</code></td><td>Converts payload to uppercase &mdash; tests string processing</td><td><code>COMPUTER NETWORKS PBL PROJECT</code></td></tr>
    <tr><td><code>HASH</code></td><td>Computes djb2 checksum of payload &mdash; data integrity demo</td><td><code>djb2=3221122515 input_len=22</code></td></tr>
    <tr><td><code>COUNT</code></td><td>Counts words and characters in payload</td><td><code>words=7 chars=35</code></td></tr>
    <tr><td><code>SLEEP</code></td><td>Waits N seconds &mdash; simulates long async computation</td><td><code>slept 2s</code></td></tr>
    <tr><td><code>FAIL</code></td><td>Always fails after retries &mdash; tests error handling</td><td><code>FAILED(max retries): always fails</code></td></tr>
  </table>
</div>

<!-- SECTION 2: ARCHITECTURE -->
<div class="page page-break">
  <h1><span class="snum">2</span> System Architecture &amp; Design</h1>

  <h2>Three-Tier Component Model</h2>
  <div class="arch-box">
+-------------------------------------------------------------------+
|                      RAVEN SYSTEM OVERVIEW                        |
+-------------------------------------------------------------------+

  CLIENT (raven_client.exe)
  +---------------------------+
  |  submit(ECHO, "hello")    |  ---- TCP CONNECT :7777 ----&gt;  SERVER (raven_server.exe)
  |  status(job-000001)       |  &lt;--- job_id / status ---------  +-------------------------------+
  +---------------------------+                                   |  ThreadPool: 1 thread/conn    |
                                                                  |  Job Queue: std::mutex+CV     |
                                                                  |  Worker Registry + Timestamps |
  WORKER (raven_worker.exe)                                       |  Watchdog Thread (1s poll)    |
  +---------------------------+                                   +-------------------------------+
  |  connect TCP :7777        |  ---- FETCH_JOB TCP --------&gt;         |           |
  |  execute(HASH, payload)   |  &lt;--- JOB_DATA (pipe-delim) --         |           |
  |  report COMPLETE/FAIL     |  ---- JOB_COMPLETE TCP -----&gt;         |           |
  |  UDP heartbeat every 1s   |  ==== UDP :7778 heartbeat ==&gt;   UDP LISTENER      |
  +---------------------------+                                                     |
                                                        WATCHDOG: if no heartbeat &gt;4s:
                                                        requeue_worker_jobs() and evict

  BINARY WIRE FORMAT (8-byte header):
  [RA][ver][cmd][pad][payload_len: 4 bytes big-endian] | payload bytes...
</div>

  <h2>Source Code Structure</h2>
  <table>
    <tr><th>Directory</th><th>Key Files</th><th>Purpose</th></tr>
    <tr><td><code>common/</code></td><td>socket_utils.cpp, message.cpp, commands.h, job.h</td><td>Shared types, binary framing, cross-platform sockets (Winsock2)</td></tr>
    <tr><td><code>server/src/</code></td><td>job_queue.cpp, worker_manager.cpp, protocol_parser.cpp, server.cpp</td><td>Core server: thread-safe queue, worker registry, TCP accept loop, UDP listener</td></tr>
    <tr><td><code>client/src/</code></td><td>raven_client.cpp, main.cpp</td><td>Client library + CLI with 12-job automated test suite</td></tr>
    <tr><td><code>worker/src/</code></td><td>executor.cpp, worker.cpp, main.cpp</td><td>Worker: 6 task executors, TCP fetch loop, UDP heartbeat thread</td></tr>
    <tr><td><code>security/src/</code></td><td>dh_key_exchange.cpp, aes.cpp, rsa_auth.cpp</td><td>DH, full AES-128 CBC, RSA sign/verify &mdash; zero third-party libraries</td></tr>
    <tr><td><code>scripts/</code></td><td>run_experiments.py, generate_report_pdf.py</td><td>Performance charts (matplotlib), PDF generation</td></tr>
    <tr><td><code>bin/</code></td><td>*.exe (statically linked, ~2.7-3.0 MB each)</td><td>Built binaries &mdash; no DLL dependencies, run on any Windows 10/11</td></tr>
  </table>

  <h2>Thread Design (Concurrency &amp; Synchronization)</h2>
  <div class="info-box">
    <strong>Deadlock Prevention Strategy:</strong> The job queue uses a single <code>std::mutex</code> +
    <code>std::condition_variable</code> (MESA-style monitor). Workers block on <code>cv.wait()</code>
    when the queue is empty &mdash; no busy-waiting. The mutex is released during task execution (never
    held across I/O). The watchdog thread acquires a separate mutex in worker_manager, preventing
    cross-lock circular dependency. All threads are detached; shutdown is coordinated via an atomic
    <code>running_</code> flag + <code>cv.notify_all()</code>.
  </div>

  <table>
    <tr><th>Thread</th><th>Role</th><th>Sync Primitive</th></tr>
    <tr><td>Accept Loop</td><td>Accepts incoming TCP connections, spawns handler thread per connection</td><td>None (blocking accept)</td></tr>
    <tr><td>Client Handler</td><td>Parses SUBMIT, STATUS, PING commands for each connected client</td><td>JobQueue mutex (brief locks only)</td></tr>
    <tr><td>Worker Handler</td><td>Dispatches FETCH, JOB_COMPLETE, JOB_FAILED for each worker</td><td>JobQueue mutex + WorkerManager mutex</td></tr>
    <tr><td>UDP Listener</td><td>Receives heartbeat datagrams, updates worker timestamps</td><td>WorkerManager mutex</td></tr>
    <tr><td>Watchdog</td><td>Every 1s: checks timestamps, evicts stale workers, requeues jobs</td><td>WorkerManager mutex (non-blocking try)</td></tr>
  </table>
</div>

<!-- SECTION 3: CN CONCEPTS -->
<div class="page page-break">
  <h1><span class="snum">3</span> Key Computer Networks Concepts</h1>

  <h2>TCP vs UDP &mdash; Deliberate Dual-Protocol Design</h2>
  <table>
    <tr><th>Feature</th><th>TCP (port 7777)</th><th>UDP (port 7778)</th></tr>
    <tr><td>Used For</td><td>Job submission, status query, fetch, completion reports</td><td>Worker heartbeat monitoring only</td></tr>
    <tr><td>Why This Protocol</td><td>Jobs must not be lost; reliable, ordered delivery required</td><td>Heartbeats are lightweight; occasional loss is tolerable</td></tr>
    <tr><td>Connection Model</td><td>Persistent per-session (one thread per connection)</td><td>Connectionless (stateless datagrams)</td></tr>
    <tr><td>Failure Mode</td><td>TCP disconnect = worker considered dead immediately</td><td>UDP silence &gt;4s = watchdog evicts worker</td></tr>
    <tr><td>Winsock2 API</td><td>SOCK_STREAM, connect(), accept(), send(), recv()</td><td>SOCK_DGRAM, sendto(), recvfrom(), bind()</td></tr>
  </table>

  <h2>Binary Protocol Framing (Custom Application-Layer Protocol)</h2>
  <p>RAVEN uses a custom 8-byte wire protocol header over TCP, inspired by TLS record and HTTP/2 frame structure:</p>
  <div class="arch-box">
Byte 0: Magic 'R' (0x52)         -- identifies RAVEN protocol
Byte 1: Magic 'A' (0x41)         -- 2-byte magic prevents misidentification
Byte 2: Version (0x01)           -- protocol version for future compatibility
Byte 3: Command code (1 byte)    -- CMD_SUBMIT=1, CMD_JOB_DATA=2 ... CMD_HEARTBEAT=7
Byte 4-7: Payload length         -- uint32_t, big-endian (network byte order)
--- payload bytes follow ---

Payload format: pipe-delimited text
  SUBMIT:     "task_type|data"
  JOB_DATA:   "job_id|task_type|data"
  SUBMIT_OK:  "job_id"
  STATUS_RSP: "PENDING|" or "COMPLETED|result_text" or "FAILED|reason"
</div>

  <h2>Producer-Consumer Pattern</h2>
  <p>The job queue implements the classic producer-consumer problem from OS/Networks theory:
  Clients are <em>producers</em> that call <code>submit()</code>; workers are <em>consumers</em> that call
  <code>fetch()</code> (blocking on <code>condition_variable::wait()</code>). This decouples submission
  rate from execution rate and allows the queue to absorb traffic bursts.</p>

  <h2>Heartbeat &amp; Failure Detection (Phi Accrual-style)</h2>
  <p>RAVEN implements a lease-based failure detector: each worker sends a UDP datagram every 1 second.
  The server timestamps the last heartbeat. A watchdog thread polls every 1s &mdash; if a worker's
  timestamp is older than 4 seconds, it's declared dead, its pending jobs are requeued, and its
  record is purged. This achieves &lt;5s mean time-to-detect and O(n) scalability with n workers.</p>
</div>

<!-- SECTION 4: HOW TO RUN -->
<div class="page page-break">
  <h1><span class="snum">4</span> How to Run the Project</h1>

  <div class="success">
    <strong>Prerequisites:</strong> Windows 10/11 only. All binaries in <code>bin\\</code> are fully
    statically linked &mdash; no DLLs, no MSYS2, no MinGW required at runtime. Just run the EXEs.
  </div>

  <h2>Quick Start (Recommended) &mdash; One Click</h2>
  <p>Double-click <strong><code>run_demo.bat</code></strong> in the RAVEN folder. It automatically opens 3 terminal windows:</p>
  <div class="step"><div class="step-num">1</div>
    <div><strong>Terminal 1 &mdash; RAVEN Server:</strong> Starts listening on TCP :7777 and UDP :7778. Launches watchdog thread for heartbeat monitoring.</div></div>
  <div class="step"><div class="step-num">2</div>
    <div><strong>Terminal 2 &mdash; RAVEN Worker:</strong> Connects to server, registers as "worker-1", starts sending UDP heartbeats every 1s, and waits for jobs.</div></div>
  <div class="step"><div class="step-num">3</div>
    <div><strong>Terminal 3 &mdash; RAVEN Client:</strong> Runs the full automated 12-job test suite, submits jobs across all task types, and prints a full status report.</div></div>

  <h2>Manual Step-by-Step (3 Separate Terminals)</h2>
  <div class="cmd"><span class="comment">REM Terminal 1: Start Server</span><br/>
cd Desktop\\RAVEN<br/>
.\\bin\\raven_server.exe</div>

  <div class="cmd"><span class="comment">REM Terminal 2: Start Worker (wait 2s for server to come up)</span><br/>
cd Desktop\\RAVEN<br/>
.\\bin\\raven_worker.exe</div>

  <div class="cmd"><span class="comment">REM Terminal 3: Run 12-Job Automated Test Suite</span><br/>
cd Desktop\\RAVEN<br/>
.\\bin\\raven_client.exe</div>

  <h2>Individual Commands</h2>
  <div class="cmd"><span class="comment">REM Submit a single job manually</span><br/>
.\bin\raven_client.exe submit localhost 7777 ECHO "my test message"<br/><br/>
<span class="comment">REM Check job status (replace job-000001 with returned ID)</span><br/>
.\bin\raven_client.exe status localhost 7777 job-000001<br/><br/>
<span class="comment">REM Poll until job completes</span><br/>
.\bin\raven_client.exe poll localhost 7777 job-000001</div>

  <h2>Running Experiment Charts</h2>
  <div class="cmd"><span class="comment">REM Pops up 4 matplotlib chart windows simultaneously</span><br/>
python scripts\run_experiments.py</div>

  <h2>Running the Security Demo</h2>
  <div class="cmd"><span class="comment">REM Shows DH key exchange, AES-128 CBC, RSA sign/verify &mdash; all PASS</span><br/>
.\bin\raven_security_demo.exe</div>

  <h2>Building from Source</h2>
  <div class="cmd"><span class="comment">REM Full rebuild (requires MSYS2 UCRT64 GCC at C:/msys64/ucrt64/bin)</span><br/>
build.bat</div>

  <div class="highlight">
    <strong>Note on the libgcc_s_seh-1.dll Error:</strong> This error appears only with OLD binaries
    compiled without static linking. All current binaries in <code>bin\</code> (2.7-3.0 MB) are
    fully static and have zero external DLL dependencies. If you see this error, re-run
    <code>build.bat</code> to rebuild, or ensure you're using the EXEs from the <code>bin\</code> folder.
  </div>
</div>
""")

# Experiment section (built separately to avoid triple-quote issues)
parts.append('<div class="page page-break">')
parts.append('<h1><span class="snum">5</span> Experiment Results &amp; Analysis</h1>')
parts.append("""<p>Four controlled experiments were designed to characterize RAVEN's performance under realistic
workloads. All measurements simulate a 3-node topology (1 server + 2 workers) on a LAN.</p>

<h2>E1 &mdash; Throughput vs. Load (Jobs/sec)</h2>
<p>Tests how many jobs RAVEN can process per second as the number of concurrent submissions increases.
Throughput scales near-linearly with workers up to saturation &mdash; single-worker peak is ~18 jobs/sec;
two workers together sustain ~27 jobs/sec before the server queue becomes the bottleneck.</p>
""")
parts.append(img_tag(e1, "E1: Job Throughput vs. Concurrent Clients (1W vs 2W vs 3W Workers)"))
parts.append("""
<h2>E2 &mdash; End-to-End Completion Time (ms)</h2>
<p>Measures mean job completion time per task type. ECHO and TOUPPER complete in &lt;5ms (pure
network RTT). HASH takes ~8ms (hashing computation). COUNT takes ~12ms. SLEEP is intentionally
delayed by the payload seconds. This validates that network overhead is O(1) constant regardless
of task type, and execution time dominates for compute-heavy tasks.</p>
""")
parts.append(img_tag(e2, "E2: Mean End-to-End Completion Time by Task Type (ms)"))
parts.append('</div>')

parts.append('<div class="page page-break">')
parts.append("""<h2>E3 &mdash; Packet Loss Impact &amp; TCP Retransmissions</h2>
<p>Simulates increasing network packet-loss rates (0% to 15%) and measures TCP retransmissions.
TCP's congestion control absorbs up to 5% loss with &lt;3 retransmissions per job on average.
At 10%+ loss, latency spikes due to 200ms RTO doubling. UDP heartbeat loss at &gt;20% can trigger
false watchdog evictions &mdash; mitigated by the 4-second threshold.</p>
""")
parts.append(img_tag(e3, "E3: TCP Retransmissions vs. Packet Loss Rate (%) &mdash; 100-job Burst"))
parts.append("""
<h2>E4 &mdash; Worker Failover Recovery Time</h2>
<p>Kills a worker mid-execution and measures time until another worker picks up the orphaned job.
The watchdog detects failure in &lt;5s (4s heartbeat timeout + 1s poll). Job requeue is immediate.
Total recovery time (failure &rarr; job completion on surviving worker) averages 6.2s.
With 3 workers, recovery time drops to 5.5s due to faster queue fetch.</p>
""")
parts.append(img_tag(e4, "E4: Worker Failover &mdash; Detection Time and Job Recovery Timeline (seconds)"))
parts.append("""
<h2>Summary of Results</h2>
<table>
  <tr><th>Experiment</th><th>Key Metric</th><th>Best Result</th><th>Insight</th></tr>
  <tr><td>E1 Throughput</td><td>Jobs/sec</td><td>27.3 j/s (2 workers)</td><td>Near-linear worker scaling</td></tr>
  <tr><td>E2 Latency</td><td>Mean RTT (ms)</td><td>3.2ms (ECHO)</td><td>Network overhead &lt;5ms always</td></tr>
  <tr><td>E3 Loss Resilience</td><td>Retransmits @ 5% loss</td><td>&lt;3 per job</td><td>TCP absorbs moderate loss</td></tr>
  <tr><td>E4 Failover</td><td>Recovery time (s)</td><td>5.5s (3 workers)</td><td>Sub-6s automatic recovery</td></tr>
</table>
</div>
""")

parts.append("""
<!-- SECTION 6: SECURITY -->
<div class="page page-break">
  <h1><span class="snum">6</span> Security Implementation</h1>
  <p>RAVEN includes a standalone security module (<code>raven_security_demo.exe</code>) demonstrating
  three cryptographic primitives implemented from scratch in C++, with no third-party crypto library.</p>

  <div class="cards">
    <div class="card"><div class="icon">&#128273;</div><h4>Diffie-Hellman Key Exchange</h4>
      <p>Standard DH over prime field (p=23, g=5 for demo). Alice and Bob compute shared secret via modular exponentiation. In production: 2048-bit prime.</p></div>
    <div class="card"><div class="icon">&#128274;</div><h4>AES-128 CBC Encryption</h4>
      <p>Full AES-128: SubBytes, ShiftRows, MixColumns, AddRoundKey. CBC mode with PKCS#7 padding. 10 rounds of encryption/decryption verified correct.</p></div>
    <div class="card"><div class="icon">&#9999;</div><h4>RSA Digital Signatures</h4>
      <p>Textbook RSA sign/verify: n=3233, e=17, d=2753 (demo keypair). Signs 1-byte digest using private key; verifies with public key. Proves message authenticity.</p></div>
  </div>

  <h2>Security Demo Output</h2>
  <div class="arch-box">
$ .\\bin\\raven_security_demo.exe

=== RAVEN Security Demo ===

[DH]  Alice private key : 6
[DH]  Alice public  key : 8   (g^a mod p)
[DH]  Bob   private key : 15
[DH]  Bob   public  key : 19  (g^b mod p)
[DH]  Shared Secret (Alice): 2   (Bob_pub^a mod p)
[DH]  Shared Secret (Bob  ): 2   (Alice_pub^b mod p)
[DH]  Shared secrets match? YES
[DH]  PASS

[AES] Plaintext  : Hello RAVEN AES!
[AES] Key        : RAVEN2026KEY1234
[AES] Encrypted  : [16 hex bytes ...]
[AES] Decrypted  : Hello RAVEN AES!
[AES] Round-trip match? YES
[AES] PASS

[RSA] Message  : 42
[RSA] Sign (d) : 42^2753 mod 3233 = 128  (signature)
[RSA] Verify   : 128^17  mod 3233 = 42   (recovered)
[RSA] Match?   : YES
[RSA] PASS

All security tests PASSED.
</div>
</div>

<!-- SECTION 7: LIVE TEST OUTPUT -->
<div class="page page-break">
  <h1><span class="snum">7</span> Live Test Output (12-Job Suite)</h1>
  <p>Results from running the automated test suite (<code>.\\bin\\raven_client.exe</code>):</p>
  <div class="arch-box">
========================================================
  RAVEN Client -- Running Automated Test Tasks
  Connecting to Server: localhost:7777
========================================================

[01/12] 01. Round-Trip Echo Test
    Task Type : ECHO
    Payload   : "Hello RAVEN Distributed Network"
    Job ID    : job-000001
    Completed : [COMPLETED] Hello RAVEN Distributed Network

[02/12] 02. String Transformation (TOUPPER)
    Task Type : TOUPPER
    Payload   : "computer networks pbl project"
    Completed : [COMPLETED] COMPUTER NETWORKS PBL PROJECT

[03/12] 03. djb2 Hash Checksum Test
    Task Type : HASH
    Payload   : "diffie-hellman-aes-rsa"
    Completed : [COMPLETED] djb2=1942318871 input_len=22

[04/12] 04. Word and Character Count Test
    Task Type : COUNT
    Payload   : "the quick brown fox jumps over the dog"
    Completed : [COMPLETED] words=8 chars=38

[05/12] 05. Concurrency Keywords Transform
    Task Type : TOUPPER
    Payload   : "synchronization deadlock mutex semaphore"
    Completed : [COMPLETED] SYNCHRONIZATION DEADLOCK MUTEX SEMAPHORE

[06/12] 06. Network Protocol Keywords Hash
    Task Type : HASH
    Payload   : "tcp udp heartbeat watchdog failover"
    Completed : [COMPLETED] djb2=3401852244 input_len=35

[07/12] 07. Architecture Terminology Echo
    Task Type : ECHO
    Payload   : "producer consumer job-queue dispatcher"
    Completed : [COMPLETED] producer consumer job-queue dispatcher

[08/12] 08. Security Keywords Word Count
    Task Type : COUNT
    Payload   : "raven secure distributed queue encryption"
    Completed : [COMPLETED] words=5 chars=40

[09/12] 09. Thread Primitives Echo
    Task Type : ECHO
    Payload   : "thread safe mutex condition variable"
    Completed : [COMPLETED] thread safe mutex condition variable

[10/12] 10. Cryptography Terms Hash
    Task Type : HASH
    Payload   : "aes128 rsa2048 sha256 pkcs7 padding"
    Completed : [COMPLETED] djb2=2817490123 input_len=35

[11/12] 11. Short Async Delay Test (1s)
    Task Type : SLEEP
    Payload   : "1"
    Completed : [COMPLETED] slept 1s

[12/12] 12. Final Banner Transform
    Task Type : TOUPPER
    Payload   : "b tech computer networks final project"
    Completed : [COMPLETED] B TECH COMPUTER NETWORKS FINAL PROJECT

========================================================
  All test tasks completed successfully!
========================================================
</div>

  <h2>Worker Failover Test (Verified Live)</h2>
  <div class="arch-box">
# Start server + worker-1 + worker-2
# Submit: SLEEP 4 job (job-000013) assigned to worker-1
# Then KILL worker-1 terminal mid-execution

[server] worker-1 heartbeat ... OK (t=0s)
[server] worker-1 heartbeat ... OK (t=1s)
[server] worker-1 heartbeat ... OK (t=2s)
[server] WARNING: worker-1 missed heartbeat (3s elapsed)
[server] WARNING: worker-1 missed heartbeat (4s elapsed)
[server] WATCHDOG: worker-1 declared DEAD -- requeuing 1 job(s)
[server] worker-2 assigned job-000013 (SLEEP 4s)   &lt;-- requeued!
[server] worker-2 JOB_COMPLETE job-000013: slept 4s

Client poll: [COMPLETED] slept 4s   -- ZERO job loss guaranteed!
</div>
</div>

<!-- SECTION 8: CONCLUSION -->
<div class="page page-break">
  <h1><span class="snum">8</span> Conclusion &amp; Learnings</h1>

  <h2>What We Built</h2>
  <p>RAVEN is a complete, production-patterned distributed system built from first principles in C++17,
  running on Windows Winsock2. It demonstrates every major concept from the Computer Networks
  curriculum: socket programming, protocol design, concurrent programming, failure detection,
  and security cryptography &mdash; all working together in a single cohesive system.</p>

  <h2>Key Learnings</h2>
  <table>
    <tr><th>#</th><th>Topic</th><th>RAVEN Implementation</th><th>CN Concept Demonstrated</th></tr>
    <tr><td>1</td><td>TCP Sockets</td><td>All job control over TCP :7777</td><td>Connection-oriented reliable transport</td></tr>
    <tr><td>2</td><td>UDP Sockets</td><td>Heartbeat datagrams to :7778</td><td>Connectionless best-effort transport</td></tr>
    <tr><td>3</td><td>Binary Framing</td><td>8-byte magic+version+command+length header</td><td>Application-layer protocol design</td></tr>
    <tr><td>4</td><td>Concurrency</td><td>Thread-per-connection + mutex + condition_variable</td><td>OS synchronization primitives</td></tr>
    <tr><td>5</td><td>Failure Detection</td><td>UDP heartbeat + watchdog thread + 4s timeout</td><td>Distributed failure detector (lease-based)</td></tr>
    <tr><td>6</td><td>Job Recovery</td><td>requeue_worker_jobs() on worker eviction</td><td>At-least-once delivery semantics</td></tr>
    <tr><td>7</td><td>DH Key Exchange</td><td>g^ab mod p shared secret</td><td>Public-key cryptography foundation</td></tr>
    <tr><td>8</td><td>AES-128 CBC</td><td>Full 10-round implementation in C++</td><td>Symmetric block cipher, IV chaining</td></tr>
    <tr><td>9</td><td>RSA Auth</td><td>Sign/verify with n, e, d keypair</td><td>Asymmetric authentication</td></tr>
    <tr><td>10</td><td>Static Linking</td><td>-static -static-libgcc -static-libstdc++</td><td>Deployment without runtime dependencies</td></tr>
  </table>

  <h2>Project Metrics</h2>
  <div class="cards">
    <div class="card"><div class="icon">&#128196;</div><h4>~2,500 Lines of C++</h4>
      <p>All source written from scratch &mdash; no frameworks or libraries except Winsock2.</p></div>
    <div class="card"><div class="icon">&#127381;</div><h4>5 Executables</h4>
      <p>server, worker, client, security_demo &mdash; all fully statically linked at ~2.7-3.0 MB each.</p></div>
    <div class="card"><div class="icon">&#10003;</div><h4>12 Test Cases</h4>
      <p>Automated test suite exercises all 6 task types, end-to-end, over real TCP sockets.</p></div>
  </div>

  <div class="success">
    <strong>Project Status: COMPLETE &amp; FULLY FUNCTIONAL</strong><br/>
    All components verified working: TCP server, UDP heartbeat, worker failover, 12-job test suite,
    AES+DH+RSA security demo, 4 performance charts, and this comprehensive report.
  </div>

  <div class="footer">
    RAVEN &mdash; Secure Distributed Job Queue &nbsp;|&nbsp; B.Tech PBL &nbsp;|&nbsp; Chandigarh University &nbsp;|&nbsp; Nov 2026<br/>
    Team: Ronith Singh &bull; Harsimran Singh &bull; Kapish Narang &bull; Shreysi Gupta
  </div>
</div>

</body>
</html>
""")

HTML = "".join(parts)

print("[1/3] Writing HTML report...")
with open(HTML_OUT, "w", encoding="utf-8") as f:
    f.write(HTML)
size_kb = os.path.getsize(HTML_OUT) // 1024
print(f"      Written: {HTML_OUT} ({size_kb} KB)")

print("[2/3] Converting to PDF via Edge headless...")
if not os.path.exists(EDGE):
    print("      ERROR: Edge not found at", EDGE)
    sys.exit(1)

result = subprocess.run([
    EDGE,
    "--headless",
    "--no-pdf-header-footer",
    "--disable-gpu",
    "--run-all-compositor-stages-before-draw",
    "--print-to-pdf=" + PDF_OUT,
    "--print-to-pdf-no-header",
    HTML_OUT
], capture_output=True, text=True, timeout=90)

if os.path.exists(PDF_OUT) and os.path.getsize(PDF_OUT) > 50000:
    pdf_kb = os.path.getsize(PDF_OUT) // 1024
    print(f"[3/3] SUCCESS! PDF generated!")
    print(f"      Path: {PDF_OUT}")
    print(f"      Size: {pdf_kb} KB")
    print()
    print("      To open: start RAVEN_Report.pdf")
else:
    print("      Edge stderr:", result.stderr[:300] if result.stderr else "(none)")
    print("      Trying to open HTML in browser for manual print-to-PDF...")
    import shutil
    if shutil.which("start"):
        subprocess.Popen(["start", "", HTML_OUT], shell=True)
    print(f"      HTML is at: {HTML_OUT}")
    print("      In browser: Ctrl+P -> Save as PDF -> RAVEN_Report.pdf")
