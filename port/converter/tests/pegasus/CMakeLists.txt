# Pegasus lane tools: builds the converter (as a subdirectory) plus pegdump, the exploration tool
# that extracts every pegasus / ArenaDictionary object of a data set for the Python layout checks.
#   cmake -S tests/pegasus -B build-peg -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
cmake_minimum_required(VERSION 3.20)
project(sk8conv_pegasus LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
add_subdirectory(../.. conv)
add_executable(pegdump pegdump.cpp)
target_link_libraries(pegdump PRIVATE sk8conv)
add_executable(pegcheck pegcheck.cpp)
target_link_libraries(pegcheck PRIVATE sk8conv)
