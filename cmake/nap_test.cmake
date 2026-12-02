# Test support for the NAP framework: Catch2 (v3) via FetchContent and a
# nap_add_test() helper that registers test executables with CTest.
# nap_add_test() is called from a module's root directory and automatically
# invoked by nap_module.cmake when NAP_BUILD_TESTS is on and the module has a
# test folder. Core wires its test the same way from core/CMakeLists.txt.

include(FetchContent)

FetchContent_Declare(
    catch2
    URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.5.2.tar.gz
)
FetchContent_MakeAvailable(catch2)

# Adds a test executable and registers it with CTest.
# Usage: nap_add_test(NAME <name> [LABEL <label>])
# Sources are globbed from the test folder next to the calling CMakeLists.
# napcore, naputility and Catch2 (with main) are linked automatically, and the
# calling module's target as well when it exists. The test runs with the
# working directory set to the test folder, so data files can be referenced by
# path relative to the test code.
function(nap_add_test)
    set(oneValueArgs NAME LABEL)
    cmake_parse_arguments(NAPTEST "" "${oneValueArgs}" "" ${ARGN})

    if (NOT NAPTEST_NAME)
        message(FATAL_ERROR "nap_add_test requires NAME")
    endif ()

    # Collect the test sources
    set(test_dir ${CMAKE_CURRENT_SOURCE_DIR}/test)
    file(GLOB test_sources CONFIGURE_DEPENDS ${test_dir}/*.cpp)
    if (NOT test_sources)
        message(FATAL_ERROR "nap_add_test: no test sources found in ${test_dir}")
    endif ()

    add_executable(${NAPTEST_NAME} ${test_sources})
    target_link_libraries(${NAPTEST_NAME} napcore naputility Catch2::Catch2WithMain)

    # Link the module under test when the caller provides one
    if (TARGET ${PROJECT_NAME} AND NOT PROJECT_NAME STREQUAL "napcore")
        target_link_libraries(${NAPTEST_NAME} ${PROJECT_NAME})
    endif ()

    # Find the nap libraries in bin/lib, like the apps do. Module directories
    # build with CMAKE_SKIP_BUILD_RPATH, so the rpath must be set explicitly.
    if (LIB_RPATH)
        set_target_properties(${NAPTEST_NAME} PROPERTIES
            SKIP_BUILD_RPATH FALSE
            BUILD_RPATH "$ORIGIN/${LIB_RPATH}"
            INSTALL_RPATH "$ORIGIN/${LIB_RPATH}"
        )
    endif ()

    add_test(
        NAME ${NAPTEST_NAME}
        COMMAND ${NAPTEST_NAME}
        WORKING_DIRECTORY ${test_dir}
    )

    # Default label to the test name, so ctest -L filtering works out of the box
    set(label ${NAPTEST_NAME})
    if (NAPTEST_LABEL)
        set(label ${NAPTEST_LABEL})
    endif ()
    set_tests_properties(${NAPTEST_NAME} PROPERTIES LABELS ${label})
endfunction()
