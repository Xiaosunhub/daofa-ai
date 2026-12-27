cmake_minimum_required(VERSION 3.20)
project(daofa_ai VERSION 2.1.0 LANGUAGES CXX)

# header-only：include/daofa_ai.h 一个文件就是整个库，对外只有 daofa::askAI()。
# 不产生任何编译产物；使用者 target_link_libraries(app PRIVATE daofa::ollama) 即可。
#
# 默认是纯知识库模式（DAOFAI_KB_ONLY=1）：零外部依赖，不需要 libcurl / Ollama。
# 只有启用模型（-DDAOFAI_KB_ONLY=0）时才需要 libcurl——此时可在配置时加
#   -DCMAKE_CXX_FLAGS="-DDAOFAI_KB_ONLY=0"
# 本脚本检测到 CURL 就会自动链接，检测不到也不影响默认模式编译。
# 头文件在缺 curl 头时会自动改用内置的 libcurl ABI 声明，因此不需要补丁头文件。

add_library(daofa_ollama INTERFACE)
add_library(daofa::ollama ALIAS daofa_ollama)

target_include_directories(daofa_ollama INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(daofa_ollama INTERFACE cxx_std_17)

find_package(CURL QUIET)
if (CURL_FOUND)
    target_link_libraries(daofa_ollama INTERFACE CURL::libcurl)
else()
    message(STATUS "未找到 libcurl：仅影响 DAOFAI_KB_ONLY=0 的模型模式；默认纯知识库模式无需它")
endif()

option(DAOFA_BUILD_DEMO "构建 examples/demo.cpp" ON)
if (DAOFA_BUILD_DEMO)
    add_executable(daofa_demo examples/demo.cpp)
    target_link_libraries(daofa_demo PRIVATE daofa_ollama)
endif()
