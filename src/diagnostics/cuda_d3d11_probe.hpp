#pragma once

namespace greentechup
{
    // Optional diagnostic: creates a test D3D11 texture and verifies that CUDA
    // can register and map it. It does not access GreenTech's game resources.
    int RunCudaD3D11Probe();
}
