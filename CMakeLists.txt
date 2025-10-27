cmake_minimum_required(VERSION 3.16)
project(ThreadedServer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

if(WIN32)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
endif()

add_library(ts_core
    src/util/Logger.cpp
    src/net/TcpSocket.cpp
    src/net/TcpListener.cpp
    src/core/WorkQueue.cpp
    src/core/ThreadPool.cpp
    src/server/WorkerSession.cpp
    src/server/RequestServer.cpp
)

target_include_directories(ts_core PUBLIC include)

if(WIN32)
    target_link_libraries(ts_core PUBLIC Ws2_32)
endif()

add_executable(request_server apps/request_server_main.cpp)
target_link_libraries(request_server PRIVATE ts_core)

add_executable(request_client apps/request_client_main.cpp)
target_link_libraries(request_client PRIVATE ts_core)

install(TARGETS request_server request_client ts_core
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION lib
        ARCHIVE DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)
install(FILES README.md DESTINATION .)
