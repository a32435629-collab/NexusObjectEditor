#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <tchar.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"

#include "Core/ObjectRegistry.h"
#include "Canvas/Canvas.h"
#include "ImGuiDrawListContext.h"
#include "Hierarchy/ParentSystem.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using namespace nexus::editor;

static ID3D11Device* gDevice=nullptr;
static ID3D11DeviceContext* gContext=nullptr;
static IDXGISwapChain* gSwapChain=nullptr;
static ID3D11RenderTargetView* gTarget=nullptr;
static HWND gWindow=nullptr;

static void CreateTarget(){
    ID3D11Texture2D* backBuffer=nullptr;
    if(SUCCEEDED(gSwapChain->GetBuffer(0,IID_PPV_ARGS(&backBuffer)))){
        gDevice->CreateRenderTargetView(backBuffer,nullptr,&gTarget);
        backBuffer->Release();
    }
}
static void CleanupTarget(){if(gTarget){gTarget->Release();gTarget=nullptr;}}
static bool CreateDevice(HWND hwnd){
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount=2;sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.OutputWindow=hwnd;
    sd.SampleDesc.Count=1;sd.Windowed=TRUE;sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
    UINT flags=0;
#if defined(_DEBUG)
    flags|=D3D11_CREATE_DEVICE_DEBUG;
#endif
    D3D_FEATURE_LEVEL level{};
    const D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_0};
    if(FAILED(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,flags,
        levels,2,D3D11_SDK_VERSION,&sd,&gSwapChain,&gDevice,&level,&gContext)))return false;
    CreateTarget();return gTarget!=nullptr;
}
static void DestroyDevice(){
    CleanupTarget();if(gSwapChain){gSwapChain->Release();gSwapChain=nullptr;}
    if(gContext){gContext->Release();gContext=nullptr;}
    if(gDevice){gDevice->Release();gDevice=nullptr;}
}
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);
static LRESULT WINAPI WndProc(HWND hwnd,UINT msg,WPARAM wParam,LPARAM lParam){
    if(ImGui_ImplWin32_WndProcHandler(hwnd,msg,wParam,lParam))return 1;
    switch(msg){
    case WM_SIZE:
        if(gDevice&&wParam!=SIZE_MINIMIZED){CleanupTarget();gSwapChain->ResizeBuffers(0,LOWORD(lParam),HIWORD(lParam),DXGI_FORMAT_UNKNOWN,0);CreateTarget();}
        return 0;
    case WM_SYSCOMMAND:if((wParam&0xfff0)==SC_KEYMENU)return 0;break;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    default:break;
    }
    return DefWindowProc(hwnd,msg,wParam,lParam);
}

