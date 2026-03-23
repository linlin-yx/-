cmake_minimum_required(VERSION 3.5.1)
project(front_server CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

add_library(front_ipc STATIC
  src/ipc/sysv_shm.cpp
  src/ipc/sysv_sem.cpp
  src/ipc/sysv_msg_queue.cpp
  src/ipc/slot_pool.cpp
  src/ipc/ipc_client.cpp
)

add_library(front_net STATIC
  src/net/net_util.cpp
  src/net/socket.cpp
  src/net/tcp_listener.cpp
  src/net/tcp_connection.cpp
)

add_library(front_thread STATIC
  src/thread/thread_pool.cpp
)

add_library(front_core STATIC
  src/core/connection_manager.cpp
  src/core/wakeup_fd.cpp
  src/core/timer_fd.cpp
)

add_library(front_io STATIC
  src/io/epoll_poller.cpp
  src/io/event_loop.cpp
)

add_library(front_app_lib STATIC
  src/app/front_app.cpp
)

# [STEP8 ADD] 协议编解码库（单独编成库，供 server 和 client 复用）
add_library(front_protocol STATIC
  src/protocol/protocol_codec.cpp
  src/protocol/proto_ipc.cpp 
)

add_library(front_infra STATIC
  src/app/front_config.cpp
  src/infra/front_rt_monitor.cpp
  src/infra/logger.cpp
)

# ------------------- 服务器可执行文件（只有一个 main） -------------------
add_executable(front_server.out src/main.cpp)
target_link_libraries(front_server.out PRIVATE
  front_app_lib
  front_io
  front_core
  front_thread
  front_net
  front_ipc
  front_protocol         # [STEP8 ADD]
  front_infra
  Threads::Threads
)

# ------------------- 测试客户端可执行文件（另一个 main） -------------------
add_executable(protocol_client.out tests/protocol_client.cpp)
target_link_libraries(protocol_client.out PRIVATE
  front_protocol         # 只需要协议库即可
  Threads::Threads
)
