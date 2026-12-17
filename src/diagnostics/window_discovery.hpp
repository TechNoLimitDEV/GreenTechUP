#pragma once

namespace greentechup
{
    // Lists visible top-level windows and their owning process paths.
    // This is read-only and does not open process memory or inject code.
    int ListVisibleWindows();
}
