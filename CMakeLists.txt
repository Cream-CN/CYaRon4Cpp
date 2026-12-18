# CYaRon4Cpp - a header-only C++20 port of luogu-dev/cyaron
# SPDX-License-Identifier: LGPL-3.0-or-later
cmake_minimum_required(VERSION 3.16)

project(CYaRon4Cpp VERSION 0.3.1 LANGUAGES CXX)

include(GNUInstallDirs)

add_library(cyaron INTERFACE)
add_library(cyaron::cyaron ALIAS cyaron)

target_compile_features(cyaron INTERFACE cxx_std_20)
target_include_directories(
    cyaron INTERFACE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
                     $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

if(MSVC)
    target_compile_options(cyaron INTERFACE /W4)
else()
    # Designated initialisers leave most members default-initialised by design,
    # so -Wmissing-field-initializers only produces noise here.
    target_compile_options(cyaron INTERFACE -Wall -Wextra -Wno-missing-field-initializers)
endif()

option(CYARON_BUILD_TESTS "Build the unit tests" ON)
option(CYARON_BUILD_EXAMPLES "Build the examples" ON)
option(CYARON_BUILD_CONFORMANCE "Build the differential conformance tool" ON)

if(CYARON_BUILD_TESTS)
    enable_testing()
    add_executable(
        cyaron_tests
        tests/main.cpp
        tests/test_str.cpp
        tests/test_utils.cpp
        tests/test_io.cpp
        tests/test_graph.cpp
        tests/test_generators.cpp
        tests/test_math.cpp
        tests/test_compare.cpp
        tests/test_random.cpp)
    target_link_libraries(cyaron_tests PRIVATE cyaron::cyaron)
    target_include_directories(cyaron_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    add_test(NAME cyaron_tests COMMAND cyaron_tests)
endif()

if(CYARON_BUILD_EXAMPLES)
    set(CYARON_EXAMPLES
        simple_graph
        tree_shuffle
        hack_spfa
        sequence
        string_paragraph
        polygon
        vector_unique
        input_only
        bzoj2120
        compare)
    foreach(example IN LISTS CYARON_EXAMPLES)
        add_executable(cyaron_example_${example} examples/${example}.cpp)
        target_link_libraries(cyaron_example_${example} PRIVATE cyaron::cyaron)
    endforeach()
endif()

if(CYARON_BUILD_CONFORMANCE)
    add_executable(cyaron_conformance tools/conformance/conformance.cpp)
    target_link_libraries(cyaron_conformance PRIVATE cyaron::cyaron)
endif()

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(TARGETS cyaron EXPORT CYaRon4CppTargets)
install(
    EXPORT CYaRon4CppTargets
    NAMESPACE cyaron::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/CYaRon4Cpp)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/CYaRon4Cpp)

include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/CYaRon4CppConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CYaRon4CppConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/CYaRon4CppConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/CYaRon4Cpp)
install(
    FILES "${CMAKE_CURRENT_BINARY_DIR}/CYaRon4CppConfig.cmake"
          "${CMAKE_CURRENT_BINARY_DIR}/CYaRon4CppConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/CYaRon4Cpp)