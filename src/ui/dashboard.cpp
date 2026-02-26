#include "dashboard.h"
#include "core/cpu_monitor.h"
#include "core/memory_monitor.h"
#include "core/disk_monitor.h"
#include "core/network_monitor.h"
#include <imgui.h>
#include <vector>
#include <algorithm>

static std::vector<float> s_cpuHistory;
static std::vector<float> s_memHistory;
static std::vector<float> s_diskReadHistory;
static std::vector<float> s_diskWriteHistory;
static std::vector<float> s_netDownHistory;
static std::vector<float> s_netUpHistory;

void Dashboard::Render(
    CPUMonitor& cpuMonitor,
    MemoryMonitor& memoryMonitor,
    DiskMonitor& diskMonitor,
    NetworkMonitor& networkMonitor)
{
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(12, 12));
    
    // Top row - 4 stat cards
    float cardWidth = (ImGui::GetContentRegionAvail().x - 36) / 4.0f;
    
    // CPU Card
    ImGui::BeginChild("CPUCard", ImVec2(cardWidth, 100), true);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.26f, 0.59f, 0.98f, 1.0f));
    ImGui::Text("CPU");
    ImGui::PopStyleColor();
    float cpuUsage = cpuMonitor.GetTotalUsage();
    ImGui::SetCursorPosY(35);
    ImGui::Text("%.1f%%", cpuUsage);
    ImGui::SetCursorPosY(65);
    ImGui::ProgressBar(cpuUsage / 100.0f, ImVec2(-1, 8), "");
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // Memory Card
    ImGui::BeginChild("MemCard", ImVec2(cardWidth, 100), true);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.8f, 0.4f, 1.0f));
    ImGui::Text("MEMORY");
    ImGui::PopStyleColor();
    float memPercent = memoryMonitor.GetUsagePercent();
    unsigned long long usedGB = memoryMonitor.GetUsedMemory() / (1024ULL * 1024ULL * 1024ULL);
    unsigned long long totalGB = memoryMonitor.GetTotalMemory() / (1024ULL * 1024ULL * 1024ULL);
    ImGui::SetCursorPosY(35);
    ImGui::Text("%llu / %llu GB", usedGB, totalGB);
    ImGui::SetCursorPosY(65);
    ImGui::ProgressBar(memPercent / 100.0f, ImVec2(-1, 8), "");
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // Disk Card
    ImGui::BeginChild("DiskCard", ImVec2(cardWidth, 100), true);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.7f, 0.26f, 1.0f));
    ImGui::Text("DISK");
    ImGui::PopStyleColor();
    unsigned long long readMB = diskMonitor.GetReadBytesPerSec() / (1024ULL * 1024ULL);
    unsigned long long writeMB = diskMonitor.GetWriteBytesPerSec() / (1024ULL * 1024ULL);
    ImGui::SetCursorPosY(35);
    ImGui::Text("R: %llu MB/s", readMB);
    ImGui::Text("W: %llu MB/s", writeMB);
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    // Network Card
    ImGui::BeginChild("NetCard", ImVec2(cardWidth, 100), true);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.4f, 0.67f, 1.0f));
    ImGui::Text("NETWORK");
    ImGui::PopStyleColor();
    unsigned long long downKB = networkMonitor.GetDownloadBytesPerSec() / 1024ULL;
    unsigned long long upKB = networkMonitor.GetUploadBytesPerSec() / 1024ULL;
    ImGui::SetCursorPosY(35);
    ImGui::Text("D: %llu KB/s", downKB);
    ImGui::Text("U: %llu KB/s", upKB);
    ImGui::EndChild();
    
    // Graphs row
    ImGui::BeginChild("CPUGraph", ImVec2((ImGui::GetContentRegionAvail().x - 12) / 2.0f, 250), true);
    RenderCPUGraph(cpuMonitor);
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    ImGui::BeginChild("MemGraph", ImVec2(0, 250), true);
    RenderMemoryGraph(memoryMonitor);
    ImGui::EndChild();
    
    // Bottom row
    ImGui::BeginChild("DiskGraph", ImVec2((ImGui::GetContentRegionAvail().x - 12) / 2.0f, 0), true);
    RenderDiskGraph(diskMonitor);
    ImGui::EndChild();
    
    ImGui::SameLine();
    
    ImGui::BeginChild("NetGraph", ImVec2(0, 0), true);
    RenderNetworkGraph(networkMonitor);
    ImGui::EndChild();
    
    ImGui::PopStyleVar();
}

void Dashboard::RenderCPUGraph(CPUMonitor& cpuMonitor)
{
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.26f, 0.59f, 0.98f, 1.0f));
    ImGui::Text("CPU USAGE");
    ImGui::PopStyleColor();
    ImGui::Separator();
    
    float cpuUsage = cpuMonitor.GetTotalUsage();

    // Update history
    s_cpuHistory.push_back(cpuUsage);
    if (s_cpuHistory.size() > 120)
        s_cpuHistory.erase(s_cpuHistory.begin());

    // Plot graph
    ImGui::PlotLines("##CPU", s_cpuHistory.data(), static_cast<int>(s_cpuHistory.size()), 
        0, nullptr, 0.0f, 100.0f, ImVec2(-1, 120));

    // Per-core usage
    auto coreUsage = cpuMonitor.GetPerCoreUsage();
    ImGui::Text("Cores: %d", cpuMonitor.GetCoreCount());
    
    int coresPerRow = 4;
    for (size_t i = 0; i < coreUsage.size(); ++i)
    {
        ImGui::Text("C%zu: %.0f%%", i, coreUsage[i]);
        if ((i + 1) % coresPerRow != 0 && i + 1 < coreUsage.size())
            ImGui::SameLine();
    }
}

