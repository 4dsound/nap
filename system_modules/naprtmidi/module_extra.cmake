# Links rtmidi, used by the midi port classes to access hardware midi devices.
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/rtmidi)
target_link_import_library(${PROJECT_NAME} rtmidi)
target_link_import_library(${static_target} rtmidi)
if (WIN32)
    target_link_libraries(${PROJECT_NAME} winmm)
endif()

add_license(rtmidi ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/rtmidi/source/README.md)
