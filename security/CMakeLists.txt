add_library(raven_security STATIC
    src/dh_key_exchange.cpp
    src/aes.cpp
    src/rsa_auth.cpp
)

target_include_directories(raven_security PUBLIC include)
target_link_libraries(raven_security PRIVATE raven_common)

add_executable(raven_security_demo
    src/main.cpp
)

target_include_directories(raven_security_demo PRIVATE include)
target_link_libraries(raven_security_demo PRIVATE raven_security raven_common)
