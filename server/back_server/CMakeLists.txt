cmake_minimum_required(VERSION 3.5.1)
project(back_server CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

add_library(back_ipc STATIC
  src/ipc/sysv_shm.cpp
  src/ipc/sysv_sem.cpp
  src/ipc/sysv_msg_queue.cpp
  src/ipc/slot_pool.cpp
  src/ipc/ipc_server.cpp
)

add_library(back_thread STATIC
  src/thread/thread_pool.cpp
)

add_library(back_db STATIC
  src/db/mysql_client.cpp
  src/db/mysql_pool.cpp
  src/dao/user_dao.cpp
  src/dao/biz_log_dao.cpp
  src/dao/biz_stats_dao.cpp
  src/dao/trans_dedup_dao.cpp
  src/dao/video_dao.cpp
  src/dao/play_record_dao.cpp
  src/dao/sms_code_dao.cpp
  src/dao/feature_image_dao.cpp

)

add_library(back_biz STATIC
  src/biz/handler_factory.cpp
  src/biz/handlers/unknown_handler.cpp
  src/biz/handlers/login_handler.cpp
  src/biz/handlers/upload_video_meta_handler.cpp
  src/biz/handlers/get_video_list_handler.cpp
  src/biz/handlers/delete_video_handler.cpp
  src/biz/handlers/upload_play_info_handler.cpp
  src/biz/handlers/get_play_record_handler.cpp
  src/biz/sms/ihuyi_sms_sender.cpp
  src/biz/handlers/send_sms_code_handler.cpp
  src/biz/handlers/register_handler.cpp
  src/biz/handlers/upload_feature_handler.cpp
  src/biz/handlers/get_feature_image_list_handler.cpp
  src/biz/handlers/get_feature_image_handler.cpp
  src/biz/handlers/heartbeat_handler.cpp 
)

add_library(back_app_lib STATIC
  src/app/back_app.cpp
)

add_library(back_protocol STATIC
  src/protocol/protocol_codec.cpp
)

add_executable(back_server.out
  src/main.cpp
)

add_library(back_infra STATIC
  src/infra/back_rt_stats.cpp
  src/infra/biz_log_policy.cpp
  src/infra/frag_reassembler.cpp
)



target_link_libraries(back_server.out PRIVATE
  back_app_lib
  back_infra
  back_biz
  back_db
  back_thread
  back_ipc
  back_protocol
  mysqlclient
  Threads::Threads
)
