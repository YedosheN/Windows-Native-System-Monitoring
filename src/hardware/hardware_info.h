#pragma once

#include <Windows.h>
#include <string>

class HardwareInfo
{
public:
    HardwareInfo();
    ~HardwareInfo();

    void Refresh();
    void RenderUI();

    std::wstring GetCPUName() const { return m_cpuName; }
    int GetCPUCoreCount() const { return m_cpuCoreCount; }
    unsigned long long GetTotalRAM() const { return m_totalRAM; }
    std::wstring GetGPUName() const { return m_gpuName; }

private:
    void QueryCPUInfo();
    void QueryMemoryInfo();
    void QueryGPUInfo();

private:
    std::wstring m_cpuName;
    int m_cpuCoreCount;
    unsigned long long m_totalRAM;
    std::wstring m_gpuName;
    std::wstring m_manufacturer;
};
