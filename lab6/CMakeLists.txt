cmake_minimum_required(VERSION 3.21)
project(TransformLab VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_GUI "Build Qt application" ON)
if(MSVC)
    add_compile_options(/utf-8 /W4)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(transform_core STATIC src/math/Transform.cpp src/model/LetterMesh.cpp src/model/PartMesh.cpp src/render/Rasterizer.cpp)
target_include_directories(transform_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
if(NOT BUILD_GUI)
    return()
endif()
find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets)
add_executable(TransformLab WIN32 src/main.cpp src/view/MainWindow.cpp src/view/MainWindow.h src/view/SceneWidget.cpp src/view/SceneWidget.h)
target_link_libraries(TransformLab PRIVATE transform_core Qt6::Core Qt6::Gui Qt6::Widgets)
set_target_properties(TransformLab PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>/TransformLab")

set(STEEL_TEXTURE "${CMAKE_CURRENT_SOURCE_DIR}/assets/steel_textures/brushed-steel_albedo.png")

add_custom_command(TARGET TransformLab POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
        "${STEEL_TEXTURE}"
        "$<TARGET_FILE_DIR:TransformLab>/steel.png"
    VERBATIM
)

install(TARGETS TransformLab RUNTIME DESTINATION .)
install(FILES "${STEEL_TEXTURE}" DESTINATION . RENAME steel.png)
install(FILES README.md DESTINATION .)
install(DIRECTORY docs DESTINATION .)
set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME "TransformLab")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "TransformLab-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/release")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)

if(WIN32)
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/DeployWindows-$<CONFIG>.cmake" CONTENT [=[
if(NOT CMAKE_INSTALL_CONFIG_NAME STREQUAL "Release")
    message(FATAL_ERROR "Select Release before packaging.")
endif()
set(_qmake "$<TARGET_FILE:Qt6::qmake>")
execute_process(COMMAND "${_qmake}" -query QT_INSTALL_BINS OUTPUT_VARIABLE _qt_bins OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(COMMAND "${_qmake}" -query QT_INSTALL_PLUGINS OUTPUT_VARIABLE _qt_plugins OUTPUT_STRIP_TRAILING_WHITESPACE)
set(_windeployqt "${_qt_bins}/windeployqt.exe")
execute_process(COMMAND "${_windeployqt}" --release --compiler-runtime --no-translations --dir "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}" "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/TransformLab.exe" RESULT_VARIABLE _result)
if(NOT _result EQUAL 0)
    message(FATAL_ERROR "windeployqt failed")
endif()
]=])
    install(SCRIPT "${CMAKE_BINARY_DIR}/DeployWindows-$<CONFIG>.cmake")
endif()


file(GENERATE
    OUTPUT "${CMAKE_BINARY_DIR}/CreateRelease-$<CONFIG>.cmake"
    CONTENT "
if(NOT \"$<CONFIG>\" STREQUAL \"Release\")
    message(FATAL_ERROR \"Select the Release build configuration in Qt Creator.\")
endif()
execute_process(
    COMMAND \"${CMAKE_CPACK_COMMAND}\" --config \"${CMAKE_BINARY_DIR}/CPackConfig.cmake\" -C Release
    RESULT_VARIABLE result
)
if(NOT result EQUAL 0)
    message(FATAL_ERROR \"Release packaging failed.\")
endif()
"
)
add_custom_target(CreateRelease
    COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_BINARY_DIR}/CreateRelease-$<CONFIG>.cmake"
    DEPENDS TransformLab
    USES_TERMINAL
    VERBATIM
)

