add_library(NexusObjectEditorCanvas STATIC Canvas.cpp)
add_library(NexusObjectEditor::Canvas ALIAS NexusObjectEditorCanvas)
target_include_directories(NexusObjectEditorCanvas PUBLIC ${PROJECT_SOURCE_DIR})
target_compile_features(NexusObjectEditorCanvas PUBLIC cxx_std_17)
target_link_libraries(NexusObjectEditorCanvas PUBLIC
    NexusObjectEditor::Core
    NexusObjectEditor::Input
    NexusObjectEditor::Selection
    NexusObjectEditor::Rendering
    NexusObjectEditor::Snap
)
