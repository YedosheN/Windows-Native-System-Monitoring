#include "cpu_monitor.h"
#include <thread>
#include <chrono>

CPUMonitor::CPUMonitor()
    : m_running(false)
    , m_query(nullptr)
    , m_totalCounter(nullptr)
    , m_totalUsage(0.0f)
{
    SYSTEM_INFO sysInfo;
    GetSystemInfo(&sysInfo);
    m_coreCount = static_cast<int>(sysInfo.dwNumberOfProcessors);
    m_coreUsage.resize(m_coreCount, 0.0f);

    // Initialize PDH
    PdhOpenQuery(nullptr, 0, &m_query);
    PdhAddEnglishCounter(m_query, L"\\Processor(_Total)\\% Processor Time", 0, &m_totalCounter);

    // Add per-core counters
    for (int i = 0; i < m_coreCount; ++i)
    {
        PDH_HCOUNTER counter;
        wchar_t path[256];
        swprintf_s(path, L"\\Processor(%d)\\%% Processor Time", i);
        PdhAddEnglishCounter(m_query, path, 0, &counter);
        m_coreCounters.push_back(counter);
    }

    PdhCollectQueryData(m_query);
}

CPUMonitor::~CPUMonitor()
{
    Stop();
    if (m_query)
    {
        PdhCloseQuery(m_query);
    }
}

void CPUMonitor::Start()
{
    if (m_running)
        return;

    m_running = true;
    m_thread = std::thread(&CPUMonitor::MonitorThread, this);
}

void CPUMonitor::Stop()
{
    if (!m_running)
        return;

    m_running = false;
    if (m_thread.joinable())
        m_thread.join();
}

float CPUMonitor::GetTotalUsage() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_totalUsage;
}

std::vector<float> CPUMonitor::GetPerCoreUsage() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_coreUsage;
}

int CPUMonitor::GetCoreCount() const
{
    return m_coreCount;
}

void CPUMonitor::MonitorThread()
{
    while (m_running)
    {
        UpdateCPUUsage();
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
}

void CPUMonitor::UpdateCPUUsage()
{
    PdhCollectQueryData(m_query);

    PDH_FMT_COUNTERVALUE counterVal;
    
    // Total CPU
    PdhGetFormattedCounterValue(m_totalCounter, PDH_FMT_DOUBLE, nullptr, &counterVal);
    
    std::lock_guard<std::mutex> lock(m_mutex);
    m_totalUsage = static_cast<float>(counterVal.doubleValue);

    // Per-core CPU
    for (int i = 0; i < m_coreCount; ++i)
    {
        PdhGetFormattedCounterValue(m_coreCounters[i], PDH_FMT_DOUBLE, nullptr, &counterVal);
        m_coreUsage[i] = static_cast<float>(counterVal.doubleValue);
    }
}
