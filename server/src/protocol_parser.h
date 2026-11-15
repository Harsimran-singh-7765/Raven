#pragma once
#include "raven/message.h"
#include "raven/protocol.h"
#include "job_queue.h"
#include "worker_manager.h"
#include <string>

namespace raven {

struct ConnState {
    std::string worker_id;
    bool        is_worker = false;
};

class ProtocolParser {
public:
    static bool handle(socket_t            sock,
                       const Message&      msg,
                       const std::string&  peer_ip,
                       ConnState&          state,
                       JobQueue&           queue,
                       WorkerManager&      worker_mgr);

private:
    static bool on_submit  (socket_t, const std::string& payload, JobQueue&);
    static bool on_status  (socket_t, const std::string& payload, JobQueue&);
    static bool on_register(socket_t, const std::string& payload,
                            const std::string& ip, ConnState&, WorkerManager&);
    static bool on_fetch   (socket_t, ConnState&, JobQueue&, WorkerManager&);
    static bool on_done    (socket_t, const std::string& payload,
                            ConnState&, JobQueue&, WorkerManager&);
    static bool on_fail    (socket_t, const std::string& payload,
                            ConnState&, JobQueue&, WorkerManager&);
};

} // namespace raven
