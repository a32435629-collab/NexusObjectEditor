#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <tchar.h>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <utility>
#include <commdlg.h>
#include <vector>
#include <unordered_map>
#include <regex>
#include <map>
#include <cstring>
#include <chrono>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <propvarutil.h>
#include <wrl/client.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/base.h>

#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"

#include "Core/ObjectRegistry.h"
#include "Canvas/Canvas.h"
#include "Gizmo/Gizmo.h"
#include "ImGuiDrawListContext.h"
#include "Hierarchy/ParentSystem.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using namespace nexus::editor;

static Gizmo gGizmo;
static ObjectId gGizmoObject{};
static bool gGizmoDragging = false;
static bool gKeepAspect = false;
static float gRotationSnapDegrees = 15.0f;
static bool gRadiusDragging = false;
static ObjectId gRadiusObject{};
struct UIConnection { ObjectId from{}; ObjectId to{}; };
static std::vector<UIConnection> gConnections;
static bool gConnectMode = false;
static ObjectId gConnectSource{};
static ObjectId gContextObject{};
static std::string gBuilderStatus;
struct ScriptAsset { std::string path; std::string functionName = "OnClick"; std::string source; };
static std::unordered_map<unsigned long long, ScriptAsset> gScripts;
static std::unordered_map<unsigned long long, unsigned long long> gButtonScripts;
static std::unordered_map<unsigned long long, std::string> gTextScripts;
static std::unordered_map<unsigned long long, std::string> gTextOutputs;
static unsigned long long gLoadedDisplayScript = 0;
static char gDisplayScriptBuffer[8192]{};
static std::string gNowPlayingTitle;
static std::chrono::steady_clock::time_point gNextMediaPoll{};
static winrt::Windows::Media::Control::GlobalSystemMediaTransportControlsSessionManager gMediaSessionManager{nullptr};
static std::unordered_map<unsigned long long, float> gDisplayMarqueeOffsets;
static unsigned long long gEditingScript = 0;
static bool gOpenScriptEditor = false;

static void ApplyMaterial(UIObject& object, int material) {
    object.materialId = material;
    switch (material) {
    case 0: // Default
        object.fillColor = {0.25f, 0.55f, 0.95f, 1.0f};
        object.strokeColor = {0.08f, 0.08f, 0.08f, 1.0f};
        object.strokeWidth = 0.0f; object.opacity = 1.0f; break;
    case 1: // Midnight
        object.fillColor = {0.055f, 0.075f, 0.12f, 1.0f};
        object.strokeColor = {0.18f, 0.22f, 0.32f, 1.0f};
        object.strokeWidth = 1.0f; object.opacity = 1.0f; break;
    case 2: // Glass
        object.fillColor = {0.16f, 0.20f, 0.29f, 0.76f};
        object.strokeColor = {0.66f, 0.76f, 0.92f, 0.55f};
        object.strokeWidth = 1.25f; object.opacity = 0.94f; break;
    case 3: // Frost
        object.fillColor = {0.72f, 0.82f, 0.94f, 0.88f};
        object.strokeColor = {0.92f, 0.96f, 1.0f, 0.95f};
        object.strokeWidth = 1.0f; object.opacity = 1.0f; break;
    case 4: // Ocean
        object.fillColor = {0.06f, 0.31f, 0.48f, 1.0f};
        object.strokeColor = {0.22f, 0.72f, 0.92f, 1.0f};
        object.strokeWidth = 1.0f; object.opacity = 1.0f; break;
    case 5: // Violet
        object.fillColor = {0.31f, 0.16f, 0.52f, 1.0f};
        object.strokeColor = {0.72f, 0.48f, 0.96f, 1.0f};
        object.strokeWidth = 1.0f; object.opacity = 1.0f; break;
    case 6: // Rose
        object.fillColor = {0.56f, 0.16f, 0.30f, 1.0f};
        object.strokeColor = {0.98f, 0.48f, 0.66f, 1.0f};
        object.strokeWidth = 1.0f; object.opacity = 1.0f; break;
    case 7: // Outline
        object.fillColor = {0.08f, 0.09f, 0.12f, 0.12f};
        object.strokeColor = {0.68f, 0.76f, 0.90f, 1.0f};
        object.strokeWidth = 2.0f; object.opacity = 1.0f; break;
    default: break;
    }
}

static void DrawMaterialMenu(UIObject& object) {
    if (ImGui::BeginMenu("Material")) {
        static const char* names[] = {"Default", "Midnight", "Glass", "Frost", "Ocean", "Violet", "Rose", "Outline"};
        for (int i = 0; i < IM_ARRAYSIZE(names); ++i)
            if (ImGui::MenuItem(names[i])) ApplyMaterial(object, i);
        ImGui::EndMenu();
    }
}

static void RemoveObjectReferences(ObjectId id) {
    const auto key = static_cast<unsigned long long>(id.value());
    gScripts.erase(key);
    gButtonScripts.erase(key);
    gTextScripts.erase(key);
    gTextOutputs.erase(key);
    for (auto it = gButtonScripts.begin(); it != gButtonScripts.end();) {
        if (it->second == key) it = gButtonScripts.erase(it); else ++it;
    }
    gConnections.erase(std::remove_if(gConnections.begin(), gConnections.end(),
        [id](const UIConnection& link) { return link.from == id || link.to == id; }), gConnections.end());
}

static void OpenButtonScriptEditor(ObjectId id) {
    const auto key = static_cast<unsigned long long>(id.value());
    ScriptAsset& script = gScripts[key];
    if (script.functionName.empty()) script.functionName = "OnClick";
    gButtonScripts[key] = key;
    gEditingScript = key;
    gOpenScriptEditor = true;
}

static void DrawGizmoOverlay(ImDrawList* draw, const UIObject& object, const CanvasInput& input) {
    const Rect world = object.bounds();
    const Vec2 a = input.canvasToScreen(world.min), b = input.canvasToScreen(world.max);
    const ImU32 outline = IM_COL32(70, 160, 255, 255);
    draw->AddRect({a.x,a.y},{b.x,b.y},outline,0.0f,0,1.5f);
    if (gGizmo.mode() == GizmoMode::Move) {
        const Vec2 center = input.canvasToScreen(world.center());
        draw->AddCircleFilled({center.x,center.y},5.0f,IM_COL32(255,190,65,255));
        draw->AddLine({center.x-13,center.y},{center.x+13,center.y},IM_COL32(255,190,65,255),2.0f);
        draw->AddLine({center.x,center.y-13},{center.x,center.y+13},IM_COL32(255,190,65,255),2.0f);
        return;
    }
    const HandleSettings hs{8.0f/input.zoom(),28.0f/input.zoom(),5.0f/input.zoom()};
    const GizmoHandle handles[] = {GizmoHandle::TopLeft,GizmoHandle::Top,GizmoHandle::TopRight,
        GizmoHandle::Right,GizmoHandle::BottomRight,GizmoHandle::Bottom,GizmoHandle::BottomLeft,GizmoHandle::Left};
    for (GizmoHandle h : handles) {
        const Vec2 s = input.canvasToScreen(handlePosition(world,h,hs));
        draw->AddRectFilled({s.x-4,s.y-4},{s.x+4,s.y+4},IM_COL32(245,248,255,255));
        draw->AddRect({s.x-4,s.y-4},{s.x+4,s.y+4},outline);
    }
    const Vec2 top = input.canvasToScreen(handlePosition(world,GizmoHandle::Top,hs));
    const Vec2 rot = input.canvasToScreen(handlePosition(world,GizmoHandle::Rotate,hs));
    draw->AddLine({top.x,top.y},{rot.x,rot.y},IM_COL32(255,190,65,255),1.5f);
    draw->AddCircleFilled({rot.x,rot.y},5.0f,IM_COL32(255,190,65,255));
}

static ID3D11Device* gDevice=nullptr;
static ID3D11DeviceContext* gContext=nullptr;
static IDXGISwapChain* gSwapChain=nullptr;
static ID3D11RenderTargetView* gTarget=nullptr;
static HWND gWindow=nullptr;

struct VideoDisplayState {
    Microsoft::WRL::ComPtr<IMFSourceReader> reader;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shaderView;
    std::string path;
    UINT width = 0;
    UINT height = 0;
    LONG stride = 0;
    std::chrono::milliseconds frameInterval{33};
    std::chrono::steady_clock::time_point nextFrame{};
    bool failed = false;
};
static std::unordered_map<unsigned long long, VideoDisplayState> gVideoDisplays;

static void ResetVideoDisplay(VideoDisplayState& state) {
    state.shaderView.Reset();
    state.texture.Reset();
    state.reader.Reset();
    state.width = state.height = 0;
    state.stride = 0;
    state.frameInterval = std::chrono::milliseconds(33);
    state.nextFrame = {};
    state.failed = false;
}

static bool OpenVideoDisplay(VideoDisplayState& state, const std::string& path) {
    ResetVideoDisplay(state);
    state.path = path;
    if (path.empty() || !gDevice) return false;

    Microsoft::WRL::ComPtr<IMFAttributes> attributes;
    if (FAILED(MFCreateAttributes(&attributes, 2))) return false;
    if (FAILED(attributes->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE))) return false;
    const int wideLength = MultiByteToWideChar(CP_ACP, 0, path.c_str(), -1, nullptr, 0);
    if (wideLength <= 0) return false;
    std::vector<wchar_t> widePath(static_cast<std::size_t>(wideLength));
    if (MultiByteToWideChar(CP_ACP, 0, path.c_str(), -1, widePath.data(), wideLength) <= 0) return false;
    if (FAILED(MFCreateSourceReaderFromURL(widePath.data(), attributes.Get(), &state.reader))) return false;

    state.reader->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS, FALSE);
    if (FAILED(state.reader->SetStreamSelection(MF_SOURCE_READER_FIRST_VIDEO_STREAM, TRUE))) return false;

    Microsoft::WRL::ComPtr<IMFMediaType> mediaType;
    if (FAILED(MFCreateMediaType(&mediaType))) return false;
    mediaType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    mediaType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
    if (FAILED(state.reader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM, nullptr, mediaType.Get()))) return false;

    Microsoft::WRL::ComPtr<IMFMediaType> actualType;
    if (FAILED(state.reader->GetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM, &actualType))) return false;
    if (FAILED(MFGetAttributeSize(actualType.Get(), MF_MT_FRAME_SIZE, &state.width, &state.height)) ||
        state.width == 0 || state.height == 0) return false;

    UINT32 rateNumerator = 0, rateDenominator = 0;
    if (SUCCEEDED(MFGetAttributeRatio(actualType.Get(), MF_MT_FRAME_RATE, &rateNumerator, &rateDenominator)) &&
        rateNumerator > 0 && rateDenominator > 0) {
        const auto frameMs = static_cast<long long>(std::llround(
            1000.0 * static_cast<double>(rateDenominator) / static_cast<double>(rateNumerator)));
        state.frameInterval = std::chrono::milliseconds(std::max(1LL, frameMs));
    }

    UINT32 rawStride = 0;
    if (SUCCEEDED(actualType->GetUINT32(MF_MT_DEFAULT_STRIDE, &rawStride)))
        state.stride = static_cast<LONG>(rawStride);
    else
        state.stride = static_cast<LONG>(state.width * 4u);

    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = state.width;
    desc.Height = state.height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(gDevice->CreateTexture2D(&desc, nullptr, &state.texture))) return false;
    if (FAILED(gDevice->CreateShaderResourceView(state.texture.Get(), nullptr, &state.shaderView))) return false;
    return true;
}

