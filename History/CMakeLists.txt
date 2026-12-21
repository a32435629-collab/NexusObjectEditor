add_library(NexusObjectEditorHistory STATIC
    UndoRedoSystem.cpp
)
add_library(NexusObjectEditor::History ALIAS NexusObjectEditorHistory)
target_include_directories(NexusObjectEditorHistory PUBLIC ${PROJECT_SOURCE_DIR})
target_compile_features(NexusObjectEditorHistory PUBLIC cxx_std_17)
target_link_libraries(NexusObjectEditorHistory PUBLIC NexusObjectEditor::Core NexusObjectEditor::Hierarchy)
