cmake_minimum_required(VERSION 4.1.0)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=c17 -Wall")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++17 -Wall")

set(OCTREE_SOURCES Octree.cpp Batch.cpp)
add_library(octree STATIC ${OCTREE_SOURCES})

set(OCTREE_HEADERS Octree.h Batch.h)
target_include_directories(octree PRIVATE ${OCTREE_HEADERS})