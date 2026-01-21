cmake_minimum_required(VERSION 3.10)
project(BTTREE_test)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


add_subdirectory(01MyFirstTree)
add_subdirectory(02BlackboardAndPorts)
add_subdirectory(03PortsWithGenericTypes)
# add_subdirectory(04ReactiveAndAsynchronousBehaviors)