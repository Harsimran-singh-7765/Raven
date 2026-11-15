add_executable(raven_worker
    src/main.cpp
    src/worker.cpp
    src/executor.cpp
)

target_include_directories(raven_worker PRIVATE src)
target_link_libraries(raven_worker PRIVATE raven_common)

if(UNIX)
    target_link_libraries(raven_worker PRIVATE pthread)
endif()

