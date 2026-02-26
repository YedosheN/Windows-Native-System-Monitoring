#include "network_monitor.h"
#include <winsock2.h>
#include <iphlpapi.h>
#include <chrono>

#pragma comment(lib, "iphlpapi.lib")

NetworkMonitor::NetworkMonitor()
    : m_running(false)
    , m_uploadBytesPerSec(0)
    , m_downloadBytesPerSec(0)
    , m_lastBytesSent(0)
    , m_lastBytesReceived(0)
{
}

NetworkMonitor::~NetworkMonitor()
{
    Stop();
}

void NetworkMonitor::Start()
{
    if (m_running)
        return;

    m_running = true;
    m_thread = std::thread(&NetworkMonitor::MonitorThread, this);
}

void NetworkMonitor::Stop()
{
    if (!m_running)
        return;

    m_running = false;
    if (m_thread.joinable())
        m_thread.join();
}

unsigned long long NetworkMonitor::GetUploadBytesPerSec() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_uploadBytesPerSec;
}

unsigned long long NetworkMonitor::GetDownloadBytesPerSec() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_downloadBytesPerSec;
}

void NetworkMonitor::MonitorThread()
{
    while (m_running)
    {
        UpdateNetworkStats();
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
}

void NetworkMonitor::UpdateNetworkStats()
{
    PMIB_IFTABLE pIfTable = nullptr;
    DWORD dwSize = 0;
    
    // Get required buffer size
    if (GetIfTable(nullptr, &dwSize, FALSE) == ERROR_INSUFFICIENT_BUFFER)
    {
        pIfTable = (MIB_IFTABLE*)malloc(dwSize);
        
        if (pIfTable && GetIfTable(pIfTable, &dwSize, FALSE) == NO_ERROR)
        {
            unsigned long long totalBytesSent = 0;
            unsigned long long totalBytesReceived = 0;

            for (DWORD i = 0; i < pIfTable->dwNumEntries; i++)
            {
                MIB_IFROW* pIfRow = &pIfTable->table[i];
                
                if (pIfRow->dwOperStatus == MIB_IF_OPER_STATUS_OPERATIONAL ||
                    pIfRow->dwOperStatus == MIB_IF_OPER_STATUS_CONNECTED)
                {
                    totalBytesSent += pIfRow->dwOutOctets;
                    totalBytesReceived += pIfRow->dwInOctets;
                }
            }

            std::lock_guard<std::mutex> lock(m_mutex);
            
            if (m_lastBytesSent > 0)
            {
                m_uploadBytesPerSec = totalBytesSent - m_lastBytesSent;
                m_downloadBytesPerSec = totalBytesReceived - m_lastBytesReceived;
            }

            m_lastBytesSent = totalBytesSent;
            m_lastBytesReceived = totalBytesReceived;
        }
        
        if (pIfTable)
            free(pIfTable);
    }
}
