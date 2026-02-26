#pragma once

class ProcessManager;

class ProcessView
{
public:
    static void Render(ProcessManager& processManager);

private:
    static int s_sortColumn;
    static bool s_sortAscending;
};
