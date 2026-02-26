#pragma once

#include <Windows.h>
#include <thread>
#include <atomic>
#include <mutex>

class MemoryMonitor
{
public:
    MemoryMonitor();
    ~MemoryMonitor();

    void Start();
    void Stop();

    unsigned long long GetTotalMemory() const;
    unsigned long long GetUsedMemory() const;
    unsigned long long GetFreeMemory() const;
    float GetUsagePercent() const;

private:
    void MonitorThread();
    void UpdateMemoryInfo();

private:
    std::thread m_thread;
    std::atomic<bool> m_running;
    mutable std::mutex m_mutex;

    unsigned long long m_totalMemory;
    unsigned long long m_usedMemory;
    unsigned long long m_freeMemory;
    float m_usagePercent;
};
