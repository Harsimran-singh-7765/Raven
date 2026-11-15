add_library(raven_common STATIC
    src/socket_utils.cpp
    src/message.cpp
)

target_include_directories(raven_common PUBLIC include)

if(WIN32)
    target_link_libraries(raven_common PUBLIC ws2_32)
endif()

