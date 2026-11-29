cmake_minimum_required(VERSION 3.16)
project(DriftRealista VERSION 0.5.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL2 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

add_executable(DriftRealista
    source/main.cpp
    source/Vehicle.cpp
    source/EngineAudio.cpp
    source/CarModel.cpp
    source/TrackWorld.cpp
)
target_include_directories(DriftRealista PRIVATE source)
if(TARGET SDL2::SDL2)
    target_link_libraries(DriftRealista PRIVATE SDL2::SDL2 OpenGL::GL)
elseif(TARGET SDL2::SDL2-static)
    target_link_libraries(DriftRealista PRIVATE SDL2::SDL2-static OpenGL::GL)
else()
    message(FATAL_ERROR "SDL2 CMake target not found. Use an SDL2 development package with CMake config.")
endif()
if(WIN32)
    target_link_libraries(DriftRealista PRIVATE opengl32)
endif()

if(TARGET SDL2::SDL2)
    add_custom_command(TARGET DriftRealista POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:SDL2::SDL2>" "$<TARGET_FILE_DIR:DriftRealista>")
endif()
