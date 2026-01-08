cmake_minimum_required(VERSION 4.0)
project(ssss LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Reduce windows header pollution and avoid some name collisions
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)

# Sources — don't list headers here
add_executable(ssss
        main.cpp
        user.cpp
        admin.cpp
)

# Link Windows multimedia library (resolve mciSendStringA)
target_link_libraries(ssss PRIVATE winmm)
