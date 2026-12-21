cmake_minimum_required(VERSION 3.16)
project(cloakstr VERSION 1.0.0 LANGUAGES CXX)

option(CLOAKSTR_BUILD_TESTS "Build cloakstr unit tests" ON)
option(CLOAKSTR_BUILD_EXAMPLES "Build cloakstr examples" ON)

add_library(cloakstr INTERFACE)
target_include_directories(cloakstr INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_features(cloakstr INTERFACE cxx_std_17)

if(CLOAKSTR_BUILD_TESTS)
    enable_testing()
    add_executable(test_cloakstr tests/test_cloakstr.cpp)
    target_link_libraries(test_cloakstr PRIVATE cloakstr)
    add_test(NAME test_cloakstr COMMAND test_cloakstr)
endif()

if(CLOAKSTR_BUILD_EXAMPLES)
    add_executable(cloakstr_example examples/example.cpp)
    target_link_libraries(cloakstr_example PRIVATE cloakstr)
endif()
