#include "disk_monitor.h"
#include <pdh.h>
#include <chrono>

#pragma comment(lib, "pdh.lib")

DiskMonitor::DiskMonitor()
    : m_running(false)
    , m_readBytesPerSec(0)
    , m_writeBytesPerSec(0)
    , m_lastReadBytes(0)
    , m_lastWriteBytes(0)
{
}

DiskMonitor::~DiskMonitor()
{
    Stop();
}

void DiskMonitor::Start()
{
    if (m_running)
        return;

    m_running = true;
    m_thread = std::thread(&DiskMonitor::MonitorThread, this);
}

void DiskMonitor::Stop()
{
    if (!m_running)
        return;

    m_running = false;
    if (m_thread.joinable())
        m_thread.join();
}

unsigned long long DiskMonitor::GetReadBytesPerSec() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_readBytesPerSec;
}

unsigned long long DiskMonitor::GetWriteBytesPerSec() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_writeBytesPerSec;
}

void DiskMonitor::MonitorThread()
{
    PDH_HQUERY query = nullptr;
    PDH_HCOUNTER readCounter = nullptr;
    PDH_HCOUNTER writeCounter = nullptr;

    PdhOpenQuery(nullptr, 0, &query);
    PdhAddEnglishCounter(query, L"\\PhysicalDisk(_Total)\\Disk Read Bytes/sec", 0, &readCounter);
    PdhAddEnglishCounter(query, L"\\PhysicalDisk(_Total)\\Disk Write Bytes/sec", 0, &writeCounter);
    PdhCollectQueryData(query);

    while (m_running)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        
        PdhCollectQueryData(query);

        PDH_FMT_COUNTERVALUE readVal, writeVal;
        PdhGetFormattedCounterValue(readCounter, PDH_FMT_LARGE, nullptr, &readVal);
        PdhGetFormattedCounterValue(writeCounter, PDH_FMT_LARGE, nullptr, &writeVal);

        std::lock_guard<std::mutex> lock(m_mutex);
        m_readBytesPerSec = static_cast<unsigned long long>(readVal.largeValue);
        m_writeBytesPerSec = static_cast<unsigned long long>(writeVal.largeValue);
    }

    if (query)
        PdhCloseQuery(query);
}

void DiskMonitor::UpdateDiskActivity()
{
    // Handled in MonitorThread
}
