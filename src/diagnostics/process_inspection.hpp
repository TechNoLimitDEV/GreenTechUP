#pragma once

#include <windows.h>

namespace greentechup
{
    // Reports process identity, architecture, and loaded graphics-related modules.
    // This operation is read-only.
    int InspectProcess(DWORD processId);

    // Temporarily raises the process priority to ABOVE_NORMAL and restores the
    // original priority when the user presses Enter. No injection is performed.
    int TemporarilyBoostProcessPriority(DWORD processId);
}
