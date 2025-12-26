cmake_minimum_required(VERSION 3.20)
project(RDTP_Lab)

set(CMAKE_CXX_STANDARD 14)

add_executable(sender sender.cpp)
target_link_libraries(sender ws2_32)

add_executable(receiver receiver.cpp)
target_link_libraries(receiver ws2_32)