#pragma once

#include <Windows.h>
#include <pdh.h>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>

class CPUMonitor
{
public:
    CPUMonitor();
    ~CPUMonitor();

    void Start();
    void Stop();

    float GetTotalUsage() const;
    std::vector<float> GetPerCoreUsage() const;
    int GetCoreCount() const;

private:
    void MonitorThread();
    void UpdateCPUUsage();

private:
    std::thread m_thread;
    std::atomic<bool> m_running;
    mutable std::mutex m_mutex;

    PDH_HQUERY m_query;
    PDH_HCOUNTER m_totalCounter;
    std::vector<PDH_HCOUNTER> m_coreCounters;

    float m_totalUsage;
    std::vector<float> m_coreUsage;
    int m_coreCount;
};
