cmake_minimum_required(VERSION 3.20)
project(daofa_ai VERSION 2.0.0 LANGUAGES CXX)

# header-only：include/daofa_ai.h 一个文件就是整个库，对外只有 daofa::askAI()。
# 不产生任何编译产物；使用者 target_link_libraries(app PRIVATE daofa::ollama) 即可。
#
# 这个头默认包含 <curl/curl.h>；若检测到机器上没有 curl 头、或 MSVC 缺
# <inttypes.h>，会自动改用内置的 libcurl ABI 声明，因此不需要任何补丁头文件。

add_library(daofa_ollama INTERFACE)
add_library(daofa::ollama ALIAS daofa_ollama)

target_include_directories(daofa_ollama INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(daofa_ollama INTERFACE cxx_std_17)

find_package(CURL REQUIRED)
target_link_libraries(daofa_ollama INTERFACE CURL::libcurl)

option(DAOFA_BUILD_DEMO "构建 examples/demo.cpp" ON)
if (DAOFA_BUILD_DEMO)
    add_executable(daofa_demo examples/demo.cpp)
    target_link_libraries(daofa_demo PRIVATE daofa_ollama)
endif()
