#include "hardware_info.h"
#include <imgui.h>
#include <intrin.h>
#include <comdef.h>
#include <Wbemidl.h>

#pragma comment(lib, "wbemuuid.lib")

HardwareInfo::HardwareInfo()
    : m_cpuCoreCount(0)
    , m_totalRAM(0)
{
    Refresh();
}

HardwareInfo::~HardwareInfo()
{
}

void HardwareInfo::Refresh()
{
    QueryCPUInfo();
    QueryMemoryInfo();
    QueryGPUInfo();
}

void HardwareInfo::QueryCPUInfo()
{
    // Get CPU name using CPUID
    int cpuInfo[4] = { -1 };
    char cpuBrandString[0x40] = {};
    
    __cpuid(cpuInfo, 0x80000000);
    unsigned int nExIds = cpuInfo[0];

    for (unsigned int i = 0x80000000; i <= nExIds && i <= 0x80000004; ++i)
    {
        __cpuid(cpuInfo, i);
        
        if (i == 0x80000002)
            memcpy(cpuBrandString, cpuInfo, sizeof(cpuInfo));
        else if (i == 0x80000003)
            memcpy(cpuBrandString + 16, cpuInfo, sizeof(cpuInfo));
        else if (i == 0x80000004)
            memcpy(cpuBrandString + 32, cpuInfo, sizeof(cpuInfo));
    }

    m_cpuName = std::wstring(cpuBrandString, cpuBrandString + strlen(cpuBrandString));

    // Get core count
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    m_cpuCoreCount = static_cast<int>(sysInfo.dwNumberOfProcessors);
}

void HardwareInfo::QueryMemoryInfo()
{
    MEMORYSTATUSEX memInfo = {};
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);
    m_totalRAM = memInfo.ullTotalPhys;
}

void HardwareInfo::QueryGPUInfo()
{
    m_gpuName = L"GPU Detection via WMI (Not Implemented)";
    
    // Full WMI implementation would require COM initialization and WMI queries
    // Simplified for this implementation
}

void HardwareInfo::RenderUI()
{
    ImGui::Text("Hardware Information");
    ImGui::Separator();

    ImGui::Text("CPU:");
    ImGui::Indent();
    ImGui::Text("Name: %ls", m_cpuName.c_str());
    ImGui::Text("Cores: %d", m_cpuCoreCount);
    ImGui::Unindent();

    ImGui::Separator();

    ImGui::Text("Memory:");
    ImGui::Indent();
    ImGui::Text("Total RAM: %.2f GB", m_totalRAM / (1024.0 * 1024.0 * 1024.0));
    ImGui::Unindent();

    ImGui::Separator();

    ImGui::Text("GPU:");
    ImGui::Indent();
    ImGui::Text("Name: %ls", m_gpuName.c_str());
    ImGui::Unindent();
}
