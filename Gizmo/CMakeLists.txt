add_library(NexusObjectEditorGizmo STATIC
    Gizmo.cpp
    Handles.cpp
    ResizeTool.cpp
    RotateTool.cpp
    PivotSystem.cpp
)

add_library(NexusObjectEditor::Gizmo ALIAS NexusObjectEditorGizmo)

target_link_libraries(NexusObjectEditorGizmo PUBLIC NexusObjectEditor::Core)

target_include_directories(NexusObjectEditorGizmo
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
)

target_compile_features(NexusObjectEditorGizmo PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(NexusObjectEditorGizmo PRIVATE /W4 /permissive-)
else()
    target_compile_options(NexusObjectEditorGizmo PRIVATE -Wall -Wextra -Wpedantic)
endif()
