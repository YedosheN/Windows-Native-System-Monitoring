#include "application.h"
#include "core/cpu_monitor.h"
#include "core/memory_monitor.h"
#include "core/disk_monitor.h"
#include "core/network_monitor.h"
#include "process/process_manager.h"
#include "logs/event_log_reader.h"
#include "hardware/hardware_info.h"
#include "ui/dashboard.h"
#include "ui/process_view.h"
#include "../resources/resource.h"

#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>
#include <d3d11.h>
#include <windowsx.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

Application::Application(HINSTANCE hInstance)
    : m_hInstance(hInstance)
    , m_hwnd(nullptr)
    , m_pd3dDevice(nullptr)
    , m_pd3dDeviceContext(nullptr)
    , m_pSwapChain(nullptr)
    , m_mainRenderTargetView(nullptr)
    , m_currentView(0)
    , m_running(true)
    , m_windowVisible(true)
    , m_trayIconActive(false)
    , m_cpuAlertThreshold(80.0f)
    , m_memAlertThreshold(85.0f)
    , m_cpuAlertShown(false)
    , m_memAlertShown(false)
{
    ZeroMemory(&m_nid, sizeof(m_nid));
}

Application::~Application()
{
    Cleanup();
}

int Application::Run()
{
    if (!InitWindow())
        return 1;

    if (!InitD3D())
        return 1;

    if (!InitImGui())
        return 1;
    
    if (!InitTrayIcon())
        return 1;

    // Initialize monitoring modules
    m_cpuMonitor = std::make_unique<CPUMonitor>();
    m_memoryMonitor = std::make_unique<MemoryMonitor>();
    m_diskMonitor = std::make_unique<DiskMonitor>();
    m_networkMonitor = std::make_unique<NetworkMonitor>();
    m_processManager = std::make_unique<ProcessManager>();
    m_eventLogReader = std::make_unique<EventLogReader>();
    m_hardwareInfo = std::make_unique<HardwareInfo>();

    // Start monitoring threads
    m_cpuMonitor->Start();
    m_memoryMonitor->Start();
    m_diskMonitor->Start();
    m_networkMonitor->Start();

    // Main loop
    MSG msg = {};
    while (m_running)
    {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                m_running = false;
        }

        if (!m_running)
            break;

        Update();
        
        if (m_windowVisible)
            Render();
        else
            Sleep(100); // Reduce CPU usage when hidden
    }

    return static_cast<int>(msg.wParam);
}

bool Application::InitWindow()
{
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = m_hInstance;
    wc.hIcon = LoadIcon(m_hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    wc.hIconSm = LoadIcon(m_hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"SystemMonitorClass";

    if (!RegisterClassExW(&wc))
        return false;

    m_hwnd = CreateWindowExW(
        0,
        wc.lpszClassName,
        L"System Monitor",
        WS_POPUP | WS_THICKFRAME | WS_MAXIMIZEBOX | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        1280, 720,
        nullptr, nullptr,
        m_hInstance,
        this
    );

    if (!m_hwnd)
        return false;

    ShowWindow(m_hwnd, SW_SHOWDEFAULT);
    UpdateWindow(m_hwnd);

    return true;
}

bool Application::InitD3D()
{
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = m_hwnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };

    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags,
        featureLevelArray, 2, D3D11_SDK_VERSION, &sd,
        &m_pSwapChain, &m_pd3dDevice, &featureLevel, &m_pd3dDeviceContext
    );

    if (FAILED(hr))
        return false;

    ID3D11Texture2D* pBackBuffer = nullptr;
    m_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    if (pBackBuffer)
    {
        m_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &m_mainRenderTargetView);
        pBackBuffer->Release();
    }

    return true;
}

bool Application::InitImGui()
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Load Font Awesome
    static const ImWchar icons_ranges[] = { 0xf000, 0xf3ff, 0 };
    ImFontConfig icons_config;
    icons_config.MergeMode = true;
    icons_config.PixelSnapH = true;
    icons_config.GlyphMinAdvanceX = 14.0f;
    
    io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 16.0f);
    
    // Modern dark theme with accent colors
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    
    style.WindowRounding = 0.0f;
    style.ChildRounding = 4.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.PopupRounding = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.TabRounding = 4.0f;
    
    style.WindowPadding = ImVec2(10, 10);
    style.FramePadding = ImVec2(8, 4);
    style.ItemSpacing = ImVec2(8, 8);
    style.ItemInnerSpacing = ImVec2(6, 6);
    
    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
    colors[ImGuiCol_Border] = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.28f, 0.28f, 0.28f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
    
    // Accent color (blue)
    colors[ImGuiCol_CheckMark] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.46f, 0.69f, 0.98f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.80f);
    colors[ImGuiCol_TabActive] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);

    ImGui_ImplWin32_Init(m_hwnd);
    ImGui_ImplDX11_Init(m_pd3dDevice, m_pd3dDeviceContext);

    return true;
}