static void UpdateVideoDisplay(VideoDisplayState& state) {
    if (!state.reader || !state.texture || state.failed) return;
    const auto now = std::chrono::steady_clock::now();
    if (state.nextFrame.time_since_epoch().count() != 0 && now < state.nextFrame) return;
    state.nextFrame = now + state.frameInterval;
    DWORD streamIndex = 0, flags = 0;
    LONGLONG timestamp = 0;
    Microsoft::WRL::ComPtr<IMFSample> sample;
    HRESULT hr = state.reader->ReadSample(MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0,
                                          &streamIndex, &flags, &timestamp, &sample);
    if (FAILED(hr)) { state.failed = true; return; }
    if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0) {
        PROPVARIANT position;
        PropVariantInit(&position);
        position.vt = VT_I8;
        position.hVal.QuadPart = 0;
        state.reader->SetCurrentPosition(GUID_NULL, position);
        PropVariantClear(&position);
        return;
    }
    if (!sample) return;

    Microsoft::WRL::ComPtr<IMFMediaBuffer> buffer;
    if (FAILED(sample->ConvertToContiguousBuffer(&buffer))) return;
    BYTE* data = nullptr;
    DWORD maxLength = 0, currentLength = 0;
    if (FAILED(buffer->Lock(&data, &maxLength, &currentLength))) return;

    const LONG pitch = std::abs(state.stride);
    const std::size_t rowBytes = static_cast<std::size_t>(state.width) * 4u;
    const std::size_t required = static_cast<std::size_t>(pitch) * state.height;
    if (pitch >= static_cast<LONG>(rowBytes) && currentLength >= required) {
        std::vector<unsigned char> pixels(rowBytes * state.height);
        for (UINT y = 0; y < state.height; ++y) {
            const UINT sourceY = state.stride >= 0 ? y : (state.height - 1u - y);
            std::memcpy(pixels.data() + static_cast<std::size_t>(y) * rowBytes,
                        data + static_cast<std::size_t>(sourceY) * static_cast<std::size_t>(pitch),
                        rowBytes);
        }
        gContext->UpdateSubresource(state.texture.Get(), 0, nullptr, pixels.data(),
                                    static_cast<UINT>(rowBytes), 0);
    }
    buffer->Unlock();
}

static void UpdateNowPlayingTitle() {
    const auto now = std::chrono::steady_clock::now();
    if (now < gNextMediaPoll) return;
    gNextMediaPoll = now + std::chrono::milliseconds(750);
    try {
        if (!gMediaSessionManager) {
            gMediaSessionManager =
                winrt::Windows::Media::Control::GlobalSystemMediaTransportControlsSessionManager::RequestAsync().get();
        }
        const auto session = gMediaSessionManager.GetCurrentSession();
        if (!session) { gNowPlayingTitle.clear(); return; }
        const auto playback = session.GetPlaybackInfo();
        using PlaybackStatus = winrt::Windows::Media::Control::GlobalSystemMediaTransportControlsSessionPlaybackStatus;
        if (playback.PlaybackStatus() != PlaybackStatus::Playing) {
            gNowPlayingTitle.clear();
            return;
        }
        const auto properties = session.TryGetMediaPropertiesAsync().get();
        gNowPlayingTitle = winrt::to_string(properties.Title());
    } catch (const winrt::hresult_error&) {
        gNowPlayingTitle.clear();
        gMediaSessionManager = nullptr;
    } catch (...) {
        gNowPlayingTitle.clear();
        gMediaSessionManager = nullptr;
    }
}

static void UpdateNowPlayingDisplays(const ObjectRegistry& registry) {
    UpdateNowPlayingTitle();
    for (const UIObject* object : registry.objects()) {
        if (!object || object->type != ObjectType::Display || !object->displayScriptMode) continue;
        if (object->displayScript.find("now_playing()") != std::string::npos) {
            const_cast<UIObject*>(object)->displayOutput =
                gNowPlayingTitle.empty() ? "Nothing is playing" : gNowPlayingTitle;
        }
    }
}

static void UpdateVideoDisplays(const ObjectRegistry& registry) {
    for (const UIObject* object : registry.objects()) {
        if (!object || object->type != ObjectType::Display || object->displayScriptMode || object->videoPath.empty()) continue;
        const auto key = static_cast<unsigned long long>(object->id.value());
        VideoDisplayState& state = gVideoDisplays[key];
        if (state.path != object->videoPath || (!state.reader && !state.failed)) {
            if (!OpenVideoDisplay(state, object->videoPath)) state.failed = true;
        }
        UpdateVideoDisplay(state);
    }
}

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

static std::string EscapeCppString(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (unsigned char c : value) {
        switch (c) {
        case '\\': out += "\\\\"; break;
        case '"':  out += "\\\""; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                static constexpr char hex[] = "0123456789ABCDEF";
                out += "\\x";
                out += hex[(c >> 4) & 0x0F];
                out += hex[c & 0x0F];
            } else {
                out += static_cast<char>(c);
            }
            break;
        }
    }
    return out;
}


static bool WriteProjectData(std::ostream& out, const ObjectRegistry& registry, const Canvas& canvas);
static bool LoadProjectData(std::istream& in, ObjectRegistry& registry, Canvas& canvas);
static std::string NexusHexEncode(const std::string& data) {
    static constexpr char digits[] = "0123456789ABCDEF";
    std::string out; out.reserve(data.size()*2);
    for (unsigned char c : data) { out.push_back(digits[c>>4]); out.push_back(digits[c&15]); }
    return out;
}
static bool NexusHexDecode(const std::string& hex, std::string& out) {
    if (hex.size()%2) return false;
    auto nibble=[](char c)->int {
        if(c>='0'&&c<='9') return c-'0';
        if(c>='A'&&c<='F') return c-'A'+10;
        if(c>='a'&&c<='f') return c-'a'+10;
        return -1;
    };
    out.clear(); out.reserve(hex.size()/2);
    for(std::size_t i=0;i<hex.size();i+=2) {
        int a=nibble(hex[i]), b=nibble(hex[i+1]);
        if(a<0||b<0) return false;
        out.push_back(static_cast<char>((a<<4)|b));
    }
    return true;
}

static bool SaveGeneratedUIScript(const ObjectRegistry& registry, const Canvas& canvas, const std::vector<UIConnection>& connections) {
    char path[MAX_PATH] = "GeneratedUI.cpp";
    OPENFILENAMEA dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.lpstrFilter = "C++ source (*.cpp)\0*.cpp\0All files (*.*)\0*.*\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.lpstrDefExt = "cpp";
    dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (!GetSaveFileNameA(&dialog)) return false;
    std::ofstream file(path, std::ios::binary);
    if (!file) return false;

    file << "// Generated by Nexus Object Editor UI Builder\n"
            "#include <imgui.h>\n#include <array>\n#include <utility>\n";
    for (const auto& entry : gScripts) {
        const ScriptAsset& script = entry.second;
        if (!script.path.empty()) {
            file << "#include \"" << EscapeCppString(script.path) << "\"\n";
        } else if (!script.source.empty()) {
            // Keep inline scripts inside the generated UI source.
            file << "\n// Embedded script for object " << entry.first << "\n";
            file << script.source << "\n";
        }
    }
    file << "\n";
    file << "static constexpr std::array<std::pair<unsigned long long, unsigned long long>, "
         << connections.size() << "> kUIConnections = {{\n";
    for (const auto& link : connections)
        file << "    {" << link.from.value() << "ull, " << link.to.value() << "ull},\n";
    file << "}};\n\ninline bool IsUIConnected(unsigned long long from, unsigned long long to) {\n"
            "    for (const auto& edge : kUIConnections) if (edge.first == from && edge.second == to) return true;\n"
            "    return false;\n}\n\nvoid DrawGeneratedUI()\n{\n    ImGui::Begin(\"Generated UI\");\n";

    for (const UIObject* object : registry.objects()) {
        if (!object || !object->visible) continue;
        const auto id = static_cast<unsigned long long>(object->id.value());
        const float x = object->transform.position.x;
        const float y = object->transform.position.y;
        const float w = object->transform.size.x;
        const float h = object->transform.size.y;
        file << "    ImGui::SetCursorPos(ImVec2(" << x << "f, " << y << "f));\n";
        if (object->type == ObjectType::Display) {
            file << "    ImGui::BeginChild(\"Display##" << id << "\", ImVec2(" << w << "f, " << h << "f), true);\n";
            if (object->displayScriptMode) {
                file << "    ImGui::TextUnformatted(\"" << EscapeCppString(object->displayOutput) << "\");\n";
            } else {
                file << "    ImGui::TextDisabled(\"VIDEO DISPLAY\");\n";
                if (!object->videoPath.empty())
                    file << "    ImGui::TextDisabled(\"" << EscapeCppString(object->videoPath) << "\");\n";
            }
            file << "    ImGui::EndChild();\n";
        } else if (object->type == ObjectType::Text) {
            file << "    ImGui::TextUnformatted(\"" << EscapeCppString(object->text) << "\");\n";
        } else if (object->type == ObjectType::Button) {
            file << "    if (ImGui::Button(\"" << EscapeCppString(object->name) << "##" << id
                 << "\", ImVec2(" << w << "f, " << h << "f))) {";
            const auto binding = gButtonScripts.find(id);
            if (binding != gButtonScripts.end()) {
                const auto script = gScripts.find(binding->second);
                if (script != gScripts.end() && !script->second.functionName.empty())
                    file << " " << script->second.functionName << "();";
            }
            file << " }\n";
        } else {
            const int red = static_cast<int>(std::clamp(object->fillColor.r, 0.0f, 1.0f) * 255.0f);
            const int green = static_cast<int>(std::clamp(object->fillColor.g, 0.0f, 1.0f) * 255.0f);
            const int blue = static_cast<int>(std::clamp(object->fillColor.b, 0.0f, 1.0f) * 255.0f);
            const int alpha = static_cast<int>(std::clamp(object->fillColor.a * object->opacity, 0.0f, 1.0f) * 255.0f);
            const float rounding = object->shape == ShapeType::RoundedRectangle ? object->cornerRadius : 0.0f;
            file << "    { ImVec2 p = ImGui::GetCursorScreenPos(); ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + "
                 << w << "f, p.y + " << h << "f), IM_COL32(" << red << "," << green << "," << blue << "," << alpha
                 << "), " << rounding << "f); ImGui::Dummy(ImVec2(" << w << "f, " << h << "f)); }\n";
        }
    }
    file << "    ImGui::End();\n}\n";
    std::ostringstream projectData;
    if (!WriteProjectData(projectData, registry, canvas)) return false;
    file << "\n/* NEXUS_PROJECT_HEX_BEGIN\n" << NexusHexEncode(projectData.str()) << "\nNEXUS_PROJECT_HEX_END */\n";
    return static_cast<bool>(file);
}
static bool ImportCppScript(ObjectRegistry& registry, Canvas& canvas, const char* path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) return false;
    std::ostringstream contents;
    contents << input.rdbuf();
    if (!input.good() && !input.eof()) return false;

    ObjectId id = registry.create("C++ Script", ObjectType::Custom);
    UIObject* object = registry.find(id);
    if (!object) return false;
    object->visible = false;
    object->transform.size = {0.0f, 0.0f};

    ScriptAsset asset;
    asset.path = path;
    asset.source = contents.str();
    const auto key = static_cast<unsigned long long>(id.value());
    gScripts[key] = std::move(asset);
    canvas.selection().select(id);
    gEditingScript = 0;
    return true;
}

