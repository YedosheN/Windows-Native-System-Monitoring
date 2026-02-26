#pragma once

#include <Windows.h>
#include <d3d11.h>
#include <memory>
#include <string>
#include <shellapi.h>

// Forward declarations
class CPUMonitor;
class MemoryMonitor;
class DiskMonitor;
class NetworkMonitor;
class ProcessManager;
class EventLogReader;
class HardwareInfo;

// Tray icon messages
#define WM_TRAYICON (WM_USER + 1)
#define ID_TRAY_SHOW 1001
#define ID_TRAY_EXIT 1002
#define ID_TRAY_ABOUT 1003

class Application
{
public:
    explicit Application(HINSTANCE hInstance);
    ~Application();

    int Run();

private:
    bool InitWindow();
    bool InitD3D();
    bool InitImGui();
    void Cleanup();
    
    void Update();
    void Render();
    void RenderUI();
    
    // Tray icon functions
    bool InitTrayIcon();
    void RemoveTrayIcon();
    void ShowTrayMenu();
    void ShowNotification(const wchar_t* title, const wchar_t* message, DWORD flags = NIIF_INFO);
    void CheckAlerts();
    void ShowMainWindow();
    void HideMainWindow();

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

private:
    HINSTANCE m_hInstance;
    HWND m_hwnd;
    
    // DirectX 11
    ID3D11Device* m_pd3dDevice;
    ID3D11DeviceContext* m_pd3dDeviceContext;
    IDXGISwapChain* m_pSwapChain;
    ID3D11RenderTargetView* m_mainRenderTargetView;

    // Monitoring modules
    std::unique_ptr<CPUMonitor> m_cpuMonitor;
    std::unique_ptr<MemoryMonitor> m_memoryMonitor;
    std::unique_ptr<DiskMonitor> m_diskMonitor;
    std::unique_ptr<NetworkMonitor> m_networkMonitor;
    std::unique_ptr<ProcessManager> m_processManager;
    std::unique_ptr<EventLogReader> m_eventLogReader;
    std::unique_ptr<HardwareInfo> m_hardwareInfo;

    // UI state
    int m_currentView;
    bool m_running;
    bool m_windowVisible;
    
    // Tray icon
    NOTIFYICONDATAW m_nid;
    bool m_trayIconActive;
    
    // Alert thresholds
    float m_cpuAlertThreshold;
    float m_memAlertThreshold;
    bool m_cpuAlertShown;
    bool m_memAlertShown;
};