void Application::Cleanup()
{
    // Stop monitoring threads
    if (m_cpuMonitor) m_cpuMonitor->Stop();
    if (m_memoryMonitor) m_memoryMonitor->Stop();
    if (m_diskMonitor) m_diskMonitor->Stop();
    if (m_networkMonitor) m_networkMonitor->Stop();
    
    // Remove tray icon
    RemoveTrayIcon();

    // Cleanup ImGui
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    // Cleanup D3D
    if (m_mainRenderTargetView) { m_mainRenderTargetView->Release(); m_mainRenderTargetView = nullptr; }
    if (m_pSwapChain) { m_pSwapChain->Release(); m_pSwapChain = nullptr; }
    if (m_pd3dDeviceContext) { m_pd3dDeviceContext->Release(); m_pd3dDeviceContext = nullptr; }
    if (m_pd3dDevice) { m_pd3dDevice->Release(); m_pd3dDevice = nullptr; }

    if (m_hwnd)
    {
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }

    UnregisterClassW(L"SystemMonitorClass", m_hInstance);
}

void Application::Update()
{
    // Check for high usage alerts
    CheckAlerts();
}

void Application::Render()
{
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    RenderUI();

    ImGui::Render();

    const float clear_color[4] = { 0.1f, 0.1f, 0.1f, 1.0f };
    m_pd3dDeviceContext->OMSetRenderTargets(1, &m_mainRenderTargetView, nullptr);
    m_pd3dDeviceContext->ClearRenderTargetView(m_mainRenderTargetView, clear_color);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    m_pSwapChain->Present(1, 0);
}

