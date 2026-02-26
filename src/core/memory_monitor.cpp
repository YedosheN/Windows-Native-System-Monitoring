#include "memory_monitor.h"
#include <chrono>

MemoryMonitor::MemoryMonitor()
    : m_running(false)
    , m_totalMemory(0)
    , m_usedMemory(0)
    , m_freeMemory(0)
    , m_usagePercent(0.0f)
{
}

MemoryMonitor::~MemoryMonitor()
{
    Stop();
}

void MemoryMonitor::Start()
{
    if (m_running)
        return;

    m_running = true;
    m_thread = std::thread(&MemoryMonitor::MonitorThread, this);
}

void MemoryMonitor::Stop()
{
    if (!m_running)
        return;

    m_running = false;
    if (m_thread.joinable())
        m_thread.join();
}

unsigned long long MemoryMonitor::GetTotalMemory() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_totalMemory;
}

unsigned long long MemoryMonitor::GetUsedMemory() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_usedMemory;
}

unsigned long long MemoryMonitor::GetFreeMemory() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_freeMemory;
}

float MemoryMonitor::GetUsagePercent() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_usagePercent;
}

void MemoryMonitor::MonitorThread()
{
    while (m_running)
    {
        UpdateMemoryInfo();
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
}

void MemoryMonitor::UpdateMemoryInfo()
{
    MEMORYSTATUSEX memInfo = {};
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);
    GlobalMemoryStatusEx(&memInfo);

    std::lock_guard<std::mutex> lock(m_mutex);
    m_totalMemory = memInfo.ullTotalPhys;
    m_freeMemory = memInfo.ullAvailPhys;
    m_usedMemory = m_totalMemory - m_freeMemory;
    m_usagePercent = static_cast<float>(memInfo.dwMemoryLoad);
}
