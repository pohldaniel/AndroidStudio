cmake_minimum_required(VERSION 4.1.0)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=c17 -Wall")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++17 -Wall")

set(CORE_SOURCES Lift.cpp SplinePlatform.cpp SplinePath.cpp Spline.cpp MovingPlatform.cpp KinematicCharacterController.cpp Random.cpp Frustum.cpp BoundingBox.cpp GamePad.cpp BinaryIO.cpp AssimpModel.cpp ObjModel.cpp Model.cpp Mesh.cpp Material.cpp Camera.cpp Object.cpp Transform.cpp)
add_library(core STATIC ${CORE_SOURCES})

set(CORE_HEADERS Lift.h SplinePlatform.h SplinePath.h Spline.h MovingPlatform.h KinematicCharacterController.h Frustum.h Random.h BoundingBox.h GamePad.h BinaryIO.h AssimpModel.h ObjModel.h Model.h Mesh.h Material.h Camera.h Transform.h Object.h TrackBall.h)
target_include_directories(core PRIVATE ${CORE_HEADERS})

target_link_libraries(core animation scene entities thread octree)

add_subdirectory(animation)
add_subdirectory(scene)
add_subdirectory(entities)
add_subdirectory(thread)
add_subdirectory(octree)