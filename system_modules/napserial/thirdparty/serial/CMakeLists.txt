include(${NAP_ROOT}/cmake/nap_utilities.cmake)

project(serial)

set(platform_dir ${CMAKE_CURRENT_SOURCE_DIR}/${NAP_THIRDPARTY_PLATFORM_DIR}/${ARCH})
set(include_dir ${platform_dir}/include)

if (APPLE)
    # serial is consumed as a static library only
    set(bin_dir ${platform_dir}/bin)
    set(static_lib ${bin_dir}/lib${PROJECT_NAME}.a)
    add_static_import_library(${PROJECT_NAME}${static_suffix} ${static_lib} ${include_dir})
    # alias the plain name to the static library
    add_static_import_library(${PROJECT_NAME} ${static_lib} ${include_dir})
else ()
    message(STATUS "No prebuilt serial import library for this platform (${NAP_THIRDPARTY_PLATFORM_DIR}/${ARCH})")
endif ()
