#pragma once

namespace greentechup
{
    // Enumerates DXGI adapters and checks whether each can create a D3D12
    // device and a D3D11 device backed by D3D12 through D3D11On12.
    // This is a capability test only; it does not attach to another process.
    int RunD3D11On12Probe();
}
