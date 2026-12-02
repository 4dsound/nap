include(${NAP_ROOT}/cmake/nap_utilities.cmake)

# NanoSVG is header-only, sources live in thirdparty/nanosvg/src
set(NANOSVG_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/nanosvg/src)
target_include_directories(${PROJECT_NAME} PUBLIC ${NANOSVG_INCLUDE_DIR})
target_include_directories(${static_target} INTERFACE ${NANOSVG_INCLUDE_DIR})

target_compile_definitions(${PROJECT_NAME} PUBLIC NANOSVG_IMPLEMENTATION NANOSVG_ALL_COLOR_KEYWORDS)
target_compile_definitions(${static_target} INTERFACE NANOSVG_IMPLEMENTATION NANOSVG_ALL_COLOR_KEYWORDS)

add_license(nanosvg ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/nanosvg/LICENSE.txt)
