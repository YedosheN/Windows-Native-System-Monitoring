#pragma once

#include <Windows.h>
#include <thread>
#include <atomic>
#include <mutex>

class NetworkMonitor
{
public:
    NetworkMonitor();
    ~NetworkMonitor();

    void Start();
    void Stop();

    unsigned long long GetUploadBytesPerSec() const;
    unsigned long long GetDownloadBytesPerSec() const;

private:
    void MonitorThread();
    void UpdateNetworkStats();

private:
    std::thread m_thread;
    std::atomic<bool> m_running;
    mutable std::mutex m_mutex;

    unsigned long long m_uploadBytesPerSec;
    unsigned long long m_downloadBytesPerSec;
    unsigned long long m_lastBytesSent;
    unsigned long long m_lastBytesReceived;
};
