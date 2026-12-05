cmake_minimum_required(VERSION 3.19)

# Get the module name from the directory name
get_filename_component(module_name ${CMAKE_CURRENT_SOURCE_DIR} NAME)
get_filename_component(parent_dir ${CMAKE_CURRENT_SOURCE_DIR}/.. REALPATH)
get_filename_component(parent_name ${parent_dir} NAME)
if(${module_name} MATCHES "^module$")
    # Handle app module name
    set(module_name "nap${parent_name}")
endif()

project(${module_name})

if (APPLE)
    set(CMAKE_SKIP_BUILD_RPATH TRUE)
else ()
    set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
endif ()

# Add demo projects
add_subdirectory_projects(demo)

# Add source
file(GLOB SOURCES src/*.cpp)
file(GLOB HEADERS src/*.h src/*.hpp)

# Compile target as shared lib
add_library(${PROJECT_NAME} SHARED ${SOURCES} ${HEADERS})

set_target_properties(${PROJECT_NAME} PROPERTIES INSTALL_RPATH "$ORIGIN")

set(static_target ${PROJECT_NAME}${static_suffix})
add_library(${static_target} INTERFACE)

# Add sources to static interface
set(STATIC_SOURCES ${SOURCES})
list(FILTER STATIC_SOURCES EXCLUDE REGEX ".*${PROJECT_NAME}.cpp")
list(APPEND STATIC_SOURCES ${HEADERS})
target_sources(${static_target} INTERFACE ${STATIC_SOURCES})
target_include_directories(${static_target} INTERFACE src)

#set_target_properties(${PROJECT_NAME} PROPERTIES INSTALL_RPATH "$ORIGIN")

# Remove lib prefix on Unix libraries
set_target_properties(${PROJECT_NAME} PROPERTIES PREFIX "")

# Add include dirs
target_include_directories(${PROJECT_NAME} PUBLIC src)
target_include_directories(${static_target} INTERFACE src)

# Preprocessor
target_compile_definitions(${PROJECT_NAME} PRIVATE NAP_SHARED_LIBRARY)
target_compile_definitions(${PROJECT_NAME} PRIVATE MODULE_NAME=${PROJECT_NAME})

# Read required modules from the module json file
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/module.json module_json)
string(JSON required_modules_json GET ${module_json} RequiredModules)
string(JSON required_module_count LENGTH ${module_json} RequiredModules)
# Clear any inherited values: a module nested inside another module directory
# inherits that module's required_modules from its parent scope
set(required_modules)
set(required_modules_static)
set(module_index 0)
while(NOT ${module_index} EQUAL ${required_module_count})
    string(JSON module GET ${required_modules_json} ${module_index})
    list(APPEND required_modules ${module})
    list(APPEND required_modules_static "${module}${static_suffix}")
    math(EXPR module_index "${module_index}+1")
endwhile()

if (NOT required_modules)
    set(required_modules napcore)
endif()
if (NOT required_modules_static)
    set(required_modules_static napcore${static_suffix})
endif()

target_link_libraries(${PROJECT_NAME} ${required_modules})
target_link_libraries(${static_target} INTERFACE ${required_modules_static})

# Bring in any additional module logic
set(MODULE_EXTRA_CMAKE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/module_extra.cmake)
if (EXISTS ${MODULE_EXTRA_CMAKE_PATH})
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty)
        list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/cmake_find_modules)
    endif()

    include(${MODULE_EXTRA_CMAKE_PATH})
endif()

# Copy module.json to bin and install
add_custom_command(
        TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_CURRENT_SOURCE_DIR}/module.json
        ${LIB_DIR}/${PROJECT_NAME}.json)

# Copy module data folder and install
get_filename_component(parent_dir ${CMAKE_CURRENT_SOURCE_DIR} DIRECTORY)
if (EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/data)
    set(dest ${BIN_DIR}/${parent_name}/${PROJECT_NAME})
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/data
        ${dest}/data)
    install(DIRECTORY ${dest}/data DESTINATION ${CMAKE_INSTALL_DATADIR}/${parent_name}/${PROJECT_NAME} OPTIONAL)
endif()

# Codesign dynamic library binary
codesign_target(${PROJECT_NAME})

# Install library and module json
install(FILES $<TARGET_FILE:${PROJECT_NAME}> TYPE LIB OPTIONAL)
install(FILES ${LIB_DIR}/${PROJECT_NAME}.json DESTINATION ${CMAKE_INSTALL_MODULEINFODIR} OPTIONAL)

# Unit tests, enabled with -DNAP_BUILD_TESTS=ON
if (NAP_BUILD_TESTS AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/test)
    include(${NAP_ROOT}/cmake/nap_test.cmake)
    nap_add_test(NAME ${PROJECT_NAME}_test LABEL ${PROJECT_NAME})
endif ()
