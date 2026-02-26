#pragma once

#include <Windows.h>
#include <winevt.h>
#include <string>
#include <vector>
#include <mutex>

struct EventLogEntry
{
    std::wstring timestamp;
    std::wstring level;
    std::wstring source;
    std::wstring message;
    DWORD eventId;
};

class EventLogReader
{
public:
    EventLogReader();
    ~EventLogReader();

    void ReadSystemLogs(int maxCount = 100);
    void ReadApplicationLogs(int maxCount = 100);
    const std::vector<EventLogEntry>& GetLogs() const;
    void RenderUI();

private:
    void ReadLogs(const wchar_t* channelPath, int maxCount);
    std::wstring GetEventLevel(DWORD level);

private:
    mutable std::mutex m_mutex;
    std::vector<EventLogEntry> m_logs;
    int m_selectedLogType;
};