static bool ImportFile(ObjectRegistry& registry, Canvas& canvas) {
    char path[MAX_PATH]{};
    OPENFILENAMEA dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.lpstrFilter = "C++ source (*.cpp)\0*.cpp\0All files (*.*)\0*.*\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameA(&dialog)) return false;

    std::string extension(path);
    const auto dot = extension.find_last_of('.');
    if (dot == std::string::npos) return false;
    extension = extension.substr(dot);
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    if (extension == ".cpp") return ImportCppScript(registry, canvas, path);
    return false;
}

static bool ImportIniSettings() {
    char path[MAX_PATH]{};
    OPENFILENAMEA dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.lpstrFilter = "INI settings (*.ini)\0*.ini\0All files (*.*)\0*.*\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameA(&dialog)) return false;

    // Dear ImGui INI files store workspace window positions, sizes and docking state.
    ImGui::LoadIniSettingsFromDisk(path);
    return true;
}


struct NexusAIWindowLayout { float x=0.0f,y=0.0f,w=960.0f,h=640.0f; bool hasPosition=false,hasSize=false; };

static std::string NexusAITrim(const std::string& value) {
    const auto first=value.find_first_not_of(" \t\r\n");
    if(first==std::string::npos)return {};
    const auto last=value.find_last_not_of(" \t\r\n");
    return value.substr(first,last-first+1);
}
static bool NexusAIReadIni(const char* path,std::map<std::string,NexusAIWindowLayout>& out) {
    std::ifstream in(path);
    if(!in)return false;
    std::string line,name;
    NexusAIWindowLayout layout;
    bool active=false;
    auto save=[&](){if(active&&!name.empty())out[name]=layout;};
    while(std::getline(in,line)){
        line=NexusAITrim(line);
        if(line.rfind("[Window][",0)==0&&line.size()>10&&line.back()==']'){
            save(); name=line.substr(9,line.size()-10); layout={}; active=true; continue;
        }
        if(!active)continue;
        float a=0,b=0;
        if(std::sscanf(line.c_str(),"Pos=%f,%f",&a,&b)==2){layout.x=a;layout.y=b;layout.hasPosition=true;}
        else if(std::sscanf(line.c_str(),"Size=%f,%f",&a,&b)==2){layout.w=std::max(80.0f,a);layout.h=std::max(60.0f,b);layout.hasSize=true;}
    }
    save(); return true;
}
static std::string NexusAIStringArg(const std::string& args) {
    const auto q=args.find('"'); if(q==std::string::npos)return {};
    std::string out; bool escape=false;
    for(std::size_t i=q+1;i<args.size();++i){
        const char c=args[i];
        if(escape){out+=c;escape=false;}
        else if(c=='\\')escape=true;
        else if(c=='"')break;
        else out+=c;
    }
    const auto hidden=out.find("##");if(hidden!=std::string::npos)out.erase(hidden);
    return NexusAITrim(out);
}
static bool NexusAIFloat(const std::string& text,std::size_t from,float& value,std::size_t& end) {
    std::size_t i=from;
    while(i<text.size()&&std::isspace(static_cast<unsigned char>(text[i])))++i;
    const std::size_t begin=i;
    if(i<text.size()&&(text[i]=='+'||text[i]=='-'))++i;
    bool digit=false;
    while(i<text.size()&&(std::isdigit(static_cast<unsigned char>(text[i]))||text[i]=='.')){digit|=std::isdigit(static_cast<unsigned char>(text[i]))!=0;++i;}
    if(!digit)return false;
    if(i<text.size()&&(text[i]=='e'||text[i]=='E')){
        ++i;if(i<text.size()&&(text[i]=='+'||text[i]=='-'))++i;
        while(i<text.size()&&std::isdigit(static_cast<unsigned char>(text[i])))++i;
    }
    try{value=std::stof(text.substr(begin,i-begin));}catch(...){return false;}
    end=i;return std::isfinite(value);
}
static bool NexusAIFindVec2(const std::string& args,float& x,float& y) {
    const auto p=args.find("ImVec2");if(p==std::string::npos)return false;
    const auto open=args.find('(',p);if(open==std::string::npos)return false;
    std::size_t e=0;
    if(!NexusAIFloat(args,open+1,x,e))return false;
    const auto comma=args.find(',',e);if(comma==std::string::npos)return false;
    return NexusAIFloat(args,comma+1,y,e);}
