add_executable(raven_tests
    main.cpp
    ${CMAKE_SOURCE_DIR}/server/src/job_queue.cpp
    ${CMAKE_SOURCE_DIR}/server/src/worker_manager.cpp
    ${CMAKE_SOURCE_DIR}/worker/src/executor.cpp
)

target_include_directories(raven_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/common/include
    ${CMAKE_SOURCE_DIR}/server/src
    ${CMAKE_SOURCE_DIR}/worker/src
    ${CMAKE_SOURCE_DIR}/security/include
)

target_link_libraries(raven_tests PRIVATE
    raven_common
    raven_security
)

if(UNIX)
    target_link_libraries(raven_tests PRIVATE pthread)
endif()
