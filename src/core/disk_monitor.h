#pragma once

#include <Windows.h>
#include <thread>
#include <atomic>
#include <mutex>

class DiskMonitor
{
public:
    DiskMonitor();
    ~DiskMonitor();

    void Start();
    void Stop();

    unsigned long long GetReadBytesPerSec() const;
    unsigned long long GetWriteBytesPerSec() const;

private:
    void MonitorThread();
    void UpdateDiskActivity();

private:
    std::thread m_thread;
    std::atomic<bool> m_running;
    mutable std::mutex m_mutex;

    unsigned long long m_readBytesPerSec;
    unsigned long long m_writeBytesPerSec;
    unsigned long long m_lastReadBytes;
    unsigned long long m_lastWriteBytes;
};