static bool NexusAIParseColor(const std::string& args,Color& color,std::size_t* outCloseParen=nullptr) {
    const auto p=args.find("IM_COL32");if(p==std::string::npos)return false;
    const auto open=args.find('(',p),close=args.find(')',open);if(open==std::string::npos||close==std::string::npos)return false;
    if(outCloseParen)*outCloseParen=close;
    int c[4]={0,0,0,255};std::string values=args.substr(open+1,close-open-1);std::replace(values.begin(),values.end(),',',' ');
    std::istringstream stream(values);for(int i=0;i<4;++i)if(!(stream>>c[i]))return false;
    for(int i=0;i<4;++i)c[i]=std::clamp(c[i],0,255);
    color={c[0]/255.0f,c[1]/255.0f,c[2]/255.0f,c[3]/255.0f};return true;
}
struct NexusAIWidget {
    std::string name;
    ObjectType type=ObjectType::Shape;
    ShapeType shape=ShapeType::Rectangle;
    float x=0,y=0,w=120,h=32,radius=0;
    Color fill{0.13f,0.15f,0.20f,1};
    std::string text;
    std::size_t order=0;
    bool explicitPosition=false;
    unsigned long long sourceId=0;
    std::string scriptFunction;
};
static bool NexusAIRecreate(ObjectRegistry& registry,Canvas& canvas,const char* cpp,const char* ini,std::string& report) {
    std::ifstream input(cpp,std::ios::binary);
    if(!input){report="Cannot open C++ source.";return false;}
    std::ostringstream buffer;buffer<<input.rdbuf();const std::string source=buffer.str();
    if(source.empty()){report="C++ source is empty.";return false;}
    const std::string metadataBegin="/* NEXUS_PROJECT_HEX_BEGIN";
    const std::string metadataEnd="NEXUS_PROJECT_HEX_END */";
    const auto metadataAt=source.find(metadataBegin);
    if(metadataAt!=std::string::npos) {
        const auto dataStart=source.find('\n',metadataAt);
        const auto dataEnd=source.find(metadataEnd,dataStart==std::string::npos?metadataAt:dataStart+1);
        if(dataStart==std::string::npos||dataEnd==std::string::npos){report="Project metadata block is damaged.";return false;}
        std::string hex,project;
        for(char c:source.substr(dataStart+1,dataEnd-dataStart-1))
            if(!std::isspace(static_cast<unsigned char>(c))) hex.push_back(c);
        if(!NexusHexDecode(hex,project)){report="Project metadata encoding is invalid.";return false;}
        std::istringstream projectStream(project);
        if(!LoadProjectData(projectStream,registry,canvas)){report="Project metadata could not be loaded.";return false;}
        report="Nexus AI restored the complete embedded project: objects, IDs, materials, transforms, text, Display settings, scripts, connections and Canvas view.";
        return true;
    }

    std::string windowName="Imported Interface";
    const auto beginAt=source.find("ImGui::Begin");
    if(beginAt!=std::string::npos){
        const auto open=source.find('(',beginAt),quote=source.find('"',open);
        if(open!=std::string::npos&&quote!=std::string::npos){
            const auto close=source.find('"',quote+1);
            if(close!=std::string::npos)windowName=source.substr(quote+1,close-quote-1);
        }
    }

    // INI is only consulted for an exact match to the source window title.
    NexusAIWindowLayout windowLayout;
    bool iniMatched=false;
    if(ini&&*ini){
        std::map<std::string,NexusAIWindowLayout> layouts;
        if(NexusAIReadIni(ini,layouts)){
            const auto found=layouts.find(windowName);
            if(found!=layouts.end()){windowLayout=found->second;iniMatched=true;}
        }
    }

    std::vector<NexusAIWidget> widgets;
    std::vector<std::string> userIncludes;
    {
        const std::regex includeExpr(R"inc(#\s*include\s*"([^"]+)")inc");
        for(std::sregex_iterator it(source.begin(),source.end(),includeExpr),last;it!=last;++it)
            userIncludes.push_back((*it)[1].str());
    }
    std::vector<std::pair<unsigned long long,unsigned long long>> sourceConnections;
    {
        const std::regex edgeExpr(R"(\{\s*(\d+)\s*ull?\s*,\s*(\d+)\s*ull?\s*\})");
        const auto table=source.find("kUIConnections");
        if(table!=std::string::npos){const auto end=source.find("}};",table);const auto body=source.substr(table,end==std::string::npos?std::string::npos:end-table);
            for(std::sregex_iterator it(body.begin(),body.end(),edgeExpr),last;it!=last;++it)
                sourceConnections.emplace_back(std::stoull((*it)[1].str()),std::stoull((*it)[2].str()));
        }
    }
    float cursorX=0,cursorY=0;
    bool cursorKnown=false;
    float flowX=18.0f,flowY=48.0f,rowHeight=0.0f;
    const std::pair<const char*,ObjectType> widgetCalls[]={
        {"Button",ObjectType::Button},{"SmallButton",ObjectType::Button},{"ArrowButton",ObjectType::Button},
        {"Checkbox",ObjectType::Button},{"RadioButton",ObjectType::Button},{"Selectable",ObjectType::Button},
        {"InputText",ObjectType::Shape},{"InputTextWithHint",ObjectType::Shape},{"InputTextMultiline",ObjectType::Shape},
        {"SliderFloat",ObjectType::Shape},{"SliderInt",ObjectType::Shape},{"SliderAngle",ObjectType::Shape},
        {"DragFloat",ObjectType::Shape},{"DragInt",ObjectType::Shape},{"Combo",ObjectType::Shape},
        {"ProgressBar",ObjectType::Shape},{"ColorEdit3",ObjectType::Shape},{"ColorEdit4",ObjectType::Shape},
        {"Dummy",ObjectType::Shape},{"AddRectFilled",ObjectType::Shape}
    };

    // Scan calls in source order, respecting balanced parentheses and quoted strings.
    for(std::size_t pos=0;pos<source.size();){
        if(source.compare(pos,2,"//")==0){const auto e=source.find('\n',pos);pos=e==std::string::npos?source.size():e+1;continue;}
        if(source.compare(pos,2,"/*")==0){const auto e=source.find("*/",pos+2);pos=e==std::string::npos?source.size():e+2;continue;}
        if(source[pos]=='"'||source[pos]=='\''){
            const char quote=source[pos++];bool esc=false;
            while(pos<source.size()){const char c=source[pos++];if(esc)esc=false;else if(c=='\\')esc=true;else if(c==quote)break;}
            continue;
        }
        if(!std::isalpha(static_cast<unsigned char>(source[pos]))&&source[pos]!='_'){++pos;continue;}
        const std::size_t tokenStart=pos++;
        while(pos<source.size()&&(std::isalnum(static_cast<unsigned char>(source[pos]))||source[pos]=='_'))++pos;
        const std::string token=source.substr(tokenStart,pos-tokenStart);
        std::size_t open=pos;while(open<source.size()&&std::isspace(static_cast<unsigned char>(source[open])))++open;
        if(open>=source.size()||source[open]!='(')continue;
        const bool qualified=(tokenStart>=7&&source.substr(tokenStart-7,7)=="ImGui::");
        if(!qualified&&token!="AddRectFilled")continue;
        std::size_t close=open+1;int depth=1;char quote=0;bool esc=false;
        for(;close<source.size()&&depth>0;++close){
            const char c=source[close];
            if(quote){if(esc)esc=false;else if(c=='\\')esc=true;else if(c==quote)quote=0;continue;}
            if(c=='"'||c=='\''){quote=c;continue;}
            if(c=='(')++depth;else if(c==')')--depth;
        }
        if(depth!=0)break;
        const std::string args=source.substr(open+1,close-open-2);
        if(token=="Text"||token=="TextUnformatted"||token=="TextWrapped"||token=="TextDisabled"||token=="LabelText"){
            NexusAIWidget w; w.type=ObjectType::Text; w.shape=ShapeType::RoundedRectangle; w.radius=5.0f; w.name="Text";
            w.text=NexusAIStringArg(args); if(args.find('"')==std::string::npos)w.text=token;
            w.w=std::max(80.0f,static_cast<float>(w.text.size())*8.0f);w.h=24.0f;
            w.explicitPosition=cursorKnown;w.x=cursorKnown?cursorX:flowX;w.y=cursorKnown?cursorY:flowY;
            if(!cursorKnown){if(flowX+w.w>900.0f){flowX=18.0f;flowY+=rowHeight+8.0f;rowHeight=0.0f;}w.x=flowX;w.y=flowY;flowX+=w.w+8.0f;rowHeight=std::max(rowHeight,w.h);}
            widgets.push_back(std::move(w));cursorKnown=false;pos=close;continue;
        }
        if(token=="SetCursorPos"){
            float x=0,y=0;if(NexusAIFindVec2(args,x,y)){cursorX=x;cursorY=y;cursorKnown=true;}
            pos=close;continue;
        }
        if(token=="SetNextWindowSize"||token=="SetNextWindowPos"){pos=close;continue;}
        ObjectType type=ObjectType::Shape;bool supported=false;
        for(const auto& call:widgetCalls)if(token==call.first){type=call.second;supported=true;break;}
        if(!supported){pos=close;continue;}
        // Dummy immediately after AddRectFilled only advances layout; don't duplicate the panel.
        if(token=="Dummy"&&!widgets.empty()&&widgets.back().order+1<tokenStart&&source.substr(widgets.back().order,tokenStart-widgets.back().order).find("AddRectFilled")!=std::string::npos){pos=close;continue;}

        NexusAIWidget w;w.type=type;w.order=tokenStart;
        w.name=NexusAIStringArg(args);if(w.name.empty())w.name=token;
        w.explicitPosition=cursorKnown;
        w.x=cursorKnown?cursorX:flowX;
        w.y=cursorKnown?cursorY:flowY;
        w.w=type==ObjectType::Button?120.0f:220.0f;w.h=type==ObjectType::Button?34.0f:32.0f;
        if(token=="ProgressBar"){w.w=260;w.h=14;}
        if(token=="InputTextMultiline"){w.w=260;w.h=90;}
        float sw=0,sh=0;if(NexusAIFindVec2(args,sw,sh)){if(sw>0)w.w=sw;if(sh>0)w.h=sh;}
        if(token=="AddRectFilled"){
            w.name="Panel";w.shape=ShapeType::RoundedRectangle;w.type=ObjectType::Container;
            float x2=0,y2=0;std::size_t end=0;
            // First ImVec2 is draw-list start; second is end. Its difference is the rectangle size.
            const auto first=args.find("ImVec2");
            const auto second=first==std::string::npos?std::string::npos:args.find("ImVec2",first+6);
            if(second!=std::string::npos){
                float ax=0,ay=0,bx=0,by=0;
                if(NexusAIFindVec2(args.substr(first),ax,ay)&&NexusAIFindVec2(args.substr(second),bx,by)){
                    w.w=std::max(1.0f,bx-ax);w.h=std::max(1.0f,by-ay);
                }
            }
            // Common draw-list form: ImVec2(p.x + WIDTH, p.y + HEIGHT).
            const std::regex widthExpr(R"(p\.x\s*\+\s*([-+]?[0-9]+(?:\.[0-9]*)?))");
            const std::regex heightExpr(R"(p\.y\s*\+\s*([-+]?[0-9]+(?:\.[0-9]*)?))");
            std::smatch dimension;
            if(std::regex_search(args,dimension,widthExpr))w.w=std::max(1.0f,std::stof(dimension[1].str()));
            if(std::regex_search(args,dimension,heightExpr))w.h=std::max(1.0f,std::stof(dimension[1].str()));
            std::size_t colClose=std::string::npos;
            NexusAIParseColor(args,w.fill,&colClose);
            const auto rounding=colClose==std::string::npos?std::string::npos:args.find(',',colClose+1);
            if(rounding!=std::string::npos){float radius=0;std::size_t e=0;if(NexusAIFloat(args,rounding+1,radius,e))w.radius=std::max(0.0f,radius);}
            if(w.radius>0.0f)w.shape=ShapeType::RoundedRectangle;
        } else if(token=="Dummy") {w.name="Spacer";w.fill={0,0,0,0};}
        if(!cursorKnown){
            if(flowX+w.w>900.0f){flowX=18.0f;flowY+=rowHeight+8.0f;rowHeight=0.0f;}
            w.x=flowX;w.y=flowY;flowX+=w.w+8.0f;rowHeight=std::max(rowHeight,w.h);
        }
        if(type==ObjectType::Button){
            const auto marker=w.name.rfind("##");
            if(marker!=std::string::npos&&marker+2<w.name.size()){
                try{std::size_t used=0;const auto parsed=std::stoull(w.name.substr(marker+2),&used);if(used==w.name.size()-marker-2){w.sourceId=parsed;w.name.resize(marker);}}catch(...){}
            }
            std::size_t block=close;while(block<source.size()&&std::isspace(static_cast<unsigned char>(source[block])))++block;
            if(block<source.size()&&source[block]=='{'){
                std::size_t end=block+1;int braces=1;char q=0;bool escaped=false;
                for(;end<source.size()&&braces>0;++end){const char c=source[end];if(q){if(escaped)escaped=false;else if(c=='\\')escaped=true;else if(c==q)q=0;continue;}if(c=='"'||c=='\''){q=c;continue;}if(c=='{')++braces;else if(c=='}')--braces;}
                if(braces==0){const std::string body=source.substr(block+1,end-block-2);const std::regex callExpr(R"(\b([A-Za-z_]\w*)\s*\(\s*\)\s*;)");std::smatch call;if(std::regex_search(body,call,callExpr))w.scriptFunction=call[1].str();pos=end;}
            }
        }
        widgets.push_back(std::move(w));
        cursorKnown=false;
        if(pos<close)pos=close;
    }

    if(widgets.empty()){report="No supported ImGui drawing or widget calls found. No objects were created.";return false;}

    float maxRight=0,maxBottom=0;
    for(const auto& w:widgets){maxRight=std::max(maxRight,w.x+w.w);maxBottom=std::max(maxBottom,w.y+w.h);}
    if(!windowLayout.hasSize){windowLayout.w=std::max(320.0f,maxRight+48.0f);windowLayout.h=std::max(180.0f,maxBottom+72.0f);}
    if(!windowLayout.hasPosition){windowLayout.x=0;windowLayout.y=0;}

    // Import only actual source widgets. Do not synthesize an extra AI/root object.
    int exact=0;int layer=0;
    std::unordered_map<unsigned long long,ObjectId> importedIds;
    ObjectId firstImported{};
    gConnections.clear();
    for(const auto& w:widgets){
        ObjectId id=registry.create(w.name,w.type);
        if (!firstImported) firstImported = id;
        if(w.sourceId)importedIds[w.sourceId]=id;
        if(UIObject* object=registry.find(id)){
            object->shape=w.shape;
            object->zIndex=layer++;
            if(w.type==ObjectType::Text)object->text=w.text;
            object->cornerRadius=w.radius;
            object->transform.position={windowLayout.x+w.x,windowLayout.y+w.y};
            object->transform.setSize({w.w,w.h});
            object->fillColor=w.fill;
            object->strokeColor={0.30f,0.36f,0.46f,1};object->strokeWidth=w.type==ObjectType::Button?1.0f:0.0f;
            if(!w.scriptFunction.empty()){
                ScriptAsset asset;
                if(!userIncludes.empty())asset.path=userIncludes.front();
                asset.functionName=w.scriptFunction;
                gScripts[static_cast<unsigned long long>(id.value())]=std::move(asset);
                gButtonScripts[static_cast<unsigned long long>(id.value())]=static_cast<unsigned long long>(id.value());
            }
            if(w.explicitPosition)++exact;
        }
    }
    for(const auto& edge:sourceConnections){const auto from=importedIds.find(edge.first),to=importedIds.find(edge.second);if(from!=importedIds.end()&&to!=importedIds.end())gConnections.push_back({from->second,to->second});}
    canvas.selection().clear();
    if (firstImported) canvas.selection().select(firstImported);
    std::ostringstream message;
    message<<"Recreated '"<<windowName<<"': "<<widgets.size()<<" source elements. ";
    message<<"Exact cursor positions: "<<exact<<"/"<<widgets.size()<<". ";
    message<<(iniMatched?"Matching INI window geometry applied.":"INI ignored for UI geometry (no exact window-title match or no INI).");
    message<<" Unsupported dynamic layout, custom widgets and runtime logic are reported as limitations, not fabricated.";
    report=message.str();return true;
}


static bool WriteProjectData(std::ostream& out, const ObjectRegistry& registry, const Canvas& canvas) {
    out<<"NEXUS_UI 7\n"<<registry.size()<<"\n";
    for(const UIObject* o:registry.objects()) if(o)
        out<<o->id.value()<<' '<<static_cast<int>(o->type)<<' '<<static_cast<int>(o->shape)<<' '<<o->materialId<<' '
           <<std::quoted(o->name)<<' '<<o->transform.position.x<<' '<<o->transform.position.y<<' '
           <<o->transform.size.x<<' '<<o->transform.size.y<<' '<<o->transform.scale.x<<' '<<o->transform.scale.y<<' '<<o->transform.rotation<<' '<<o->cornerRadius<<' '
           <<o->fillColor.r<<' '<<o->fillColor.g<<' '<<o->fillColor.b<<' '<<o->fillColor.a<<' '
           <<o->strokeColor.r<<' '<<o->strokeColor.g<<' '<<o->strokeColor.b<<' '<<o->strokeColor.a<<' '<<o->strokeWidth<<' '
           <<o->opacity<<' '<<o->zIndex<<' '<<o->visible<<' '<<o->locked<<' '<<o->enabled<<' '<<std::quoted(o->text)<<' '<<o->textColor.r<<' '<<o->textColor.g<<' '<<o->textColor.b<<' '<<o->textColor.a<<' '<<o->textSize<<' '<<o->textCentered<<' '<<std::quoted(o->videoPath)<<' '<<o->videoMuted<<' '<<o->displayScriptMode<<' '<<std::quoted(o->displayScript)<<' '<<std::quoted(o->displayOutput)<<"\n";
    out<<gTextScripts.size()<<"\n"; for(const auto& e:gTextScripts)out<<e.first<<' '<<std::quoted(e.second)<<"\n";    out<<gScripts.size()<<"\n"; for(const auto& e:gScripts)out<<e.first<<' '<<std::quoted(e.second.path)<<' '<<std::quoted(e.second.functionName)<<' '<<std::quoted(e.second.source)<<"\n";
    out<<gButtonScripts.size()<<"\n"; for(const auto& e:gButtonScripts)out<<e.first<<' '<<e.second<<"\n";
    out<<gConnections.size()<<"\n"; for(const auto& e:gConnections)out<<e.from.value()<<' '<<e.to.value()<<"\n";
    const Vec2 canvasPan=canvas.input().pan();
    RECT client{}; GetClientRect(gWindow,&client);
    out<<canvasPan.x<<' '<<canvasPan.y<<' '<<canvas.input().zoom()<<' '<<(client.right-client.left)<<' '<<(client.bottom-client.top)<<"\n";
    return static_cast<bool>(out);
}
static bool SaveProjectFile(const ObjectRegistry& registry, const Canvas& canvas, const char* path) {
    std::ofstream out(path,std::ios::binary); if(!out)return false;
    return WriteProjectData(out,registry,canvas);
}
static bool LoadProjectData(std::istream& in, ObjectRegistry& registry, Canvas& canvas) {
    std::string magic; int version=0; in>>magic>>version;
    if(!in||magic!="NEXUS_UI"||(version!=4&&version!=5&&version!=6&&version!=7))return false;
    ObjectRegistry loaded; std::size_t count=0; in>>count;
    if(count>100000)return false;
    for(std::size_t i=0;i<count&&in;++i){
        UIObject o; unsigned long long id=0; int type=0,shape=0;
        in>>id>>type>>shape;
        if(in&&version>=7) in>>o.materialId;
        in>>std::quoted(o.name)>>o.transform.position.x>>o.transform.position.y
          >>o.transform.size.x>>o.transform.size.y>>o.transform.scale.x>>o.transform.scale.y>>o.transform.rotation>>o.cornerRadius>>o.fillColor.r>>o.fillColor.g
          >>o.fillColor.b>>o.fillColor.a>>o.strokeColor.r>>o.strokeColor.g>>o.strokeColor.b>>o.strokeColor.a>>o.strokeWidth
          >>o.opacity>>o.zIndex>>o.visible>>o.locked>>o.enabled>>std::quoted(o.text)>>o.textColor.r>>o.textColor.g>>o.textColor.b>>o.textColor.a>>o.textSize>>o.textCentered>>std::quoted(o.videoPath)>>o.videoMuted;
        if (in && version >= 5) in >> o.displayScriptMode >> std::quoted(o.displayScript) >> std::quoted(o.displayOutput);
        if(!in||type<0||type>static_cast<int>(ObjectType::Display)||shape<0||shape>static_cast<int>(ShapeType::Polygon))return false;
        o.id=ObjectId{id};o.type=static_cast<ObjectType>(type);o.shape=static_cast<ShapeType>(shape);
        o.transform.setSize(o.transform.size); loaded.insert(std::move(o));
    }
    std::unordered_map<unsigned long long,std::string> textScripts; in>>count;
    for(std::size_t i=0;i<count&&in;++i){unsigned long long id;std::string s;in>>id>>std::quoted(s);textScripts[id]=std::move(s);}
    std::unordered_map<unsigned long long,ScriptAsset> scripts;in>>count;
    for(std::size_t i=0;i<count&&in;++i){unsigned long long id;ScriptAsset s;in>>id>>std::quoted(s.path)>>std::quoted(s.functionName)>>std::quoted(s.source);scripts[id]=std::move(s);}
    std::unordered_map<unsigned long long,unsigned long long> bindings;in>>count;
    for(std::size_t i=0;i<count&&in;++i){unsigned long long a,b;in>>a>>b;bindings[a]=b;}
    std::vector<UIConnection> links;in>>count;
    for(std::size_t i=0;i<count&&in;++i){unsigned long long a,b;in>>a>>b;links.push_back({ObjectId{a},ObjectId{b}});}
    Vec2 savedCanvasPan{}; float savedCanvasZoom=1.0f; int savedClientWidth=0,savedClientHeight=0;
    if(version>=6) in>>savedCanvasPan.x>>savedCanvasPan.y>>savedCanvasZoom>>savedClientWidth>>savedClientHeight;
    if(!in)return false;
    registry.clear(); for(UIObject* o:loaded.objects())registry.insert(*o);
    gTextScripts=std::move(textScripts);gScripts=std::move(scripts);gButtonScripts=std::move(bindings);
    gConnections=std::move(links);gTextOutputs.clear();gVideoDisplays.clear();gLoadedDisplayScript=0;canvas.selection().clear();
    if(version>=6){
        canvas.input().setView(savedCanvasPan,std::clamp(savedCanvasZoom,0.05f,32.0f));
        if(savedClientWidth>0&&savedClientHeight>0){
            RECT windowRect{0,0,savedClientWidth,savedClientHeight};
            const DWORD style=static_cast<DWORD>(GetWindowLongPtr(gWindow,GWL_STYLE));
            const DWORD exStyle=static_cast<DWORD>(GetWindowLongPtr(gWindow,GWL_EXSTYLE));
            AdjustWindowRectEx(&windowRect,style,FALSE,exStyle);
            SetWindowPos(gWindow,nullptr,0,0,windowRect.right-windowRect.left,windowRect.bottom-windowRect.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        }
    }
    return true;
}
static bool LoadProjectFile(ObjectRegistry& registry, Canvas& canvas, const char* path) {
    std::ifstream in(path,std::ios::binary); if(!in)return false;
    return LoadProjectData(in,registry,canvas);
}

static void DrawUIBuilder(ObjectRegistry& registry, Canvas& canvas) {
    ImGui::Begin("UI Builder / C++ Script");
    ImGui::TextDisabled("C++ is the UI source. INI is optional and only applies to an exact matching window title.");
    static char aiCppPath[MAX_PATH]{}, aiIniPath[MAX_PATH]{};
    auto choose=[](char* path,const char* filter,const char* title){OPENFILENAMEA d{};d.lStructSize=sizeof(d);d.lpstrFilter=filter;d.lpstrFile=path;d.nMaxFile=MAX_PATH;d.lpstrTitle=title;d.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;return GetOpenFileNameA(&d)!=FALSE;};
    if(ImGui::Button("Select .cpp source")&&choose(aiCppPath,"C++ source (*.cpp)\0*.cpp\0All files (*.*)\0*.*\0","Select C++ source"))gBuilderStatus="C++ source selected.";
    ImGui::SameLine();ImGui::TextUnformatted(aiCppPath[0]?aiCppPath:"No C++ source selected");
    if(ImGui::Button("Select .ini layout")&&choose(aiIniPath,"ImGui INI (*.ini)\0*.ini\0All files (*.*)\0*.*\0","Select INI layout"))gBuilderStatus="INI layout selected.";
    ImGui::SameLine();ImGui::TextUnformatted(aiIniPath[0]?aiIniPath:"No INI selected");
    if(ImGui::Button("Nexus AI: Recreate interface",ImVec2(230,0))){if(!aiCppPath[0])gBuilderStatus="Select a .cpp source file first. INI is optional.";else NexusAIRecreate(registry,canvas,aiCppPath,aiIniPath,gBuilderStatus);}
    ImGui::SameLine();ImGui::Text("Objects: %zu   Connections: %zu", registry.size(), gConnections.size());
    if (ImGui::Button("Import C++ Script", ImVec2(160,0)))
        gBuilderStatus = ImportFile(registry, canvas) ? "File imported." : "Import cancelled or failed.";
    ImGui::SameLine();
    if (ImGui::Button("Export UI to .cpp", ImVec2(160,0)))
        gBuilderStatus = SaveGeneratedUIScript(registry,canvas,gConnections) ? "C++ UI script saved." : "Save cancelled or failed.";
    ImGui::SameLine();
    if(ImGui::Button("Save project")){
        char path[MAX_PATH]="NexusProject.nui";OPENFILENAMEA d{};d.lStructSize=sizeof(d);
        d.lpstrFilter="Nexus UI project (*.nui)\0*.nui\0All files (*.*)\0*.*\0";d.lpstrFile=path;d.nMaxFile=MAX_PATH;d.lpstrDefExt="nui";d.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST;
        if(GetSaveFileNameA(&d))gBuilderStatus=SaveProjectFile(registry,canvas,path)?"Project saved.":"Project save failed.";
    }
    ImGui::SameLine();
    if(ImGui::Button("Load project")){
        char path[MAX_PATH]{};OPENFILENAMEA d{};d.lStructSize=sizeof(d);
        d.lpstrFilter="Nexus UI project (*.nui)\0*.nui\0All files (*.*)\0*.*\0";d.lpstrFile=path;d.nMaxFile=MAX_PATH;d.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;
        if(GetOpenFileNameA(&d))gBuilderStatus=LoadProjectFile(registry,canvas,path)?"Project loaded.":"Project load failed or file is invalid.";
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear connections")) { gConnections.clear(); gConnectSource={}; gConnectMode=false; }
    if (!gBuilderStatus.empty()) ImGui::TextWrapped("%s",gBuilderStatus.c_str());
    ImGui::End();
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
    if (object->type == ObjectType::Display) {
        const auto key = static_cast<unsigned long long>(object->id.value());
        ImGui::Separator();
        ImGui::Text("Display");
        int mode = object->displayScriptMode ? 0 : 1;
        const char* modes[] = {"Script output", "Video file"};
        if (ImGui::Combo("Display mode", &mode, modes, IM_ARRAYSIZE(modes))) {
            object->displayScriptMode = (mode == 0);
            gVideoDisplays.erase(key);
        }

        if (object->displayScriptMode) {
            if (gLoadedDisplayScript != key) {
                std::snprintf(gDisplayScriptBuffer, sizeof(gDisplayScriptBuffer), "%s", object->displayScript.c_str());
                gLoadedDisplayScript = key;
            }
            ImGui::TextDisabled("Commands: print(\"text\"), clear(), now_playing()");
            if (ImGui::InputTextMultiline("Output script", gDisplayScriptBuffer, sizeof(gDisplayScriptBuffer), ImVec2(-1, 130), ImGuiInputTextFlags_AllowTabInput))
                object->displayScript = gDisplayScriptBuffer;
            if (ImGui::Button("Run display script")) {
                object->displayScript = gDisplayScriptBuffer;
                std::istringstream lines(object->displayScript);
                std::string line, output;
                auto argument = [](const std::string& value) {
                    std::string result;
                    const auto quote = value.find('"');
                    if (quote == std::string::npos) return result;
                    bool escaped = false;
                    for (std::size_t i = quote + 1; i < value.size(); ++i) {
                        const char c = value[i];
                        if (escaped) { if (c == 'n') result += '\n'; else result += c; escaped = false; }
                        else if (c == '\\') escaped = true;
                        else if (c == '"') break;
                        else result += c;
                    }
                    return result;
                };
                while (std::getline(lines, line)) {
                    const auto first = line.find_first_not_of(" \t\r");
                    if (first == std::string::npos) continue;
                    line = line.substr(first);
                    if (line.rfind("print(", 0) == 0) {
                        if (!output.empty()) output += '\n';
                        output += argument(line);
                    } else if (line == "clear()") {
                        output.clear();
                    } else if (line == "now_playing()") {
                        output = gNowPlayingTitle.empty() ? "Nothing is playing" : gNowPlayingTitle;
                    } else {
                        if (!output.empty()) output += '\n';
                        output += "Unknown command: " + line;
                    }
                }
                object->displayOutput = output;
            }
            ImGui::SameLine();
            if (ImGui::Button("Clear output")) object->displayOutput.clear();
            ImGui::TextDisabled("Preview output:");
            ImGui::TextWrapped("%s", object->displayOutput.c_str());
        } else {
            ImGui::TextDisabled("Video is played silently. Audio is not opened.");
            char videoPath[2048]{};
            std::snprintf(videoPath, sizeof(videoPath), "%s", object->videoPath.c_str());
            if (ImGui::InputText("Video path", videoPath, sizeof(videoPath)))
                object->videoPath = videoPath;
            if (ImGui::Button("Browse video...")) {
                char selectedPath[MAX_PATH]{};
                OPENFILENAMEA dialog{};
                dialog.lStructSize = sizeof(dialog);
                dialog.lpstrFilter = "Video files (*.mp4;*.wmv;*.avi;*.mov;*.mkv)\0*.mp4;*.wmv;*.avi;*.mov;*.mkv\0All files (*.*)\0*.*\0";
                dialog.lpstrFile = selectedPath;
                dialog.nMaxFile = MAX_PATH;
                dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
                if (GetOpenFileNameA(&dialog)) {
                    object->videoPath = selectedPath;
                    gVideoDisplays.erase(key);
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Clear video")) {
                object->videoPath.clear();
                gVideoDisplays.erase(key);
            }
            ImGui::TextWrapped("Path: %s", object->videoPath.empty() ? "(not set)" : object->videoPath.c_str());
        }
    }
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
    if (object->type == ObjectType::Text) {
        const auto key=static_cast<unsigned long long>(object->id.value());
        ImGui::Separator(); ImGui::Text("Text object");
        static unsigned long long loadedText=0;
        static char textBuffer[8192]{};
        static char scriptBuffer[8192]{};
        if(loadedText!=key){
            std::snprintf(textBuffer,sizeof(textBuffer),"%s",object->text.c_str());
            const auto it=gTextScripts.find(key);
            std::snprintf(scriptBuffer,sizeof(scriptBuffer),"%s",it==gTextScripts.end()?"":it->second.c_str());
            loadedText=key;
        }
        if(ImGui::InputTextMultiline("Content",textBuffer,sizeof(textBuffer),ImVec2(-1,82),ImGuiInputTextFlags_AllowTabInput))object->text=textBuffer;
        float textColor[4]={object->textColor.r,object->textColor.g,object->textColor.b,object->textColor.a};
        if(ImGui::ColorEdit4("Text color",textColor))object->textColor={textColor[0],textColor[1],textColor[2],textColor[3]};
        ImGui::DragFloat("Font size", &object->textSize, 0.5f, 6.0f, 160.0f, "%.1f px");
        ImGui::Checkbox("Center text", &object->textCentered);
        ImGui::TextDisabled("Font size uses screen pixels; canvas zoom does not scale it.");
        ImGui::TextDisabled("Script commands: print(\"text\"), set_text(\"text\"), clear()");
        if(ImGui::InputTextMultiline("Script",scriptBuffer,sizeof(scriptBuffer),ImVec2(-1,105),ImGuiInputTextFlags_AllowTabInput))gTextScripts[key]=scriptBuffer;
        if(ImGui::Button("Execute script")){
            std::istringstream lines(gTextScripts[key]); std::string line, output;
            auto arg=[](const std::string& s){std::string v;auto q=s.find('"');if(q==std::string::npos)return v;bool esc=false;
                for(std::size_t i=q+1;i<s.size();++i){char c=s[i];if(esc){if(c=='n')v+='\n';else v+=c;esc=false;}else if(c=='\\')esc=true;else if(c=='"')break;else v+=c;}return v;};
            while(std::getline(lines,line)){const auto p=line.find_first_not_of(" \t");if(p==std::string::npos)continue;line=line.substr(p);
                if(line.rfind("print(",0)==0){if(!output.empty())output+='\n';output+=arg(line);}
                else if(line.rfind("set_text(",0)==0){object->text=arg(line);std::snprintf(textBuffer,sizeof(textBuffer),"%s",object->text.c_str());}
                else if(line=="clear()"){object->text.clear();textBuffer[0]='\0';}
                else {if(!output.empty())output+='\n';output+="Unknown command: "+line;}}
            gTextOutputs[key]=output;
        }
        ImGui::SameLine(); if(ImGui::Button("Clear output"))gTextOutputs.erase(key);
        const auto output=gTextOutputs.find(key);if(output!=gTextOutputs.end()){ImGui::TextDisabled("Output");ImGui::TextWrapped("%s",output->second.c_str());}
    }
    if (object->type == ObjectType::Custom) {
        const auto key = static_cast<unsigned long long>(object->id.value());
        ScriptAsset& script = gScripts[key];
        ImGui::Separator(); ImGui::Text("C++ Script Object");
        char path[512]{}; std::snprintf(path,sizeof(path),"%s",script.path.c_str());
        if(ImGui::InputText("Source path",path,sizeof(path)))script.path=path;
        char fn[128]{}; std::snprintf(fn,sizeof(fn),"%s",script.functionName.c_str());
        if(ImGui::InputText("Function",fn,sizeof(fn)))script.functionName=fn;
        static char source[16384]{};
        if(gEditingScript!=key){std::snprintf(source,sizeof(source),"%s",script.source.c_str());gEditingScript=key;}
        ImGui::TextDisabled("C++ source");
        if(ImGui::InputTextMultiline("##cpp_source",source,sizeof(source),ImVec2(-1,240),ImGuiInputTextFlags_AllowTabInput))script.source=source;
        if(ImGui::Button("Save script as .cpp")){
            char savePath[MAX_PATH]="Script.cpp"; OPENFILENAMEA d{}; d.lStructSize=sizeof(d);
            d.lpstrFilter="C++ source (*.cpp)\0*.cpp\0All files (*.*)\0*.*\0"; d.lpstrFile=savePath; d.nMaxFile=MAX_PATH; d.lpstrDefExt="cpp"; d.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST;
            if(GetSaveFileNameA(&d)){std::ofstream out(savePath,std::ios::binary);if(out){out<<script.source;script.path=savePath;}}
        }
    }
    if (object->type == ObjectType::Button) {
        const auto key=static_cast<unsigned long long>(object->id.value());
        ImGui::Separator(); ImGui::Text("Click action");
        const char* preview="None"; auto current=gButtonScripts.find(key);
        const unsigned long long currentId=current==gButtonScripts.end()?0:current->second;
        if(currentId){for(const UIObject* s:registry.objects())if(s&&static_cast<unsigned long long>(s->id.value())==currentId)preview=s->name.c_str();}
        if(ImGui::BeginCombo("Script object",preview)){
            if(ImGui::Selectable("None",currentId==0))gButtonScripts.erase(key);
            for(const UIObject* s:registry.objects())if(s&&s->type==ObjectType::Custom){const auto sid=static_cast<unsigned long long>(s->id.value());if(ImGui::Selectable(s->name.c_str(),currentId==sid))gButtonScripts[key]=sid;}
            ImGui::EndCombo();
        }
    }
    if(ImGui::CollapsingHeader("Appearance",ImGuiTreeNodeFlags_DefaultOpen)){
        float color[4]={object->fillColor.r,object->fillColor.g,object->fillColor.b,object->fillColor.a};
        if(ImGui::ColorEdit4("Fill",color))object->fillColor={color[0],color[1],color[2],color[3]};
        ImGui::DragFloat("Opacity",&object->opacity,0.01f,0.0f,1.0f);
        if (object->shape == ShapeType::RoundedRectangle) {
            const float maxRadius = std::max(0.0f, std::min(object->bounds().width(), object->bounds().height()) * 0.5f);
            ImGui::DragFloat("Corner radius", &object->cornerRadius, 0.5f, 0.0f, maxRadius, "%.1f");
            object->cornerRadius = std::clamp(object->cornerRadius, 0.0f, maxRadius);
        }
        ImGui::Checkbox("Visible",&object->visible);
        ImGui::Checkbox("Locked",&object->locked);
    }
    ImGui::End();
}

static void DrawButtonScriptEditor() {
    if (gOpenScriptEditor) {
        ImGui::OpenPopup("Button C++ Script");
        gOpenScriptEditor = false;
    }
    bool open = true;
    if (ImGui::BeginPopupModal("Button C++ Script", &open, ImGuiWindowFlags_AlwaysAutoResize)) {
        ScriptAsset& script = gScripts[gEditingScript];
        static unsigned long long loadedKey = 0;
        static char source[32768]{};
        static char path[512]{};
        static char functionName[128]{};
        if (loadedKey != gEditingScript) {
            std::snprintf(source, sizeof(source), "%s", script.source.c_str());
            std::snprintf(path, sizeof(path), "%s", script.path.c_str());
            std::snprintf(functionName, sizeof(functionName), "%s", script.functionName.c_str());
            loadedKey = gEditingScript;
        }
        ImGui::TextDisabled("This code runs when the button is clicked.");
        if (ImGui::InputText("Function", functionName, sizeof(functionName))) script.functionName = functionName;
        if (ImGui::InputText("Source path", path, sizeof(path))) script.path = path;
        if (ImGui::InputTextMultiline("##button_cpp_source", source, sizeof(source), ImVec2(680, 380), ImGuiInputTextFlags_AllowTabInput))
            script.source = source;
        if (ImGui::Button("Save", ImVec2(100, 0))) {
            script.source = source;
            if (!script.path.empty()) { std::ofstream out(script.path, std::ios::binary); if (out) out << script.source; }
        }
        ImGui::SameLine();
        if (ImGui::Button("Save As .cpp", ImVec2(130, 0))) {
            char savePath[MAX_PATH] = "ButtonScript.cpp";
            OPENFILENAMEA dialog{}; dialog.lStructSize = sizeof(dialog);
            dialog.lpstrFilter = "C++ source (*.cpp)\0*.cpp\0All files (*.*)\0*.*\0";
            dialog.lpstrFile = savePath; dialog.nMaxFile = MAX_PATH; dialog.lpstrDefExt = "cpp";
            dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
            if (GetSaveFileNameA(&dialog)) {
                script.source = source; script.path = savePath;
                std::ofstream out(savePath, std::ios::binary); if (out) out << script.source;
                std::snprintf(path, sizeof(path), "%s", savePath);
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Close", ImVec2(100, 0))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (!open) gOpenScriptEditor = false;
}

static void DrawHierarchy(ObjectRegistry& registry,Canvas& canvas){
    ImGui::Begin("Hierarchy");
    if(ImGui::Button("+ Text")){
        ObjectId id=registry.create("Text",ObjectType::Text);
        if(UIObject* o=registry.find(id)){o->text="Text";o->shape=ShapeType::RoundedRectangle;o->cornerRadius=6.0f;o->transform.position={120,120};o->transform.size={180,32};o->fillColor={0.12f,0.14f,0.19f,0.0f};}
        canvas.selection().select(id);
    }
    ImGui::SameLine();
    if(ImGui::Button("+ Display")){
        ObjectId id=registry.create("Video Display",ObjectType::Display);
        if(UIObject* o=registry.find(id)){o->shape=ShapeType::RoundedRectangle;o->cornerRadius=8.0f;o->transform.position={140.0f,140.0f};o->transform.size={320.0f,180.0f};o->fillColor={0.025f,0.03f,0.045f,1.0f};o->strokeColor={0.22f,0.26f,0.34f,1.0f};o->strokeWidth=1.0f;o->videoMuted=true;}
        canvas.selection().select(id);
    }
    ImGui::SameLine();
    if(ImGui::Button("+ Button")){
        ObjectId id=registry.create("Button",ObjectType::Button);
        if(UIObject* o=registry.find(id)){o->shape=ShapeType::RoundedRectangle;o->cornerRadius=10.0f;o->transform.position={100,100};o->transform.size={150,42};o->fillColor={0.20f,0.42f,0.78f,1};}
        canvas.selection().select(id);
    }
    ImGui::SameLine();
    if (ImGui::Button("+ Script")) {
        ObjectId id = registry.create("C++ Script", ObjectType::Custom);
        if (UIObject* script = registry.find(id)) { script->visible = false; script->transform.size = {0,0}; }
        gScripts[static_cast<unsigned long long>(id.value())] = {};
        canvas.selection().select(id);
    }
    ImGui::SameLine();
    if(ImGui::Button("+ Rounded Rect")){
        ObjectId id=registry.create("Rounded Rectangle");
        if(UIObject* o=registry.find(id)){o->shape=ShapeType::RoundedRectangle;o->cornerRadius=18.0f;o->transform.position={90.0f,90.0f};o->transform.size={180.0f,110.0f};}
        canvas.selection().select(id);
    }
    ImGui::SameLine();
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

    auto drawObjectRow = [&](ObjectId id) {
        UIObject* object=registry.find(id);
        if(!object)return;
        ImGui::PushID(static_cast<int>(id.value()&0x7fffffff));
        const bool active=canvas.selection().isSelected(id);
        if(ImGui::Selectable(object->name.c_str(),active))canvas.selection().select(id);
        if(ImGui::BeginPopupContextItem("HierarchyObjectContext")){
            if(ImGui::MenuItem("Select"))canvas.selection().select(id);
            if(object->type==ObjectType::Button&&ImGui::MenuItem("Edit C++ Script"))OpenButtonScriptEditor(id);
            if(gScripts.find(static_cast<unsigned long long>(id.value()))!=gScripts.end()&&ImGui::MenuItem("Edit Script"))OpenButtonScriptEditor(id);
            DrawMaterialMenu(*object);
            if(ImGui::MenuItem("Duplicate")){
                UIObject copy=*object;copy.id={};copy.name+=" Copy";
                copy.transform.position.x+=24.0f;copy.transform.position.y+=24.0f;
                const ObjectId duplicate=registry.insert(std::move(copy));
                const auto script=gScripts.find(static_cast<unsigned long long>(id.value()));
                if(script!=gScripts.end())gScripts[static_cast<unsigned long long>(duplicate.value())]=script->second;
                canvas.selection().select(duplicate);
            }
            if(ImGui::MenuItem("Delete")){
                RemoveObjectReferences(id);registry.erase(id);
                if(canvas.selection().isSelected(id))canvas.selection().clear();
            }
            ImGui::EndPopup();
        }
        ImGui::SameLine();
        ImGui::TextDisabled("#%llu",static_cast<unsigned long long>(id.value()));
        ImGui::PopID();
    };

    std::vector<ObjectId> scriptIds,buttonIds,objectIds;
    for(ObjectId id:registry.ids()){
        const UIObject* object=registry.find(id);
        if(!object)continue;
        if(gScripts.find(static_cast<unsigned long long>(id.value()))!=gScripts.end())
            scriptIds.push_back(id);
        else if(object->type==ObjectType::Button)
            buttonIds.push_back(id);
        else
            objectIds.push_back(id);
    }

    const std::string scriptsLabel="Scripts ("+std::to_string(scriptIds.size())+")";
    if(ImGui::CollapsingHeader(scriptsLabel.c_str(),ImGuiTreeNodeFlags_DefaultOpen)){
        if(scriptIds.empty())ImGui::TextDisabled("No scripts");
        for(ObjectId id:scriptIds)drawObjectRow(id);
    }
    const std::string buttonsLabel="Buttons ("+std::to_string(buttonIds.size())+")";
    if(ImGui::CollapsingHeader(buttonsLabel.c_str(),ImGuiTreeNodeFlags_DefaultOpen)){
        if(buttonIds.empty())ImGui::TextDisabled("No buttons");
        for(ObjectId id:buttonIds)drawObjectRow(id);
    }
    const std::string objectsLabel="Objects ("+std::to_string(objectIds.size())+")";
    if(ImGui::CollapsingHeader(objectsLabel.c_str(),ImGuiTreeNodeFlags_DefaultOpen)){
        if(objectIds.empty())ImGui::TextDisabled("No objects");
        for(ObjectId id:objectIds)drawObjectRow(id);
    }

    if(ImGui::Button("Delete selected")&&!canvas.selection().selected().empty()){
        const auto ids=canvas.selection().selected();
        for(ObjectId id:ids){RemoveObjectReferences(id);registry.erase(id);}
        canvas.selection().clear();
    }
    ImGui::End();
}
static void DrawCanvas(ObjectRegistry& registry,Canvas& canvas){
    ImGui::Begin("Canvas");
    ImGui::TextDisabled("Tool:");
    ImGui::SameLine();
    if(ImGui::RadioButton("Select",gGizmo.mode()==GizmoMode::Select))gGizmo.setMode(GizmoMode::Select);
    ImGui::SameLine();
    if(ImGui::RadioButton("Move",gGizmo.mode()==GizmoMode::Move))gGizmo.setMode(GizmoMode::Move);
    ImGui::SameLine();
    if(ImGui::RadioButton("Resize",gGizmo.mode()==GizmoMode::Resize))gGizmo.setMode(GizmoMode::Resize);
    ImGui::SameLine();
    if(ImGui::RadioButton("Rotate",gGizmo.mode()==GizmoMode::Rotate))gGizmo.setMode(GizmoMode::Rotate);
    ImGui::SameLine();
    ImGui::Checkbox("Keep ratio",&gKeepAspect);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(65.0f);
    ImGui::DragFloat("Snap",&gRotationSnapDegrees,0.5f,0.0f,90.0f,"%.1f");
    ImGui::SameLine();
    if(ImGui::SmallButton("Connect")){gConnectMode=!gConnectMode;gConnectSource={};}
    ImGui::SameLine();
    if(ImGui::SmallButton("Reset view"))canvas.input().resetView();
    if(gConnectMode){ImGui::SameLine();ImGui::TextColored(ImVec4(1,0.72f,0.25f,1),gConnectSource?"Select target":"Select source");}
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
    for (const UIObject* object : registry.objects()) {
        if (!object || !object->visible) continue;
        if(object->type==ObjectType::Text){
            const Vec2 at=canvas.input().canvasToScreen(object->transform.position);
            const ImU32 color=IM_COL32(static_cast<int>(std::clamp(object->textColor.r*object->opacity,0.0f,1.0f)*255),static_cast<int>(std::clamp(object->textColor.g*object->opacity,0.0f,1.0f)*255),static_cast<int>(std::clamp(object->textColor.b*object->opacity,0.0f,1.0f)*255),static_cast<int>(std::clamp(object->textColor.a*object->opacity,0.0f,1.0f)*255));
            ImFont* font=ImGui::GetFont();
            const float fontSize=std::clamp(object->textSize,6.0f,160.0f);
            const ImVec2 textExtent=font->CalcTextSizeA(fontSize,FLT_MAX,0.0f,object->text.c_str());
            const Rect textBounds=object->bounds();
            const Vec2 screenMin=canvas.input().canvasToScreen(textBounds.min);
            const Vec2 screenMax=canvas.input().canvasToScreen(textBounds.max);
            const float boxWidth=screenMax.x-screenMin.x,boxHeight=screenMax.y-screenMin.y;
            const float rounding=object->shape==ShapeType::RoundedRectangle?object->cornerRadius*canvas.input().zoom():0.0f;
            const int fillR=static_cast<int>(std::clamp(object->fillColor.r,0.0f,1.0f)*255.0f);
            const int fillG=static_cast<int>(std::clamp(object->fillColor.g,0.0f,1.0f)*255.0f);
            const int fillB=static_cast<int>(std::clamp(object->fillColor.b,0.0f,1.0f)*255.0f);
            const int fillA=static_cast<int>(std::clamp(object->fillColor.a*object->opacity,0.0f,1.0f)*255.0f);
            if(fillA>0)draw->AddRectFilled({screenMin.x,screenMin.y},{screenMax.x,screenMax.y},IM_COL32(fillR,fillG,fillB,fillA),rounding);
            if(object->strokeWidth>0.0f){
                const int sr=static_cast<int>(std::clamp(object->strokeColor.r,0.0f,1.0f)*255.0f);
                const int sg=static_cast<int>(std::clamp(object->strokeColor.g,0.0f,1.0f)*255.0f);
                const int sb=static_cast<int>(std::clamp(object->strokeColor.b,0.0f,1.0f)*255.0f);
                const int sa=static_cast<int>(std::clamp(object->strokeColor.a*object->opacity,0.0f,1.0f)*255.0f);
                draw->AddRect({screenMin.x,screenMin.y},{screenMax.x,screenMax.y},IM_COL32(sr,sg,sb,sa),rounding,0,object->strokeWidth*canvas.input().zoom());
            }
            const float tx=object->textCentered?screenMin.x+(boxWidth-textExtent.x)*0.5f:at.x;
            const float ty=object->textCentered?screenMin.y+(boxHeight-textExtent.y)*0.5f:at.y;
            draw->AddText(font,fontSize,{tx,ty},color,object->text.c_str());
            const auto result=gTextOutputs.find(static_cast<unsigned long long>(object->id.value()));
            if(result!=gTextOutputs.end()&&!result->second.empty())draw->AddText(font,fontSize,{tx,ty+textExtent.y+3},IM_COL32(110,220,160,255),result->second.c_str());
        } else if(object->type==ObjectType::Display){
            const Rect r=object->bounds();
            const Vec2 a=canvas.input().canvasToScreen(r.min),b=canvas.input().canvasToScreen(r.max);
            draw->AddRectFilled({a.x,a.y},{b.x,b.y},IM_COL32(7,9,14,255),object->cornerRadius);
            if (object->displayScriptMode) {
                const std::string& output = object->displayOutput;
                if (output.empty()) {
                    const char* label = "SCRIPT OUTPUT";
                    const ImVec2 labelSize = ImGui::CalcTextSize(label);
                    draw->AddText({(a.x+b.x-labelSize.x)*0.5f,(a.y+b.y-labelSize.y)*0.5f},
                                  IM_COL32(145,160,185,255),label);
                } else {
                    draw->PushClipRect({a.x+6.0f,a.y+6.0f},{b.x-6.0f,b.y-6.0f},true);
                    const bool isNowPlaying = object->displayScript.find("now_playing()") != std::string::npos;
                    if (isNowPlaying) {
                        const unsigned long long id = static_cast<unsigned long long>(object->id.value());
                        const ImVec2 extent = ImGui::CalcTextSize(output.c_str());
                        float& offset = gDisplayMarqueeOffsets[id];
                        offset += 42.0f * ImGui::GetIO().DeltaTime;
                        const float cycle = std::max(1.0f, extent.x + 48.0f);
                        while (offset >= cycle) offset -= cycle;
                        const float startX = a.x + 12.0f - offset;
                        for (float x = startX; x < b.x - 6.0f; x += cycle)
                            draw->AddText({x, a.y + (b.y-a.y-ImGui::GetTextLineHeight())*0.5f},
                                          IM_COL32(235,240,250,255), output.c_str());
                    } else {
                        draw->AddText({a.x+12.0f,a.y+12.0f},IM_COL32(235,240,250,255),output.c_str());
                    }
                    draw->PopClipRect();
                }
            } else {
                const auto video = gVideoDisplays.find(static_cast<unsigned long long>(object->id.value()));
                if (video != gVideoDisplays.end() && video->second.shaderView) {
                    draw->AddImage((ImTextureID)(intptr_t)video->second.shaderView.Get(), {a.x,a.y}, {b.x,b.y});
                } else {
                    const char* label = object->videoPath.empty() ? "VIDEO DISPLAY" : "VIDEO UNAVAILABLE";
                    const ImVec2 labelSize=ImGui::CalcTextSize(label);
                    draw->AddText({(a.x+b.x-labelSize.x)*0.5f,(a.y+b.y-labelSize.y)*0.5f},
                                  IM_COL32(165,180,205,255),label);
                }
            }
            draw->AddRect({a.x,a.y},{b.x,b.y},IM_COL32(76,91,115,255),object->cornerRadius,0,1.5f);
        } else if(object->type==ObjectType::Button){
            const Vec2 center=canvas.input().canvasToScreen(object->bounds().center());
            draw->AddText({center.x-ImGui::CalcTextSize(object->name.c_str()).x*0.5f,center.y-ImGui::GetTextLineHeight()*0.5f},IM_COL32(245,248,255,255),object->name.c_str());
        }
    }
    for(const auto& link:gConnections){
        const UIObject* a=registry.find(link.from);const UIObject* b=registry.find(link.to);
        if(!a||!b)continue;
        const Vec2 p1=canvas.input().canvasToScreen(a->bounds().center());
        const Vec2 p2=canvas.input().canvasToScreen(b->bounds().center());
        draw->AddLine({p1.x,p1.y},{p2.x,p2.y},IM_COL32(90,190,255,235),2.5f);
        const float dx=p2.x-p1.x,dy=p2.y-p1.y,len=std::sqrt(dx*dx+dy*dy);
        if(len>0.01f){const float ux=dx/len,uy=dy/len;draw->AddTriangleFilled({p2.x,p2.y},{p2.x-ux*12-uy*5,p2.y-uy*12+ux*5},{p2.x-ux*12+uy*5,p2.y-uy*12-ux*5},IM_COL32(90,190,255,235));}
    }
    ImGuiIO& io=ImGui::GetIO();
    const ImVec2 mouse=io.MousePos;
    const Vec2 p{mouse.x,mouse.y};
    InputModifiers modifiers=InputModifiers::None;
    if(io.KeyShift)modifiers=modifiers|InputModifiers::Shift;
    if(io.KeyCtrl)modifiers=modifiers|InputModifiers::Control;
    const bool hovered=ImGui::IsItemHovered();
    const auto selected=canvas.selection().selected();
    UIObject* selectedObject=selected.size()==1?registry.find(canvas.selection().primary()):nullptr;
    if(selectedObject && gGizmo.mode()!=GizmoMode::Select)DrawGizmoOverlay(draw,*selectedObject,canvas.input());
    if (selectedObject && selectedObject->shape == ShapeType::RoundedRectangle) {
        const Rect b = selectedObject->bounds();
        const Vec2 handle = canvas.input().canvasToScreen({b.min.x + selectedObject->cornerRadius, b.min.y + selectedObject->cornerRadius});
        draw->AddCircleFilled({handle.x, handle.y}, 6.0f, IM_COL32(255, 190, 65, 255));
        draw->AddCircle({handle.x, handle.y}, 9.0f, IM_COL32(255, 255, 255, 230), 0, 1.5f);
    }
    if(hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)){
        const Vec2 world=canvas.input().screenToCanvas(p);gContextObject={};
        const auto objects=registry.objects();
        for(auto it=objects.rbegin();it!=objects.rend();++it)if(*it&&(*it)->visible&&(*it)->bounds().contains(world)){gContextObject=(*it)->id;break;}
        if(gContextObject)ImGui::OpenPopup("UIObjectContext");
    }
    if(ImGui::BeginPopup("UIObjectContext")){
        UIObject* object=registry.find(gContextObject);
        if(object){
            ImGui::Text("%s",object->name.c_str());ImGui::Separator();
            if(ImGui::MenuItem("Select"))canvas.selection().select(object->id);
            if (object->type == ObjectType::Button && ImGui::MenuItem("Edit C++ Script")) OpenButtonScriptEditor(object->id);
            DrawMaterialMenu(*object);
            if(ImGui::MenuItem("Duplicate")){
                UIObject copy=*object;copy.id={};copy.name+=" Copy";copy.transform.position.x+=24;copy.transform.position.y+=24;
                canvas.selection().select(registry.insert(std::move(copy)));
            }
            if(ImGui::MenuItem("Delete")){RemoveObjectReferences(object->id);registry.erase(object->id);canvas.selection().clear();gContextObject={};}
            ImGui::Separator();
            float size[2]={object->transform.size.x,object->transform.size.y};
            if(ImGui::DragFloat2("Size",size,0.5f,1,100000))object->transform.setSize({std::max(1.0f,size[0]),std::max(1.0f,size[1])});
            float pos[2]={object->transform.position.x,object->transform.position.y};
            if(ImGui::DragFloat2("Position",pos,0.5f))object->transform.position={pos[0],pos[1]};
            ImGui::Checkbox("Visible",&object->visible);ImGui::Checkbox("Locked",&object->locked);
        }
        ImGui::EndPopup();
    }
    if(hovered){
        if(ImGui::IsMouseClicked(ImGuiMouseButton_Left)){
            bool started=false;
            if(gConnectMode){
                const Vec2 world=canvas.input().screenToCanvas(p);ObjectId clicked{};
                const auto objects=registry.objects();
                for(auto it=objects.rbegin();it!=objects.rend();++it)if(*it&&(*it)->visible&&(*it)->bounds().contains(world)){clicked=(*it)->id;break;}
                if(clicked){if(!gConnectSource)gConnectSource=clicked;else if(clicked!=gConnectSource){gConnections.push_back({gConnectSource,clicked});gConnectSource={};gConnectMode=false;}}
                started=true;
            }
            if(!started && selectedObject && selectedObject->shape == ShapeType::RoundedRectangle) {
                const Rect b = selectedObject->bounds();
                const Vec2 hp = canvas.input().canvasToScreen({b.min.x + selectedObject->cornerRadius, b.min.y + selectedObject->cornerRadius});
                const float dx = p.x - hp.x, dy = p.y - hp.y;
                if (dx*dx + dy*dy <= 100.0f) {
                    gRadiusDragging = true;
                    gRadiusObject = selectedObject->id;
                    started = true;
                }
            }
            if(!started && selectedObject && gGizmo.mode()!=GizmoMode::Select){
                const Vec2 world=canvas.input().screenToCanvas(p);
                const HandleSettings hs{9.0f/canvas.input().zoom(),28.0f/canvas.input().zoom(),6.0f/canvas.input().zoom()};
                HandleHit hit{};
                if(gGizmo.mode()==GizmoMode::Move){
                    if(selectedObject->bounds().contains(world))hit={GizmoHandle::Move,selectedObject->bounds().center()};
                }else if(gGizmo.mode()==GizmoMode::Rotate){
                    const Vec2 rp=handlePosition(selectedObject->bounds(),GizmoHandle::Rotate,hs);
                    const float radius=hs.size*0.5f+hs.hitPadding;
                    if((world-rp).lengthSquared()<=radius*radius)hit={GizmoHandle::Rotate,rp};
                }else{
                    hit=hitTestHandles(selectedObject->bounds(),world,hs);
                    if(hit.handle==GizmoHandle::Rotate)hit={};
                }
                if(hit && gGizmo.begin(*selectedObject,hit.handle,world)){
                    started=true;gGizmoObject=selectedObject->id;gGizmoDragging=true;
                }
            }
            if(!started)canvas.pointerDown({p,{},PointerButton::Left,modifiers,0});
        }
        if(ImGui::IsMouseClicked(ImGuiMouseButton_Middle))canvas.pointerDown({p,{},PointerButton::Middle,modifiers,0});
        if(io.MouseWheel!=0.0f)canvas.pointerWheel(p,io.MouseWheel);
    }
    if(ImGui::IsMouseDown(ImGuiMouseButton_Left)||ImGui::IsMouseDown(ImGuiMouseButton_Middle)){
        if (gRadiusDragging) {
            if (UIObject* object = registry.find(gRadiusObject)) {
                const Vec2 world = canvas.input().screenToCanvas(p);
                const Rect b = object->bounds();
                const float maxRadius = std::max(0.0f, std::min(b.width(), b.height()) * 0.5f);
                object->cornerRadius = std::clamp(0.5f * ((world.x - b.min.x) + (world.y - b.min.y)), 0.0f, maxRadius);
            }
        } else if(gGizmoDragging){
            if(UIObject* object=registry.find(gGizmoObject))
                gGizmo.update(*object,canvas.input().screenToCanvas(p),gKeepAspect,gRotationSnapDegrees*0.0174532925f);
        }else canvas.pointerMove({p,{},PointerButton::None,modifiers,0});
    }
    if(ImGui::IsMouseReleased(ImGuiMouseButton_Left)){
        if (gRadiusDragging) { gRadiusDragging = false; gRadiusObject = {}; }
        else if(gGizmoDragging){gGizmo.end();gGizmoDragging=false;gGizmoObject={};}
        else canvas.pointerUp({p,{},PointerButton::Left,modifiers,0});
    }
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
    bool comInitialized = false;
    try {
        winrt::init_apartment(winrt::apartment_type::single_threaded);
        comInitialized = true;
    } catch (const winrt::hresult_error&) {
        comInitialized = false;
    }
    const HRESULT mfStartupResult = MFStartup(MF_VERSION, MFSTARTUP_FULL);

    ObjectRegistry registry;Canvas canvas(registry);
    bool running=true;
    while(running){
        MSG msg;while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessage(&msg);if(msg.message==WM_QUIT)running=false;}
        if(!running)break;
        ImGui_ImplDX11_NewFrame();ImGui_ImplWin32_NewFrame();ImGui::NewFrame();
        UpdateNowPlayingDisplays(registry);
        if (SUCCEEDED(mfStartupResult)) UpdateVideoDisplays(registry);
        ImGui::SetNextWindowPos({0,0},ImGuiCond_Always);ImGui::SetNextWindowSize(io.DisplaySize,ImGuiCond_Always);
        ImGui::Begin("Nexus Workspace",nullptr,ImGuiWindowFlags_MenuBar|ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBringToFrontOnFocus);
        if(ImGui::BeginMenuBar()){
            if(ImGui::BeginMenu("File")){if(ImGui::MenuItem("Import C++ Script...")){gBuilderStatus=ImportFile(registry,canvas)?"File imported.":"Import cancelled or failed."; } if(ImGui::MenuItem("Import .ini...")){gBuilderStatus=ImportIniSettings()?"ImGui settings imported.":"INI import cancelled or failed."; } ImGui::Separator(); if(ImGui::MenuItem("Exit"))PostMessage(gWindow,WM_CLOSE,0,0);ImGui::EndMenu();}
            if(ImGui::BeginMenu("Edit")){if(ImGui::MenuItem("Deselect all"))canvas.selection().clear();ImGui::EndMenu();}
            ImGui::EndMenuBar();
        }
        ImGui::Text("NEXUS OBJECT EDITOR");ImGui::SameLine();ImGui::TextDisabled("  |  Visual UI Builder");
        ImGui::Separator();
        ImGui::BeginChild("WorkspacePanels",ImVec2(0,0),false);
        ImGui::BeginChild("LeftPanel",ImVec2(245,0),true);DrawHierarchy(registry,canvas);ImGui::EndChild();
        DrawButtonScriptEditor();
        ImGui::SameLine();
        ImGui::BeginChild("CenterPanel",ImVec2(0,0),false);DrawCanvas(registry,canvas);ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("RightPanel",ImVec2(285,0),true);DrawInspector(registry,canvas);ImGui::EndChild();
        ImGui::EndChild();
        DrawUIBuilder(registry,canvas);
        ImGui::End();
        ImGui::Render();
        const float clear[4]={0.055f,0.060f,0.070f,1.0f};
        gContext->OMSetRenderTargets(1,&gTarget,nullptr);gContext->ClearRenderTargetView(gTarget,clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());gSwapChain->Present(1,0);
    }
    gVideoDisplays.clear();
    gMediaSessionManager = nullptr;
    if (SUCCEEDED(mfStartupResult)) MFShutdown();
    if (comInitialized) winrt::uninit_apartment();
    ImGui_ImplDX11_Shutdown();ImGui_ImplWin32_Shutdown();ImGui::DestroyContext();
    DestroyDevice();DestroyWindow(gWindow);UnregisterClass(wc.lpszClassName,wc.hInstance);
    return 0;
}