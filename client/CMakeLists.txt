add_executable(raven_client
    src/main.cpp
    src/raven_client.cpp
)

target_include_directories(raven_client PRIVATE src)
target_link_libraries(raven_client PRIVATE raven_common)

if(UNIX)
    target_link_libraries(raven_client PRIVATE pthread)
endif()

