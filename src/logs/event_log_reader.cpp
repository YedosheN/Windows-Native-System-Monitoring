#include "event_log_reader.h"
#include <imgui.h>

#pragma comment(lib, "wevtapi.lib")

EventLogReader::EventLogReader()
    : m_selectedLogType(0)
{
}

EventLogReader::~EventLogReader()
{
}

void EventLogReader::ReadSystemLogs(int maxCount)
{
    ReadLogs(L"System", maxCount);
}

void EventLogReader::ReadApplicationLogs(int maxCount)
{
    ReadLogs(L"Application", maxCount);
}

const std::vector<EventLogEntry>& EventLogReader::GetLogs() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_logs;
}

void EventLogReader::ReadLogs(const wchar_t* channelPath, int maxCount)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_logs.clear();

    EVT_HANDLE hResults = EvtQuery(nullptr, channelPath, nullptr, EvtQueryChannelPath | EvtQueryReverseDirection);
    if (!hResults)
        return;

    DWORD dwReturned = 0;
    EVT_HANDLE hEvents[10];

    int count = 0;
    while (EvtNext(hResults, 10, hEvents, INFINITE, 0, &dwReturned) && count < maxCount)
    {
        for (DWORD i = 0; i < dwReturned && count < maxCount; i++)
        {
            EventLogEntry entry = {};
            
            // Get event ID
            DWORD dwBufferSize = 0;
            DWORD dwPropertyCount = 0;
            EvtRender(nullptr, hEvents[i], EvtRenderEventValues, 0, nullptr, &dwBufferSize, &dwPropertyCount);
            
            if (dwBufferSize > 0)
            {
                std::vector<BYTE> buffer(dwBufferSize);
                if (EvtRender(nullptr, hEvents[i], EvtRenderEventValues, dwBufferSize, buffer.data(), &dwBufferSize, &dwPropertyCount))
                {
                    PEVT_VARIANT pRenderedValues = (PEVT_VARIANT)buffer.data();
                    if (dwPropertyCount > 0)
                    {
                        entry.eventId = pRenderedValues[0].UInt16Val;
                    }
                }
            }

            entry.timestamp = L"N/A";
            entry.level = L"Information";
            entry.source = channelPath;
            entry.message = L"Event message";

            m_logs.push_back(entry);
            count++;

            EvtClose(hEvents[i]);
        }
    }

    EvtClose(hResults);
}

std::wstring EventLogReader::GetEventLevel(DWORD level)
{
    switch (level)
    {
    case 1: return L"Critical";
    case 2: return L"Error";
    case 3: return L"Warning";
    case 4: return L"Information";
    default: return L"Unknown";
    }
}

void EventLogReader::RenderUI()
{
    ImGui::Text("Windows Event Logs");
    ImGui::Separator();

    const char* logTypes[] = { "System", "Application" };
    if (ImGui::Combo("Log Type", &m_selectedLogType, logTypes, IM_ARRAYSIZE(logTypes)))
    {
        if (m_selectedLogType == 0)
            ReadSystemLogs();
        else
            ReadApplicationLogs();
    }

    if (ImGui::Button("Refresh"))
    {
        if (m_selectedLogType == 0)
            ReadSystemLogs();
        else
            ReadApplicationLogs();
    }

    ImGui::Separator();

    if (ImGui::BeginTable("EventLogs", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY))
    {
        ImGui::TableSetupColumn("Event ID");
        ImGui::TableSetupColumn("Level");
        ImGui::TableSetupColumn("Source");
        ImGui::TableSetupColumn("Timestamp");
        ImGui::TableSetupColumn("Message");
        ImGui::TableHeadersRow();

        auto logs = GetLogs();
        for (const auto& log : logs)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%lu", log.eventId);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(reinterpret_cast<const char*>(log.level.c_str()));
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(reinterpret_cast<const char*>(log.source.c_str()));
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(reinterpret_cast<const char*>(log.timestamp.c_str()));
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(reinterpret_cast<const char*>(log.message.c_str()));
        }

        ImGui::EndTable();
    }
}