void Dashboard::RenderMemoryGraph(MemoryMonitor& memoryMonitor)
{
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.8f, 0.4f, 1.0f));
    ImGui::Text("MEMORY USAGE");
    ImGui::PopStyleColor();
    ImGui::Separator();

    float memPercent = memoryMonitor.GetUsagePercent();

    // Update history
    s_memHistory.push_back(memPercent);
    if (s_memHistory.size() > 120)
        s_memHistory.erase(s_memHistory.begin());

    // Plot graph
    ImGui::PlotLines("##Memory", s_memHistory.data(), static_cast<int>(s_memHistory.size()),
        0, nullptr, 0.0f, 100.0f, ImVec2(-1, 120));

    unsigned long long totalGB = memoryMonitor.GetTotalMemory() / (1024ULL * 1024ULL * 1024ULL);
    unsigned long long usedGB = memoryMonitor.GetUsedMemory() / (1024ULL * 1024ULL * 1024ULL);
    unsigned long long freeGB = memoryMonitor.GetFreeMemory() / (1024ULL * 1024ULL * 1024ULL);

    ImGui::Text("Total: %llu GB", totalGB);
    ImGui::Text("Used:  %llu GB (%.1f%%)", usedGB, memPercent);
    ImGui::Text("Free:  %llu GB", freeGB);
}

void Dashboard::RenderDiskStats(DiskMonitor& diskMonitor)
{
    ImGui::Text("Disk Activity");
    ImGui::Separator();

    unsigned long long readBytes = diskMonitor.GetReadBytesPerSec();
    unsigned long long writeBytes = diskMonitor.GetWriteBytesPerSec();

    ImGui::Text("Read:  %.2f MB/s", readBytes / (1024.0 * 1024.0));
    ImGui::Text("Write: %.2f MB/s", writeBytes / (1024.0 * 1024.0));
}

void Dashboard::RenderDiskGraph(DiskMonitor& diskMonitor)
{
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.7f, 0.26f, 1.0f));
    ImGui::Text("DISK ACTIVITY");
    ImGui::PopStyleColor();
    ImGui::Separator();

    unsigned long long readMB = diskMonitor.GetReadBytesPerSec() / (1024ULL * 1024ULL);
    unsigned long long writeMB = diskMonitor.GetWriteBytesPerSec() / (1024ULL * 1024ULL);

    // Update history
    s_diskReadHistory.push_back(static_cast<float>(readMB));
    s_diskWriteHistory.push_back(static_cast<float>(writeMB));
    
    if (s_diskReadHistory.size() > 120)
        s_diskReadHistory.erase(s_diskReadHistory.begin());
    if (s_diskWriteHistory.size() > 120)
        s_diskWriteHistory.erase(s_diskWriteHistory.begin());

    // Find max for scaling
    float maxRead = s_diskReadHistory.empty() ? 1.0f : *std::max_element(s_diskReadHistory.begin(), s_diskReadHistory.end());
    float maxWrite = s_diskWriteHistory.empty() ? 1.0f : *std::max_element(s_diskWriteHistory.begin(), s_diskWriteHistory.end());
    float maxVal = std::max(maxRead, maxWrite) * 1.2f;
    if (maxVal < 1.0f) maxVal = 10.0f;

    ImGui::Text("Read:  %llu MB/s", readMB);
    ImGui::PlotLines("##DiskRead", s_diskReadHistory.data(), static_cast<int>(s_diskReadHistory.size()),
        0, nullptr, 0.0f, maxVal, ImVec2(-1, 80));

    ImGui::Text("Write: %llu MB/s", writeMB);
    ImGui::PlotLines("##DiskWrite", s_diskWriteHistory.data(), static_cast<int>(s_diskWriteHistory.size()),
        0, nullptr, 0.0f, maxVal, ImVec2(-1, 80));
}

void Dashboard::RenderNetworkGraph(NetworkMonitor& networkMonitor)
{
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.4f, 0.67f, 1.0f));
    ImGui::Text("NETWORK ACTIVITY");
    ImGui::PopStyleColor();
    ImGui::Separator();

    unsigned long long downKB = networkMonitor.GetDownloadBytesPerSec() / 1024ULL;
    unsigned long long upKB = networkMonitor.GetUploadBytesPerSec() / 1024ULL;

    // Update history
    s_netDownHistory.push_back(static_cast<float>(downKB));
    s_netUpHistory.push_back(static_cast<float>(upKB));
    
    if (s_netDownHistory.size() > 120)
        s_netDownHistory.erase(s_netDownHistory.begin());
    if (s_netUpHistory.size() > 120)
        s_netUpHistory.erase(s_netUpHistory.begin());

    // Find max for scaling
    float maxDown = s_netDownHistory.empty() ? 1.0f : *std::max_element(s_netDownHistory.begin(), s_netDownHistory.end());
    float maxUp = s_netUpHistory.empty() ? 1.0f : *std::max_element(s_netUpHistory.begin(), s_netUpHistory.end());
    float maxVal = std::max(maxDown, maxUp) * 1.2f;
    if (maxVal < 1.0f) maxVal = 100.0f;

    ImGui::Text("Download: %llu KB/s", downKB);
    ImGui::PlotLines("##NetDown", s_netDownHistory.data(), static_cast<int>(s_netDownHistory.size()),
        0, nullptr, 0.0f, maxVal, ImVec2(-1, 80));

    ImGui::Text("Upload:   %llu KB/s", upKB);
    ImGui::PlotLines("##NetUp", s_netUpHistory.data(), static_cast<int>(s_netUpHistory.size()),
        0, nullptr, 0.0f, maxVal, ImVec2(-1, 80));
}
