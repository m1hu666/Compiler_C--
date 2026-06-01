cmake_minimum_required(VERSION 3.16)

# Set C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(PROJECT_NAME CompilerProject)
project(${PROJECT_NAME})

set(CMAKE_CXX_FLAGS "-g -Wall -Wno-attributes -Wno-unused-variable")

# TA-provided API library
file(GLOB COMPILER_IR_SRC "compiler_ir/src/*.cpp")
add_library(compiler_ir_api ${COMPILER_IR_SRC})
target_include_directories(compiler_ir_api PUBLIC "compiler_ir/include")

# Lexer module
file(GLOB LEXER_SRC "lexer/src/*.cpp")
add_library(lexer_lib ${LEXER_SRC})
target_include_directories(lexer_lib PUBLIC "lexer/include")

# Parser module
file(GLOB PARSER_SRC "parser/src/*.cpp")
add_library(parser_lib ${PARSER_SRC})
target_include_directories(parser_lib PUBLIC "parser/include" "lexer/include")
target_link_libraries(parser_lib PUBLIC lexer_lib)

# IRGen module
file(GLOB IRGEN_SRC "irgen/src/*.cpp")
add_library(irgen_lib ${IRGEN_SRC})
target_include_directories(irgen_lib PUBLIC "irgen/include" "parser/include" "lexer/include" "compiler_ir/include")
target_link_libraries(irgen_lib PUBLIC parser_lib compiler_ir_api)

# Main executable
add_executable(compiler_app "my-main.cpp")
target_include_directories(compiler_app PRIVATE "irgen/include" "parser/include" "lexer/include" "compiler_ir/include")
target_link_libraries(compiler_app PRIVATE irgen_lib)
