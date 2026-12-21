add_library(NexusObjectEditorSelection STATIC
    SelectionSystem.cpp
    HitTesting.cpp
    MarqueeSelection.cpp
)
add_library(NexusObjectEditor::Selection ALIAS NexusObjectEditorSelection)
target_include_directories(NexusObjectEditorSelection PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)
target_compile_features(NexusObjectEditorSelection PUBLIC cxx_std_17)
target_link_libraries(NexusObjectEditorSelection PUBLIC NexusObjectEditor::Core)
if(MSVC)
 target_compile_options(NexusObjectEditorSelection PRIVATE /W4 /permissive-)
else()
 target_compile_options(NexusObjectEditorSelection PRIVATE -Wall -Wextra -Wpedantic)
endif()