static void DrawInspector(ObjectRegistry& registry,Canvas& canvas){
    ImGui::Begin("Inspector");
    const auto selected=canvas.selection().selected();
    if(selected.empty()){ImGui::TextDisabled("Select an object to inspect.");ImGui::End();return;}
    if(selected.size()>1)ImGui::Text("%zu objects selected",selected.size());
    UIObject* object=registry.find(canvas.selection().primary());
    if(!object){ImGui::End();return;}
    char name[256]{};std::snprintf(name,sizeof(name),"%s",object->name.c_str());
    if(ImGui::InputText("Name",name,sizeof(name)))object->name=name;
    ImGui::Separator();
    if(ImGui::CollapsingHeader("Transform",ImGuiTreeNodeFlags_DefaultOpen)){
        float position[2]={object->transform.position.x,object->transform.position.y};
        if(ImGui::DragFloat2("Position",position,0.5f)){object->transform.position={position[0],position[1]};}
        float size[2]={object->transform.size.x,object->transform.size.y};
        if(ImGui::DragFloat2("Size",size,0.5f,0.0f,100000.0f)){object->transform.setSize({size[0],size[1]});}
        float scale[2]={object->transform.scale.x,object->transform.scale.y};
        if(ImGui::DragFloat2("Scale",scale,0.01f,0.0f,1000.0f)){object->transform.setScale({scale[0],scale[1]});}
        float degrees=object->transform.rotation*57.2957795f;
        if(ImGui::DragFloat("Rotation", &degrees,0.25f))object->transform.rotation=degrees*0.0174532925f;
    }
    if(ImGui::CollapsingHeader("Appearance",ImGuiTreeNodeFlags_DefaultOpen)){
        float color[4]={object->fillColor.r,object->fillColor.g,object->fillColor.b,object->fillColor.a};
        if(ImGui::ColorEdit4("Fill",color))object->fillColor={color[0],color[1],color[2],color[3]};
        ImGui::DragFloat("Opacity",&object->opacity,0.01f,0.0f,1.0f);
        ImGui::DragFloat("Corner radius",&object->cornerRadius,0.5f,0.0f,1000.0f);
        ImGui::Checkbox("Visible",&object->visible);
        ImGui::Checkbox("Locked",&object->locked);
    }
    ImGui::End();
}
static void DrawHierarchy(ObjectRegistry& registry,Canvas& canvas){
    ImGui::Begin("Hierarchy");
    if(ImGui::Button("+ Rectangle")){
        ObjectId id=registry.create("Rectangle");
        if(UIObject* o=registry.find(id)){o->transform.position={80.0f,80.0f};o->transform.size={140.0f,90.0f};}
        canvas.selection().select(id);
    }
    ImGui::SameLine();
    if(ImGui::Button("+ Ellipse")){
        ObjectId id=registry.create("Ellipse");
        if(UIObject* o=registry.find(id)){o->shape=ShapeType::Ellipse;o->transform.position={110.0f,110.0f};o->transform.size={110.0f,110.0f};o->fillColor={0.92f,0.42f,0.32f,1.0f};}
        canvas.selection().select(id);
    }
    ImGui::Separator();
    for(ObjectId id:registry.ids()){
        UIObject* object=registry.find(id);if(!object)continue;
        ImGui::PushID(static_cast<int>(id.value()&0x7fffffff));
        bool active=canvas.selection().isSelected(id);
        if(ImGui::Selectable(object->name.c_str(),active))canvas.selection().select(id);
        ImGui::SameLine();
        ImGui::TextDisabled("#%llu",static_cast<unsigned long long>(id.value()));
        ImGui::PopID();
    }
    if(ImGui::Button("Delete selected")&&!canvas.selection().selected().empty()){
        const auto ids=canvas.selection().selected();
        for(ObjectId id:ids)registry.erase(id);
        canvas.selection().clear();
    }
    ImGui::End();
}
static void DrawCanvas(ObjectRegistry& registry,Canvas& canvas){
    ImGui::Begin("Canvas");
    ImGui::TextDisabled("LMB: select / drag    Shift: add    Ctrl: toggle    MMB: pan    Wheel: zoom");
    ImGui::SameLine();
    if(ImGui::SmallButton("Reset view"))canvas.input().resetView();
    ImVec2 origin=ImGui::GetCursorScreenPos();
    ImVec2 available=ImGui::GetContentRegionAvail();
    available.x=std::max(1.0f,available.x);available.y=std::max(1.0f,available.y);
    ImGui::InvisibleButton("##canvas_surface",available,ImGuiButtonFlags_MouseButtonLeft|ImGuiButtonFlags_MouseButtonMiddle|ImGuiButtonFlags_MouseButtonRight);
    ImDrawList* draw=ImGui::GetWindowDrawList();
    const Rect bounds{{origin.x,origin.y},{origin.x+available.x,origin.y+available.y}};
    draw->AddRectFilled(origin,{origin.x+available.x,origin.y+available.y},IM_COL32(25,27,32,255),4.0f);
    canvas.setBounds(bounds);
    ImGuiDrawListContext renderer(draw);
    canvas.render(renderer);
    ImGuiIO& io=ImGui::GetIO();
    const ImVec2 mouse=io.MousePos;
    const Vec2 p{mouse.x,mouse.y};
    InputModifiers modifiers=InputModifiers::None;
    if(io.KeyShift)modifiers=modifiers|InputModifiers::Shift;
    if(io.KeyCtrl)modifiers=modifiers|InputModifiers::Control;
    if(ImGui::IsItemHovered()){
        if(ImGui::IsMouseClicked(ImGuiMouseButton_Left))canvas.pointerDown({p,{},PointerButton::Left,modifiers,0});
        if(ImGui::IsMouseClicked(ImGuiMouseButton_Middle))canvas.pointerDown({p,{},PointerButton::Middle,modifiers,0});
        if(io.MouseWheel!=0.0f)canvas.pointerWheel(p,io.MouseWheel);
    }
    // Continue active drags/pans even when the pointer leaves the canvas widget.
    if(ImGui::IsMouseDown(ImGuiMouseButton_Left)||ImGui::IsMouseDown(ImGuiMouseButton_Middle))
        canvas.pointerMove({p,{},PointerButton::None,modifiers,0});
    if(ImGui::IsMouseReleased(ImGuiMouseButton_Left))canvas.pointerUp({p,{},PointerButton::Left,modifiers,0});
    if(ImGui::IsMouseReleased(ImGuiMouseButton_Middle))canvas.pointerUp({p,{},PointerButton::Middle,modifiers,0});
    ImGui::End();
}

