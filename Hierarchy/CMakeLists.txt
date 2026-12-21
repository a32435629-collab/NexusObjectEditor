add_library(NexusObjectEditorHierarchy STATIC
    HierarchyTree.cpp
    ParentSystem.cpp
    GroupSystem.cpp
)

add_library(NexusObjectEditor::Hierarchy ALIAS NexusObjectEditorHierarchy)

target_include_directories(NexusObjectEditorHierarchy
    PUBLIC
        ${PROJECT_SOURCE_DIR}
)

target_compile_features(NexusObjectEditorHierarchy PUBLIC cxx_std_17)
target_link_libraries(NexusObjectEditorHierarchy PUBLIC NexusObjectEditor::Core)
