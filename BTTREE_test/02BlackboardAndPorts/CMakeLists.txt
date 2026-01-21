cmake_minimum_required(VERSION 3.10)
project(02BlackboardAndPorts)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 查找依赖
find_package(behaviortree_cpp REQUIRED)

# 添加可执行文件
add_executable(Main2 src/main.cpp)

# 头文件路径
target_include_directories(Main2
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# 让 Main 在“build 目录里运行时”，知道要去 /usr/local/lib 找动态库
set_target_properties(Main2 PROPERTIES
        BUILD_RPATH "/usr/local/lib"
)

# 链接库
target_link_libraries(Main2
        PRIVATE behaviortree_cpp
)