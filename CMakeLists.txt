cmake_minimum_required(VERSION 3.10)
project(gitlite LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB GITLITE_SOURCES
    "${CMAKE_SOURCE_DIR}/src/*.cpp"
)

add_executable(gitlite
    "${CMAKE_SOURCE_DIR}/main.cpp"
    ${GITLITE_SOURCES}
)

target_include_directories(gitlite PRIVATE "${CMAKE_SOURCE_DIR}/include")

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(gitlite PRIVATE -Wall -Wextra)
endif()

# Put the executable in build/gitlite (add_executable already does this when
# the build directory is used as the binary directory).
set_target_properties(gitlite PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

# ==================== ACMOJ 配置（请勿删除）====================
# ACMOJ 的 Git 评测会从仓库根目录读取名为 code 的编译产物。
# 上方必须已经通过 add_executable(gitlite ...) 创建 gitlite 目标。
add_custom_command(
    TARGET gitlite POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:gitlite>"
            "${CMAKE_SOURCE_DIR}/code"
    COMMENT "Copying gitlite executable to ACMOJ artifact: code"
    VERBATIM
)
# ================== ACMOJ 配置结束（请勿删除）==================
