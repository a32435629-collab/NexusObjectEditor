cmake_minimum_required(VERSION 3.20)

project(NexusObjectEditor
    VERSION 0.1.0
    DESCRIPTION "C++17 interactive UI object editor core"
    LANGUAGES CXX
)

option(NEXUS_EDITOR_BUILD_TESTS "Build NexusObjectEditor tests" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(Core)
add_subdirectory(ObjectExplorer)
add_subdirectory(Gizmo)
add_subdirectory(Rendering)
add_subdirectory(Hierarchy)
add_subdirectory(History)
add_subdirectory(Input)
add_subdirectory(Inspector)
add_subdirectory(Selection)
add_subdirectory(Snap)
add_subdirectory(Canvas)
add_subdirectory(EditorApp)

if(NEXUS_EDITOR_BUILD_TESTS)
    enable_testing()
    add_subdirectory(Tests)
endif()
