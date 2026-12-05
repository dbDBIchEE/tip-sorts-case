cmake_minimum_required(VERSION 3.10)
project(SortViz LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra)
endif()



find_package(SFML 3 COMPONENTS Graphics Window System CONFIG QUIET)
if(SFML_FOUND)
    set(SORTVIZ_SFML_LIBS SFML::Graphics SFML::Window SFML::System)
else()
    find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)
    set(SORTVIZ_SFML_LIBS sfml-graphics sfml-window sfml-system)
endif()



set(SORTVIZ_CORE_SOURCES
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
)



set(SORTVIZ_GUI_SOURCES
    src/Visualizer.cpp
    src/Controller.cpp
)

add_library(sortviz_core STATIC ${SORTVIZ_CORE_SOURCES})
target_include_directories(sortviz_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(sortviz_gui STATIC ${SORTVIZ_GUI_SOURCES})
target_link_libraries(sortviz_gui PUBLIC sortviz_core ${SORTVIZ_SFML_LIBS})

add_executable(sortviz src/main.cpp)
target_link_libraries(sortviz PRIVATE sortviz_gui)
target_compile_definitions(sortviz_gui PRIVATE
    SORTVIZ_ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")

# Копируем ресурсы (шрифт) рядом с исполняемым файлом
add_custom_command(TARGET sortviz POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:sortviz>/assets)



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