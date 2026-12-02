include(${NAP_ROOT}/cmake/nap_utilities.cmake)

# websocketpp is header-only, headers live in thirdparty/websocketpp/install/include
set(WEBSOCKETPP_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/websocketpp/install/include)
target_include_directories(${PROJECT_NAME} PUBLIC ${WEBSOCKETPP_INCLUDE_DIR})
target_include_directories(${static_target} INTERFACE ${WEBSOCKETPP_INCLUDE_DIR})

# preprocessor
target_compile_definitions(${PROJECT_NAME} PUBLIC _WEBSOCKETPP_CPP11_INTERNAL_)
target_compile_definitions(${static_target} INTERFACE _WEBSOCKETPP_CPP11_INTERNAL_)

if (APPLE)
    # The TLS transport uses OpenSSL, provided by napopenssl's import libraries
    target_link_import_library(${PROJECT_NAME} ssl)
    target_link_import_library(${PROJECT_NAME} crypto)
    target_link_import_library(${static_target} ssl${static_suffix})
    target_link_import_library(${static_target} crypto${static_suffix})
endif ()

add_license(websocketpp ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/websocketpp/COPYING)
