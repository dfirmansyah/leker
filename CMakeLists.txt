cmake_minimum_required(VERSION 3.10)
project(leker)

# Force static linking of MinGW runtime for all targets 
if(MINGW) 
    message(STATUS ">>> Enabling full static linking for MinGW build") 
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static") 
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -static") 
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -static -static-libgcc -static-libstdc++ -pthread") 
endif()


set(BUILD_UTILS OFF CACHE BOOL "" FORCE )
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries" FORCE)
set(GLEW_USE_STATIC_LIBS ON CACHE BOOL "Use static GLEW" FORCE)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE )
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE )
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE )
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE )
# Disable Wayland to avoid missing libxkbcommon on Linux (WSL2)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_X11 ON CACHE BOOL "" FORCE)

set(ROOTDIR "${CMAKE_SOURCE_DIR}")

find_package( OpenGL REQUIRED )

add_subdirectory(${ROOTDIR}/libs/glew-2.1.0/build/cmake glew)
add_subdirectory(${ROOTDIR}/libs/glfw-3.4 glfw)

set(LIB_INCLUDES
    "${ROOTDIR}/libs/glew-2.1.0/include"
    "${ROOTDIR}/libs/glfw-3.4/include"
)

# Define a variable for the ImGui source directory
set(IMGUI_DIR "${ROOTDIR}/libs/imgui-1.92.5-docking")

# Add ImGui as a library, including the necessary source files and backends
add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/misc/cpp/imgui_stdlib.cpp
    # Include necessary OpenGL backend files
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

set(APP_INCLUDES
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
    "${IMGUI_DIR}/misc/cpp"
)

target_include_directories(imgui PUBLIC
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${IMGUI_DIR}/misc/cpp
)

# Create the executable
add_executable(leker 
    src/main.cpp
)

# Remove the console
if (WIN32)
    # set_target_properties(leker PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

target_include_directories(imgui PUBLIC
    ${LIB_INCLUDES}
    ${CMAKE_CURRENT_SOURCE_DIR}
)

set(LINKER_LIBS imgui glew glfw)

if(WIN32)
    set(LINKER_LIBS ${LINKER_LIBS} ws2_32)
elseif(UNIX AND NOT APPLE)
    set(LINKER_LIBS ${LINKER_LIBS})
endif()

# Link to the pipeline library. 
# CMake handles the include paths and C++11 requirements automatically!
target_link_libraries(leker PRIVATE ${LINKER_LIBS})


set(COPY_IF_MISSING_SCRIPT ${CMAKE_BINARY_DIR}/copy_if_missing.cmake)

file(WRITE ${COPY_IF_MISSING_SCRIPT}
"if(NOT EXISTS \"\${DST}\")
    configure_file(\"\${SRC}\" \"\${DST}\" COPYONLY)
endif()
")

set(FONT_FILE "PlusJakartaSans-Regular.ttf")
if(WIN32)
add_custom_command(TARGET leker POST_BUILD
    COMMAND ${CMAKE_COMMAND}
        -DSRC=${CMAKE_SOURCE_DIR}/res/${FONT_FILE}
        -DDST=$<TARGET_FILE_DIR:leker>/${FONT_FILE}
        -P ${COPY_IF_MISSING_SCRIPT}
)
elseif(UNIX AND NOT APPLE)

set(APPDIR ${CMAKE_BINARY_DIR}/AppDir)

add_custom_command(TARGET radar_view POST_BUILD
    COMMAND ${CMAKE_COMMAND}
        -DSRC=${CMAKE_SOURCE_DIR}/${FONT_FILE}
        -DDST=${APPDIR_BIN}/${FONT_FILE}
        -P ${COPY_IF_MISSING_SCRIPT}
)
endif()
