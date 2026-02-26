#include "process_view.h"
#include "process/process_manager.h"
#include <imgui.h>
#include <algorithm>

int ProcessView::s_sortColumn = 0;
bool ProcessView::s_sortAscending = false;

void ProcessView::Render(ProcessManager& processManager)
{
    ImGui::Text("Process Manager");
    ImGui::Separator();

    if (ImGui::Button("Refresh"))
    {
        processManager.RefreshProcessList();
    }

    ImGui::SameLine();
    ImGui::Text("Total Processes: %zu", processManager.GetProcessList().size());

    ImGui::Separator();

    if (ImGui::BeginTable("Processes", 5, 
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | 
        ImGuiTableFlags_ScrollY | ImGuiTableFlags_Sortable))
    {
        ImGui::TableSetupColumn("PID", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("CPU %", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("Memory", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("Threads", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableHeadersRow();

        auto processes = processManager.GetProcessList();

        // Handle sorting
        if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs())
        {
            if (sortSpecs->SpecsDirty)
            {
                if (sortSpecs->SpecsCount > 0)
                {
                    const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                    s_sortColumn = spec.ColumnIndex;
                    s_sortAscending = spec.SortDirection == ImGuiSortDirection_Ascending;

                    std::sort(processes.begin(), processes.end(), [](const ProcessInfo& a, const ProcessInfo& b)
                    {
                        switch (s_sortColumn)
                        {
                        case 0: return s_sortAscending ? a.pid < b.pid : a.pid > b.pid;
                        case 1: return s_sortAscending ? a.name < b.name : a.name > b.name;
                        case 2: return s_sortAscending ? a.cpuUsage < b.cpuUsage : a.cpuUsage > b.cpuUsage;
                        case 3: return s_sortAscending ? a.memoryUsage < b.memoryUsage : a.memoryUsage > b.memoryUsage;
                        case 4: return s_sortAscending ? a.threadCount < b.threadCount : a.threadCount > b.threadCount;
                        default: return false;
                        }
                    });
                }
                sortSpecs->SpecsDirty = false;
            }
        }

        // Render process list
        for (const auto& proc : processes)
        {
            ImGui::TableNextRow();
            
            ImGui::TableNextColumn();
            ImGui::Text("%lu", proc.pid);
            
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(reinterpret_cast<const char*>(proc.name.c_str()));
            
            ImGui::TableNextColumn();
            ImGui::Text("%.1f", proc.cpuUsage);
            
            ImGui::TableNextColumn();
            ImGui::Text("%.2f MB", proc.memoryUsage / (1024.0 * 1024.0));
            
            ImGui::TableNextColumn();
            ImGui::Text("%lu", proc.threadCount);

            // Context menu for terminating process
            if (ImGui::BeginPopupContextItem())
            {
                if (ImGui::MenuItem("Terminate Process"))
                {
                    processManager.TerminateProcess(proc.pid);
                }
                ImGui::EndPopup();
            }
        }

        ImGui::EndTable();
    }
}
