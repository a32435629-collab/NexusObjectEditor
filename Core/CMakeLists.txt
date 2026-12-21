add_library(NexusObjectEditorCore STATIC
    ObjectRegistry.cpp
)

add_library(NexusObjectEditor::Core ALIAS NexusObjectEditorCore)

target_include_directories(NexusObjectEditorCore
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
)

target_compile_features(NexusObjectEditorCore PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(NexusObjectEditorCore PRIVATE /W4 /permissive-)
else()
    target_compile_options(NexusObjectEditorCore PRIVATE -Wall -Wextra -Wpedantic)
endif()
