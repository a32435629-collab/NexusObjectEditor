add_library(NexusObjectEditorObjectExplorer STATIC
    ObjectExplorer.cpp
)

add_library(NexusObjectEditor::ObjectExplorer ALIAS NexusObjectEditorObjectExplorer)

target_link_libraries(NexusObjectEditorObjectExplorer
    PUBLIC
        NexusObjectEditor::Core
)

target_include_directories(NexusObjectEditorObjectExplorer
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
)

target_compile_features(NexusObjectEditorObjectExplorer PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(NexusObjectEditorObjectExplorer PRIVATE /W4 /permissive-)
else()
    target_compile_options(NexusObjectEditorObjectExplorer PRIVATE -Wall -Wextra -Wpedantic)
endif()
