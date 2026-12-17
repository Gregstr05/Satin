cmake_minimum_required(VERSION 4.4)
project(Satin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(VulkanSilk
        GIT_REPOSITORY https://github.com/Gregstr05/VulkanSilk.git
        GIT_TAG master
)
FetchContent_MakeAvailable(VulkanSilk)

add_subdirectory(vendors)

add_executable(Satin
        main.cpp
        SatinApp.cpp
)

target_link_libraries(Satin PRIVATE
        Silk::App
        Silk::Window
        Silk::Math
        Silk::VK

        imgui
)
