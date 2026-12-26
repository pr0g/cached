cmake_minimum_required(VERSION 3.28)

project(cached LANGUAGES CXX)

add_library(cache-lib)
target_sources(cache-lib PRIVATE cache.cpp args.cpp chase.cpp)
target_compile_features(cache-lib PRIVATE cxx_std_23)

add_executable(cache-demo-1)
target_sources(cache-demo-1 PRIVATE demo_1.cpp)
target_link_libraries(cache-demo-1 PRIVATE cache-lib)
target_compile_features(cache-demo-1 PRIVATE cxx_std_23)

add_executable(cache-demo-2)
target_sources(cache-demo-2 PRIVATE demo_2.cpp)
target_link_libraries(cache-demo-2 PRIVATE cache-lib)
target_compile_features(cache-demo-2 PRIVATE cxx_std_23)

add_executable(cache-demo-3)
target_sources(cache-demo-3 PRIVATE demo_3.cpp)
target_link_libraries(cache-demo-3 PRIVATE cache-lib)
target_compile_features(cache-demo-3 PRIVATE cxx_std_23)

add_executable(cache-demo-4)
target_sources(cache-demo-4 PRIVATE demo_4.cpp)
target_link_libraries(cache-demo-4 PRIVATE cache-lib)
target_compile_features(cache-demo-4 PRIVATE cxx_std_23)
