cmake_minimum_required(VERSION 3.10)
project(SortViz LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(SORTVIZ_SOURCES
    src/Step.cpp
    src/StepLog.cpp
    src/Sorter.cpp
    src/BubbleSorter.cpp
    src/QuickSorter.cpp
    src/MergeSorter.cpp
    src/ArrayGenerator.cpp
    src/ArrayModel.cpp
    src/Statistics.cpp
    src/PlaybackController.cpp
    src/Visualizer.cpp
    src/Controller.cpp
)

add_library(sortviz_core STATIC ${SORTVIZ_SOURCES})
target_include_directories(sortviz_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(sortviz src/main.cpp)
target_link_libraries(sortviz PRIVATE sortviz_core)

if(MSVC)
    target_compile_options(sortviz_core PRIVATE /W4)
    target_compile_options(sortviz PRIVATE /W4)
else()
    target_compile_options(sortviz_core PRIVATE -Wall -Wextra)
    target_compile_options(sortviz PRIVATE -Wall -Wextra)
endif()

enable_testing()

add_executable(test_data tests/test_data.cpp)
target_link_libraries(test_data PRIVATE sortviz_core)
add_test(NAME data COMMAND test_data)

add_executable(test_sorters tests/test_sorters.cpp)
target_link_libraries(test_sorters PRIVATE sortviz_core)
add_test(NAME sorters COMMAND test_sorters)

add_executable(test_playback tests/test_playback.cpp)
target_link_libraries(test_playback PRIVATE sortviz_core)
add_test(NAME playback COMMAND test_playback)