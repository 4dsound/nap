include(${NAP_ROOT}/cmake/nap_utilities.cmake)

project(openssl)

set(platform_dir ${CMAKE_CURRENT_SOURCE_DIR}/${NAP_THIRDPARTY_PLATFORM_DIR}/${ARCH})
set(include_dir ${platform_dir}/include)

if (APPLE)
    set(lib_dir ${platform_dir}/lib)
    set(bin_dir ${platform_dir}/bin)
    foreach(libname crypto ssl)
        # static variant
        set(static_lib ${bin_dir}/lib${libname}.a)
        add_static_import_library(${libname}${static_suffix} ${static_lib} ${include_dir})
        # shared variant
        set(implib ${lib_dir}/${implib_prefix}${libname}${implib_suffix})
        set(dll ${lib_dir}/${dll_prefix}${libname}${dll_suffix})
        add_import_library(${libname} ${implib} ${dll} ${include_dir})
    endforeach()
else ()
    message(STATUS "No prebuilt openssl import library for this platform (${NAP_THIRDPARTY_PLATFORM_DIR}/${ARCH})")
endif ()
