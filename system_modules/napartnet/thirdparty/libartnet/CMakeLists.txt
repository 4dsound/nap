include(${NAP_ROOT}/cmake/nap_utilities.cmake)

project(artnet)

set(platform_dir ${CMAKE_CURRENT_SOURCE_DIR}/${NAP_THIRDPARTY_PLATFORM_DIR}/${ARCH})
set(include_dir ${platform_dir}/include)

if (APPLE)
    set(lib_dir ${platform_dir}/lib)
    set(implib ${lib_dir}/${implib_prefix}${PROJECT_NAME}${implib_suffix})
    set(dll ${lib_dir}/${dll_prefix}${PROJECT_NAME}${dll_suffix})
    set(bin_dir ${platform_dir}/bin)
    set(static_lib ${bin_dir}/lib${PROJECT_NAME}.a)
    add_static_import_library(${PROJECT_NAME}${static_suffix} ${static_lib} ${include_dir})
    add_import_library(${PROJECT_NAME} ${implib} ${dll} ${include_dir})
else ()
    message(STATUS "No prebuilt artnet import library for this platform (${NAP_THIRDPARTY_PLATFORM_DIR}/${ARCH})")
endif ()
