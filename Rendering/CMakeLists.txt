add_library(NexusObjectEditorRendering STATIC
    ObjectRenderer.cpp
    ShapeRenderer.cpp
    SelectionRenderer.cpp
    SoftwareRenderContext.cpp
)
add_library(NexusObjectEditor::Rendering ALIAS NexusObjectEditorRendering)
target_include_directories(NexusObjectEditorRendering PUBLIC ${PROJECT_SOURCE_DIR})
target_compile_features(NexusObjectEditorRendering PUBLIC cxx_std_17)
target_link_libraries(NexusObjectEditorRendering PUBLIC NexusObjectEditor::Core NexusObjectEditor::Gizmo)
