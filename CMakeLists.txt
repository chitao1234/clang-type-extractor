cmake_minimum_required(VERSION 3.16)

project(clang-type-extractor LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(LLVM REQUIRED CONFIG)
find_package(Clang REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

add_executable(clang-type-extractor
  src/main.cpp
  src/driver_utils.cpp
  src/logging.cpp
  src/type_dependency_builder.cpp
  src/type_extraction.cpp
  src/type_listing.cpp
)

target_include_directories(clang-type-extractor PRIVATE
  ${LLVM_INCLUDE_DIRS}
  ${CLANG_INCLUDE_DIRS}
)

target_compile_definitions(clang-type-extractor PRIVATE
  ${LLVM_DEFINITIONS}
)

target_link_libraries(clang-type-extractor PRIVATE
  clangAST
  clangASTMatchers
  clangBasic
  clangFrontend
  clangSerialization
  clangDriver
  clangRewrite
  clangEdit
  clangSema
  clangLex
  clangParse
  clangTooling
)
