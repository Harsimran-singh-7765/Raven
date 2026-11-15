add_executable(raven_server
    src/main.cpp
    src/server.cpp
    src/job_queue.cpp
    src/worker_manager.cpp
    src/protocol_parser.cpp
)

target_include_directories(raven_server PRIVATE src)
target_link_libraries(raven_server PRIVATE raven_common)

if(UNIX)
    target_link_libraries(raven_server PRIVATE pthread)
endif()

