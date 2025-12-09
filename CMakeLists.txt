cmake_minimum_required(VERSION 3.16)

# 告知当前使用的是交叉编译方式，必须配置
SET(CMAKE_SYSTEM_NAME Linux)
# SET(CMAKE_C_COMPILER "arm-linux-gnueabihf-gcc")
SET(CMAKE_C_COMPILER "aarch64-linux-gnu-gcc")
# 在编译选项中添加 -m
SET(CMAKE_C_FLAGS "-std=gnu99 -g -lm -lrt")  # 添加其他 -m 参数，如 -mfloat-abi=hard
project(base_tems C)
set(SOURCE_DIR ".")
############################################################################################


# 使用递归查找所有的 .c 和 .h 文件
file(GLOB_RECURSE SOURCE_FILES_C "${SOURCE_DIR}/*.c")
file(GLOB_RECURSE HEADER_FILES_H "${SOURCE_DIR}/*.h")
# 查找动态库目录中的所有动态库
file(GLOB_RECURSE DYNAMIC_LIBS "${SOURCE_DIR}/*.so")
# 查找静态库目录中的所有静态库
file(GLOB_RECURSE STATIC_LIBS "${SOURCE_DIR}/*.a")
# 排除CMake生成的临时文件
list(FILTER SOURCE_FILES_C EXCLUDE REGEX ".*/CMakeFiles/.*")
list(FILTER HEADER_FILES_H EXCLUDE REGEX ".*/CMakeFiles/.*")
############################################################################################



# 打印找到的源文件、动态库和静态库
message("Found source files:")
foreach(file ${SOURCE_FILES_C})
    message("  ${file}")
endforeach()

message("Found header files:")
foreach(file ${HEADER_FILES_H})
    message("  ${file}")
endforeach()

message("Found dynamic libraries:")
foreach(file ${DYNAMIC_LIBS})
    message("  ${file}")
endforeach()

message("Found static libraries:")
foreach(file ${STATIC_LIBS})
    message("  ${file}")
endforeach()
############################################################################################


# 添加头文件目录到编译器的搜索路径中
foreach(_headerFile ${HEADER_FILES_H})
    get_filename_component(_dir ${_headerFile} PATH)
    list(APPEND INCLUDE_DIRS ${_dir})
endforeach()
list(REMOVE_DUPLICATES INCLUDE_DIRS)
include_directories(${INCLUDE_DIRS})
# 添加源文件到可执行文件中
add_executable(strategy ${SOURCE_FILES_C})
# 链接找到的动态库和静态库
target_link_libraries(strategy ${DYNAMIC_LIBS} ${STATIC_LIBS} pthread rt)
############################################################################################

