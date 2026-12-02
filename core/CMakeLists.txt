project(napcore)

file(GLOB SOURCES src/nap/*.cpp src/nap/*.h)

if(APPLE)
    list(APPEND SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/nap/osx/directorywatcher.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/nap/osx/module.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/nap/osx/core_env.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/nap/native/modulecache_ext.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/nap/native/logger_ext.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/nap/native/core_ext.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/nap/native/resourcemanager_ext.cpp
    )
elseif(MSVC)
    list(APPEND SOURCES
        src/nap/win32/directorywatcher.cpp
        src/nap/win32/module.cpp
        src/nap/win32/core_env.cpp
        src/nap/native/modulecache_ext.cpp
        src/nap/native/logger_ext.cpp
        src/nap/native/core_ext.cpp
        src/nap/native/resourcemanager_ext.cpp
    )
elseif(UNIX)
    file(GLOB FILEWATCHER_SOURCES
                src/nap/linux/FileWatcher/*.cpp
                src/nap/linux/FileWatcher/*.h)
    list(APPEND SOURCES
        ${FILEWATCHER_SOURCES}
        src/nap/linux/directorywatcher.cpp
        src/nap/linux/module.cpp
        src/nap/linux/core_env.cpp
        src/nap/native/modulecache_ext.cpp
        src/nap/native/logger_ext.cpp
        src/nap/native/core_ext.cpp
        src/nap/native/resourcemanager_ext.cpp
    )
endif()

add_library(${PROJECT_NAME} SHARED ${SOURCES})
set(static_target ${PROJECT_NAME}${static_suffix})
add_library(${static_target} INTERFACE)

set(STATIC_SOURCES ${SOURCES})
list(FILTER STATIC_SOURCES EXCLUDE REGEX ".*${PROJECT_NAME}.cpp")
target_sources(${static_target} INTERFACE ${STATIC_SOURCES})

set_target_properties(${PROJECT_NAME} PROPERTIES INSTALL_RPATH "$ORIGIN")

set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER Core)
target_compile_definitions(${PROJECT_NAME} PRIVATE NAP_SHARED_LIBRARY)

# Remove lib prefix on Unix libraries
set_target_properties(${PROJECT_NAME} PROPERTIES PREFIX "")

if (MSVC)
    include(GenerateExportHeader)
    GENERATE_EXPORT_HEADER(${PROJECT_NAME})
endif()

target_compile_definitions(${PROJECT_NAME} PRIVATE MODULE_NAME=${PROJECT_NAME})
if(MSVC)
    target_compile_definitions(${PROJECT_NAME} PUBLIC NOMINMAX)
    target_compile_definitions(${static_target} INTERFACE NOMINMAX)
endif()

target_include_directories(${PROJECT_NAME} PUBLIC src)
target_include_directories(${static_target} INTERFACE src)
target_link_libraries(${PROJECT_NAME} naprtti)
target_link_libraries(${static_target} INTERFACE naprtti${static_suffix})


if (UNIX AND NOT APPLE)
    include_directories(${PROJECT_NAME} src/nap/linux/FileWatcher)
    target_include_directories(${static_target} INTERFACE src/nap/linux/FileWatcher)
endif()

if(APPLE)
    target_link_libraries(${PROJECT_NAME} "-framework CoreServices")
    target_link_libraries(${static_target} INTERFACE "-framework CoreServices")
elseif(UNIX)
    target_link_libraries(${PROJECT_NAME} dl pthread)
    target_link_libraries(${static_target} INTERFACE dl pthread)
endif ()

codesign_target(${PROJECT_NAME})
install(FILES $<TARGET_FILE:${PROJECT_NAME}> TYPE LIB OPTIONAL)

# Unit tests, enabled with -DNAP_BUILD_TESTS=ON. Core is not a module, so it
# wires its tests directly instead of through nap_module.cmake.
if (NAP_BUILD_TESTS)
    include(${NAP_ROOT}/cmake/nap_test.cmake)
    nap_add_test(NAME ${PROJECT_NAME}_test LABEL ${PROJECT_NAME})
endif ()
