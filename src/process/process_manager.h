#pragma once

#include <Windows.h>
#include <string>
#include <vector>
#include <mutex>

struct ProcessInfo
{
    DWORD pid;
    std::wstring name;
    float cpuUsage;
    SIZE_T memoryUsage;
    DWORD threadCount;
};

class ProcessManager
{
public:
    ProcessManager();
    ~ProcessManager();

    void RefreshProcessList();
    const std::vector<ProcessInfo>& GetProcessList() const;
    bool TerminateProcess(DWORD pid);

private:
    void EnumerateProcesses();
    float GetProcessCPUUsage(HANDLE hProcess);
    SIZE_T GetProcessMemoryUsage(HANDLE hProcess);

private:
    mutable std::mutex m_mutex;
    std::vector<ProcessInfo> m_processes;
};
