cmake_minimum_required(VERSION 3.26)

set(CMAKE_CONFIGURATION_TYPES
    Debug
    Release
    RelWithDebInfo
    RelWithProfiling
)

project(ButterflyWorkspace LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(BUTTERFLY_COPY_DIRECTORY copy_directory_if_different)

add_subdirectory(Butterfly)
add_subdirectory(ButterflyEditor)
add_subdirectory(ButterflyGame)

target_compile_definitions(Butterfly PRIVATE
    $<$<CONFIG:RelWithProfiling>:REL_WITH_PROFILING>
)

target_compile_definitions(ButterflyEditor PRIVATE
    $<$<CONFIG:RelWithProfiling>:REL_WITH_PROFILING>
)

target_compile_definitions(ButterflyGame PRIVATE
    $<$<CONFIG:RelWithProfiling>:REL_WITH_PROFILING>
)
