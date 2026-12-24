option(NEXUS_EDITOR_BUILD_APP "Build the ImGui desktop editor application" OFF)

if(WIN32 AND NEXUS_EDITOR_BUILD_APP)
    include(FetchContent)
    set(FETCHCONTENT_UPDATES_DISCONNECTED ON CACHE BOOL "" FORCE)
    FetchContent_Declare(imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.91.9b
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(imgui)

    add_library(NexusObjectEditorImGui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
        ImGuiDrawListContext.cpp
    )
    target_include_directories(NexusObjectEditorImGui PUBLIC
        ${PROJECT_SOURCE_DIR}
        ${imgui_SOURCE_DIR}
    )
    target_link_libraries(NexusObjectEditorImGui PUBLIC
        NexusObjectEditor::Canvas
        d3d11 dxgi comdlg32 mfplat mfreadwrite mfuuid ole32 windowsapp
    )
    target_compile_features(NexusObjectEditorImGui PUBLIC cxx_std_17)

    add_executable(NexusObjectEditorApp WIN32 main.cpp)
    target_link_libraries(NexusObjectEditorApp PRIVATE
        NexusObjectEditorImGui
        NexusObjectEditor::Canvas
        NexusObjectEditor::Core
        NexusObjectEditor::Gizmo
        d3d11 dxgi comdlg32 mfplat mfreadwrite mfuuid ole32 windowsapp
    )
    target_compile_features(NexusObjectEditorApp PRIVATE cxx_std_17)
endif()