void Application::RenderUI()
{
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);

    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

    ImGui::Begin("MainWindow", nullptr, window_flags);

    // Custom Title Bar
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.12f, 0.12f, 0.12f, 1.0f));
    ImGui::BeginChild("TitleBar", ImVec2(0, 40), false, ImGuiWindowFlags_NoScrollbar);
    
    ImGui::SetCursorPosY(10);
    ImGui::SetCursorPosX(15);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.26f, 0.59f, 0.98f, 1.0f));
    ImGui::Text("SYSTEM MONITOR");
    ImGui::PopStyleColor();
    
    // Window controls
    ImGui::SameLine(ImGui::GetWindowWidth() - 130);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.4f, 0.4f, 0.4f, 1.0f));
    
    if (ImGui::Button("-", ImVec2(40, 25)))
        ShowWindow(m_hwnd, SW_MINIMIZE);
    
    ImGui::SameLine();
    if (ImGui::Button(IsZoomed(m_hwnd) ? "[]" : "[ ]", ImVec2(40, 25)))
    {
        if (IsZoomed(m_hwnd))
            ShowWindow(m_hwnd, SW_RESTORE);
        else
            ShowWindow(m_hwnd, SW_MAXIMIZE);
    }
    
    ImGui::PopStyleColor(3);
    
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.9f, 0.1f, 0.1f, 1.0f));
    if (ImGui::Button("X", ImVec2(40, 25)))
        PostMessage(m_hwnd, WM_CLOSE, 0, 0);
    ImGui::PopStyleColor(3);
    
    ImGui::EndChild();
    ImGui::PopStyleColor();

    // Sidebar with icons
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.14f, 0.14f, 0.14f, 1.0f));
    ImGui::BeginChild("Sidebar", ImVec2(220, 0), true);
    
    ImGui::Dummy(ImVec2(0, 10));
    
    ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.0f, 0.5f));
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.26f, 0.59f, 0.98f, 0.8f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.26f, 0.59f, 0.98f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.26f, 0.59f, 0.98f, 1.0f));
    
    if (ImGui::Selectable("  Dashboard", m_currentView == 0, 0, ImVec2(0, 35))) m_currentView = 0;
    if (ImGui::Selectable("  Processes", m_currentView == 1, 0, ImVec2(0, 35))) m_currentView = 1;
    if (ImGui::Selectable("  Hardware", m_currentView == 2, 0, ImVec2(0, 35))) m_currentView = 2;
    if (ImGui::Selectable("  Event Logs", m_currentView == 3, 0, ImVec2(0, 35))) m_currentView = 3;
    if (ImGui::Selectable("  Performance", m_currentView == 4, 0, ImVec2(0, 35))) m_currentView = 4;
    if (ImGui::Selectable("  Settings", m_currentView == 5, 0, ImVec2(0, 35))) m_currentView = 5;
    
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar();
    
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::SameLine();

    // Main content area
    ImGui::BeginChild("Content");
    
    switch (m_currentView)
    {
    case 0:
        Dashboard::Render(*m_cpuMonitor, *m_memoryMonitor, *m_diskMonitor, *m_networkMonitor);
        break;
    case 1:
        ProcessView::Render(*m_processManager);
        break;
    case 2:
        m_hardwareInfo->RenderUI();
        break;
    case 3:
        m_eventLogReader->RenderUI();
        break;
    case 4:
        ImGui::Text("Performance Analysis - Coming Soon");
        break;
    case 5:
        // Settings
        ImGui::Text("SETTINGS");
        ImGui::Separator();
        ImGui::Spacing();
        
        ImGui::Text("Alert Thresholds");
        ImGui::Spacing();
        
        ImGui::Text("CPU Alert Threshold:");
        ImGui::SliderFloat("##CPUAlert", &m_cpuAlertThreshold, 50.0f, 95.0f, "%.0f%%");
        ImGui::Spacing();
        
        ImGui::Text("Memory Alert Threshold:");
        ImGui::SliderFloat("##MemAlert", &m_memAlertThreshold, 50.0f, 95.0f, "%.0f%%");
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        
        ImGui::Text("Tray Icon");
        ImGui::Text("- Double-click to show/hide window");
        ImGui::Text("- Right-click for menu");
        ImGui::Text("- Close button minimizes to tray");
        ImGui::Spacing();
        
        if (ImGui::Button("Test CPU Alert"))
        {
            ShowNotification(L"Test Alert", L"This is a test CPU alert notification", NIIF_WARNING);
        }
        ImGui::SameLine();
        if (ImGui::Button("Test Memory Alert"))
        {
            ShowNotification(L"Test Alert", L"This is a test memory alert notification", NIIF_WARNING);
        }
        break;
    }

    ImGui::EndChild();

    ImGui::End();
}

