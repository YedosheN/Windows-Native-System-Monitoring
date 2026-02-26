#pragma once

class CPUMonitor;
class MemoryMonitor;
class DiskMonitor;
class NetworkMonitor;

class Dashboard
{
public:
    static void Render(
        CPUMonitor& cpuMonitor,
        MemoryMonitor& memoryMonitor,
        DiskMonitor& diskMonitor,
        NetworkMonitor& networkMonitor
    );

private:
    static void RenderCPUGraph(CPUMonitor& cpuMonitor);
    static void RenderMemoryGraph(MemoryMonitor& memoryMonitor);
    static void RenderDiskStats(DiskMonitor& diskMonitor);
    static void RenderDiskGraph(DiskMonitor& diskMonitor);
    static void RenderNetworkStats(NetworkMonitor& networkMonitor);
    static void RenderNetworkGraph(NetworkMonitor& networkMonitor);
};
