cmake_minimum_required(VERSION 3.31)

project(FileManipLib)
set(CMAKE_CXX_STANDARD 20)

file(GLOB_RECURSE SRC_FILES "src/*.cpp")
file(GLOB_RECURSE HDR_FILES "src/include/*.h" "src/include/*.hpp" "src/include/*.inl")

add_executable(Application "main.cpp")

add_library(FileManip ${SRC_FILES} ${HDR_FILES})
target_include_directories(FileManip PUBLIC "src/include")

target_compile_definitions(Application PRIVATE RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources")
target_link_libraries(Application FileManip)