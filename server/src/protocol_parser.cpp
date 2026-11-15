#include "protocol_parser.h"
#include "raven/commands.h"
#include <iostream>

namespace raven {

bool ProtocolParser::handle(socket_t           sock,
                             const Message&     msg,
                             const std::string& peer_ip,
                             ConnState&         state,
                             JobQueue&          queue,
                             WorkerManager&     worker_mgr) {
    std::cout << "[parser] " << peer_ip
              << " CMD=" << command_name(msg.command);
    if (!msg.payload.empty())
        std::cout << " payload=[" << msg.payload << "]";
    std::cout << "\n";

    switch (msg.command) {
        case CommandCode::SUBMIT:
            return on_submit(sock, msg.payload, queue);
        case CommandCode::STATUS:
            return on_status(sock, msg.payload, queue);
        case CommandCode::REGISTER:
            return on_register(sock, msg.payload, peer_ip, state, worker_mgr);
        case CommandCode::FETCH:
            return on_fetch(sock, state, queue, worker_mgr);
        case CommandCode::DONE:
            return on_done(sock, msg.payload, state, queue, worker_mgr);
        case CommandCode::FAIL:
            return on_fail(sock, msg.payload, state, queue, worker_mgr);
        default:
            std::cerr << "[parser] Unknown command 0x"
                      << std::hex << static_cast<int>(static_cast<uint8_t>(msg.command))
                      << std::dec << " from " << peer_ip << "\n";
            send_message(sock, CommandCode::ERR, "Unknown command");
            return true;
    }
}

bool ProtocolParser::on_submit(socket_t sock, const std::string& payload,
                                JobQueue& queue) {
    auto req = protocol::SubmitPayload::decode(payload);
    if (!req) {
        send_message(sock, CommandCode::ERR, "SUBMIT: missing task_type");
        return true;
    }
    std::string job_id = queue.submit(req->task_type, req->data);
    send_message(sock, CommandCode::JOB_ID, job_id);
    return true;
}

bool ProtocolParser::on_status(socket_t sock, const std::string& payload,
                                JobQueue& queue) {
    if (payload.empty()) {
        send_message(sock, CommandCode::ERR, "STATUS: missing job_id");
        return true;
    }
    auto job = queue.get_job(payload);
    if (!job) {
        send_message(sock, CommandCode::ERR, "STATUS: job not found: " + payload);
        return true;
    }

    protocol::JobStatusPayload resp{job_status_name(job->status), job->result};
    send_message(sock, CommandCode::JOB_STATUS_RESP, resp.encode());
    return true;
}

bool ProtocolParser::on_register(socket_t sock, const std::string& payload,
                                  const std::string& ip, ConnState& state,
                                  WorkerManager& worker_mgr) {
    if (payload.empty()) {
        send_message(sock, CommandCode::ERR, "REGISTER: missing worker_id");
        return true;
    }
    if (!worker_mgr.register_worker(payload, ip)) {
        send_message(sock, CommandCode::ERR, "REGISTER: ID already in use: " + payload);
        return true;
    }
    state.worker_id = payload;
    state.is_worker = true;
    send_message(sock, CommandCode::OK, "Registered as " + payload);
    return true;
}

bool ProtocolParser::on_fetch(socket_t sock, ConnState& state,
                               JobQueue& queue, WorkerManager& worker_mgr) {
    if (!state.is_worker || state.worker_id.empty()) {
        send_message(sock, CommandCode::ERR, "FETCH: not registered as worker");
        return true;
    }

    worker_mgr.set_idle(state.worker_id);

    // Park worker thread until a job is ready or the server is shutting down
    auto job = queue.fetch(state.worker_id);
    if (!job) {
        send_message(sock, CommandCode::NO_JOB);
        return false;
    }

    worker_mgr.set_busy(state.worker_id);

    protocol::JobDataPayload resp{job->id, job->task_type, job->payload};
    send_message(sock, CommandCode::JOB_DATA, resp.encode());
    return true;
}

bool ProtocolParser::on_done(socket_t sock, const std::string& payload,
                              ConnState& state, JobQueue& queue,
                              WorkerManager& worker_mgr) {
    auto parsed = protocol::DonePayload::decode(payload);
    if (!parsed) {
        send_message(sock, CommandCode::ERR, "DONE: missing job_id");
        return true;
    }

    if (!queue.complete(parsed->job_id, parsed->result)) {
        send_message(sock, CommandCode::ERR, "DONE: job not found: " + parsed->job_id);
        return true;
    }
    if (state.is_worker) {
        worker_mgr.record_done(state.worker_id);
        worker_mgr.set_idle(state.worker_id);
    }
    send_message(sock, CommandCode::OK, parsed->job_id + " completed");
    return true;
}

bool ProtocolParser::on_fail(socket_t sock, const std::string& payload,
                              ConnState& state, JobQueue& queue,
                              WorkerManager& worker_mgr) {
    auto parsed = protocol::FailPayload::decode(payload);
    if (!parsed) {
        send_message(sock, CommandCode::ERR, "FAIL: missing job_id");
        return true;
    }

    if (!queue.fail(parsed->job_id, parsed->reason)) {
        send_message(sock, CommandCode::ERR, "FAIL: job not found: " + parsed->job_id);
        return true;
    }
    if (state.is_worker) {
        worker_mgr.record_fail(state.worker_id);
        worker_mgr.set_idle(state.worker_id);
    }
    send_message(sock, CommandCode::OK, parsed->job_id + " failed/requeued");
    return true;
}

} // namespace raven
