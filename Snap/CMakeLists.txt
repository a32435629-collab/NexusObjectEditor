add_library(NexusObjectEditorSnap STATIC
    GridSnap.cpp
    ObjectSnap.cpp
    SnapSystem.cpp
)
add_library(NexusObjectEditor::Snap ALIAS NexusObjectEditorSnap)
target_include_directories(NexusObjectEditorSnap PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)
target_compile_features(NexusObjectEditorSnap PUBLIC cxx_std_17)
target_link_libraries(NexusObjectEditorSnap PUBLIC NexusObjectEditor::Core)
if(MSVC)
    target_compile_options(NexusObjectEditorSnap PRIVATE /W4 /permissive-)
else()
    target_compile_options(NexusObjectEditorSnap PRIVATE -Wall -Wextra -Wpedantic)
endif()