int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR,int){
    WNDCLASSEX wc{sizeof(WNDCLASSEX),CS_CLASSDC,WndProc,0,0,instance,nullptr,nullptr,nullptr,nullptr,_T("NexusObjectEditorWindow"),nullptr};
    RegisterClassEx(&wc);
    gWindow=CreateWindow(wc.lpszClassName,_T("Nexus Object Editor"),WS_OVERLAPPEDWINDOW,100,100,1440,900,nullptr,nullptr,wc.hInstance,nullptr);
    if(!CreateDevice(gWindow)){DestroyDevice();UnregisterClass(wc.lpszClassName,wc.hInstance);return 1;}
    ShowWindow(gWindow,SW_SHOWDEFAULT);UpdateWindow(gWindow);
    IMGUI_CHECKVERSION();ImGui::CreateContext();
    ImGuiIO& io=ImGui::GetIO();io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    ImGuiStyle& style=ImGui::GetStyle();style.WindowRounding=6.0f;style.FrameRounding=4.0f;style.GrabRounding=4.0f;style.ItemSpacing={8,6};
    ImGui_ImplWin32_Init(gWindow);ImGui_ImplDX11_Init(gDevice,gContext);

    ObjectRegistry registry;Canvas canvas(registry);
    ObjectId first=registry.create("Welcome rectangle");
    if(UIObject* o=registry.find(first)){o->transform.position={100,100};o->transform.size={220,130};}
    ObjectId second=registry.create("Accent ellipse");
    if(UIObject* o=registry.find(second)){o->shape=ShapeType::Ellipse;o->transform.position={390,180};o->transform.size={120,120};o->fillColor={0.95f,0.38f,0.30f,1};}
    bool running=true;
    while(running){
        MSG msg;while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessage(&msg);if(msg.message==WM_QUIT)running=false;}
        if(!running)break;
        ImGui_ImplDX11_NewFrame();ImGui_ImplWin32_NewFrame();ImGui::NewFrame();
        ImGui::SetNextWindowPos({0,0},ImGuiCond_Always);ImGui::SetNextWindowSize(io.DisplaySize,ImGuiCond_Always);
        ImGui::Begin("Nexus Workspace",nullptr,ImGuiWindowFlags_MenuBar|ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBringToFrontOnFocus);
        if(ImGui::BeginMenuBar()){
            if(ImGui::BeginMenu("File")){if(ImGui::MenuItem("Exit"))PostMessage(gWindow,WM_CLOSE,0,0);ImGui::EndMenu();}
            if(ImGui::BeginMenu("Edit")){if(ImGui::MenuItem("Deselect all"))canvas.selection().clear();ImGui::EndMenu();}
            ImGui::EndMenuBar();
        }
        ImGui::Text("NEXUS OBJECT EDITOR");ImGui::SameLine();ImGui::TextDisabled("  |  Prototype UI");
        ImGui::Separator();
        ImGui::BeginChild("WorkspacePanels",ImVec2(0,0),false);
        ImGui::BeginChild("LeftPanel",ImVec2(245,0),true);DrawHierarchy(registry,canvas);ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("CenterPanel",ImVec2(0,0),false);DrawCanvas(registry,canvas);ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("RightPanel",ImVec2(285,0),true);DrawInspector(registry,canvas);ImGui::EndChild();
        ImGui::EndChild();ImGui::End();
        ImGui::Render();
        const float clear[4]={0.055f,0.060f,0.070f,1.0f};
        gContext->OMSetRenderTargets(1,&gTarget,nullptr);gContext->ClearRenderTargetView(gTarget,clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());gSwapChain->Present(1,0);
    }
    ImGui_ImplDX11_Shutdown();ImGui_ImplWin32_Shutdown();ImGui::DestroyContext();
    DestroyDevice();DestroyWindow(gWindow);UnregisterClass(wc.lpszClassName,wc.hInstance);
    return 0;
}