LRESULT CALLBACK Application::WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam))
        return true;

    Application* app = nullptr;

    if (msg == WM_CREATE)
    {
        CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
        app = reinterpret_cast<Application*>(pCreate->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    }
    else
    {
        app = reinterpret_cast<Application*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }

    switch (msg)
    {
    case WM_TRAYICON:
        if (lParam == WM_LBUTTONDBLCLK)
        {
            // Double click - show/hide window
            if (app)
            {
                if (app->m_windowVisible)
                    app->HideMainWindow();
                else
                    app->ShowMainWindow();
            }
        }
        else if (lParam == WM_RBUTTONUP)
        {
            // Right click - show menu
            if (app)
                app->ShowTrayMenu();
        }
        return 0;
        
    case WM_COMMAND:
        if (app)
        {
            switch (LOWORD(wParam))
            {
            case ID_TRAY_SHOW:
                app->ShowMainWindow();
                break;
            case ID_TRAY_EXIT:
                PostQuitMessage(0);
                break;
            case ID_TRAY_ABOUT:
                MessageBoxW(hwnd, L"System Monitor v1.0\nReal-time system monitoring tool", 
                    L"About", MB_OK | MB_ICONINFORMATION);
                break;
            }
        }
        return 0;
    
    case WM_NCHITTEST:
    {
        LRESULT hit = DefWindowProc(hwnd, msg, wParam, lParam);
        if (hit == HTCLIENT)
        {
            POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ScreenToClient(hwnd, &pt);
            
            // Title bar drag area (top 35 pixels, excluding buttons)
            RECT rect;
            GetClientRect(hwnd, &rect);
            if (pt.y < 35 && pt.x < rect.right - 120)
                return HTCAPTION;
        }
        return hit;
    }
    
    case WM_SIZE:
        if (app && app->m_pd3dDevice && wParam != SIZE_MINIMIZED)
        {
            if (app->m_mainRenderTargetView)
            {
                app->m_mainRenderTargetView->Release();
                app->m_mainRenderTargetView = nullptr;
            }
            app->m_pSwapChain->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0);
            ID3D11Texture2D* pBackBuffer = nullptr;
            app->m_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
            if (pBackBuffer)
            {
                app->m_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &app->m_mainRenderTargetView);
                pBackBuffer->Release();
            }
        }
        return 0;

    case WM_SYSCOMMAND:
        if (wParam == SC_MINIMIZE)
        {
            if (app)
            {
                app->HideMainWindow();
                return 0;
            }
        }
        break;

    case WM_CLOSE:
        // Don't close, just minimize to tray
        if (app)
        {
            app->HideMainWindow();
            return 0;
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// Tray Icon Implementation
bool Application::InitTrayIcon()
{
    m_nid.cbSize = sizeof(NOTIFYICONDATAW);
    m_nid.hWnd = m_hwnd;
    m_nid.uID = 1;
    m_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    m_nid.uCallbackMessage = WM_TRAYICON;
    m_nid.hIcon = LoadIcon(m_hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    wcscpy_s(m_nid.szTip, L"System Monitor - Running");

    m_trayIconActive = Shell_NotifyIconW(NIM_ADD, &m_nid);
    return m_trayIconActive;
}

void Application::RemoveTrayIcon()
{
    if (m_trayIconActive)
    {
        Shell_NotifyIconW(NIM_DELETE, &m_nid);
        m_trayIconActive = false;
    }
}

void Application::ShowTrayMenu()
{
    POINT pt;
    GetCursorPos(&pt);

    HMENU hMenu = CreatePopupMenu();
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_SHOW, L"Show Window");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_ABOUT, L"About");
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT, L"Exit");

    SetForegroundWindow(m_hwnd);
    TrackPopupMenu(hMenu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, pt.x, pt.y, 0, m_hwnd, nullptr);
    DestroyMenu(hMenu);
}

void Application::ShowNotification(const wchar_t* title, const wchar_t* message, DWORD flags)
{
    if (!m_trayIconActive)
        return;

    m_nid.uFlags = NIF_INFO;
    m_nid.dwInfoFlags = flags;
    wcscpy_s(m_nid.szInfoTitle, title);
    wcscpy_s(m_nid.szInfo, message);

    Shell_NotifyIconW(NIM_MODIFY, &m_nid);
}

void Application::CheckAlerts()
{
    static int alertCheckCounter = 0;
    alertCheckCounter++;
    
    // Check every 30 frames (~1 second at 30fps)
    if (alertCheckCounter < 30)
        return;
    
    alertCheckCounter = 0;

    // Check CPU usage
    float cpuUsage = m_cpuMonitor->GetTotalUsage();
    if (cpuUsage > m_cpuAlertThreshold && !m_cpuAlertShown)
    {
        wchar_t msg[256];
        swprintf_s(msg, L"CPU usage is high: %.1f%%", cpuUsage);
        ShowNotification(L"High CPU Usage", msg, NIIF_WARNING);
        m_cpuAlertShown = true;
    }
    else if (cpuUsage < m_cpuAlertThreshold - 10.0f)
    {
        m_cpuAlertShown = false;
    }

    // Check Memory usage
    float memUsage = m_memoryMonitor->GetUsagePercent();
    if (memUsage > m_memAlertThreshold && !m_memAlertShown)
    {
        wchar_t msg[256];
        swprintf_s(msg, L"Memory usage is high: %.1f%%", memUsage);
        ShowNotification(L"High Memory Usage", msg, NIIF_WARNING);
        m_memAlertShown = true;
    }
    else if (memUsage < m_memAlertThreshold - 10.0f)
    {
        m_memAlertShown = false;
    }
}

void Application::ShowMainWindow()
{
    ShowWindow(m_hwnd, SW_SHOW);
    SetForegroundWindow(m_hwnd);
    m_windowVisible = true;
}

void Application::HideMainWindow()
{
    ShowWindow(m_hwnd, SW_HIDE);
    m_windowVisible = false;
}
