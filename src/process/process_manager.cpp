#include "process_manager.h"
#include <TlHelp32.h>
#include <Psapi.h>

#pragma comment(lib, "psapi.lib")

ProcessManager::ProcessManager()
{
    RefreshProcessList();
}

ProcessManager::~ProcessManager()
{
}

void ProcessManager::RefreshProcessList()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_processes.clear();
    EnumerateProcesses();
}

const std::vector<ProcessInfo>& ProcessManager::GetProcessList() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_processes;
}

bool ProcessManager::TerminateProcess(DWORD pid)
{
    HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
    if (hProcess == nullptr)
        return false;

    BOOL result = ::TerminateProcess(hProcess, 0);
    CloseHandle(hProcess);

    if (result)
        RefreshProcessList();

    return result != 0;
}

void ProcessManager::EnumerateProcesses()
{
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE)
        return;

    PROCESSENTRY32W pe32 = {};
    pe32.dwSize = sizeof(PROCESSENTRY32W);

    if (Process32FirstW(hSnapshot, &pe32))
    {
        do
        {
            ProcessInfo info = {};
            info.pid = pe32.th32ProcessID;
            info.name = pe32.szExeFile;
            info.threadCount = pe32.cntThreads;

            HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pe32.th32ProcessID);
            if (hProcess)
            {
                info.memoryUsage = GetProcessMemoryUsage(hProcess);
                info.cpuUsage = 0.0f; // CPU usage per process requires more complex tracking
                CloseHandle(hProcess);
            }

            m_processes.push_back(info);

        } while (Process32NextW(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
}

float ProcessManager::GetProcessCPUUsage(HANDLE hProcess)
{
    // Simplified - full implementation requires tracking over time
    return 0.0f;
}

SIZE_T ProcessManager::GetProcessMemoryUsage(HANDLE hProcess)
{
    PROCESS_MEMORY_COUNTERS_EX pmc = {};
    if (GetProcessMemoryInfo(hProcess, (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc)))
    {
        return pmc.WorkingSetSize;
    }
    return 0;
}
