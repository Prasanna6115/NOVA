cmake_minimum_required(VERSION 3.20)
project(nova_core VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(nova_core_lib
    cpp/src/agent_core.cpp
    cpp/src/json.cpp
    cpp/src/memory.cpp
    cpp/src/tool_registry.cpp
)
target_include_directories(nova_core_lib PUBLIC cpp/include)
if(MSVC)
    target_compile_options(nova_core_lib PRIVATE /W4 /permissive-)
else()
    target_compile_options(nova_core_lib PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(nova-core cpp/src/main.cpp cpp/src/ipc_server.cpp)
target_link_libraries(nova-core PRIVATE nova_core_lib)
if(WIN32)
    target_link_libraries(nova-core PRIVATE ws2_32)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(nova-core-tests cpp/tests/test_core.cpp)
    target_link_libraries(nova-core-tests PRIVATE nova_core_lib)
    add_test(NAME nova-core-tests COMMAND nova-core-tests)
endif()

