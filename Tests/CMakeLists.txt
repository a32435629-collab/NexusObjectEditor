add_executable(NexusObjectEditorTests TestMain.cpp)
target_compile_features(NexusObjectEditorTests PRIVATE cxx_std_17)
target_link_libraries(NexusObjectEditorTests PRIVATE
    NexusObjectEditor::Core
    NexusObjectEditor::Selection
    NexusObjectEditor::Snap
    NexusObjectEditor::Hierarchy
    NexusObjectEditor::Canvas
    NexusObjectEditor::Gizmo
    NexusObjectEditor::Inspector
    NexusObjectEditor::Rendering
)
if(MSVC)
    target_compile_options(NexusObjectEditorTests PRIVATE /W4 /permissive-)
else()
    target_compile_options(NexusObjectEditorTests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME NexusObjectEditorTests COMMAND NexusObjectEditorTests)
