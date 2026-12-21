#include "display_policy.hpp"
#include <cassert>
int main() {
    uint32_t converted = 17;
    assert(gpu::convertStride(86,64,1,converted) && converted == 5504);
    assert(gpu::convertStride(5504,1,64,converted) && converted == 86);
    assert(!gpu::convertStride(5464,1,64,converted) && converted == 86);
    assert(!gpu::convertStride(UINT32_MAX,512,1,converted));
    assert(!gpu::convertStride(1,0,64,converted));
    assert(!gpu::convertStride(1,64,0,converted));
    assert(gpu::acceptWidth(7680,0));
    assert(gpu::acceptWidth(1366,1366));
    assert(!gpu::acceptWidth(1367,1366));
    assert(!gpu::acceptWidth(0,0));
    uint32_t units = 99;
    assert(gpu::stride({1366,768,4,5504,64,5504ull*768}, units) && units==86);
    assert(!gpu::stride({1366,768,4,5464,64,5504ull*768}, units));
    assert(!gpu::stride({1366,768,4,5504,64,1}, units));
    assert(!gpu::stride({0,768,4,5504,64,5504ull*768}, units));
    gpu::Timing timing{1366,768,1500,800,72000000};
    gpu::Mode modes[]{{42,2,timing},{43,2,timing}}, out{};
    assert(gpu::bootMode(timing,modes,1,out) && out.id==42 && out.depth==2);
    assert(!gpu::bootMode(timing,modes,2,out));
    timing.pixelClockHz++;
    assert(!gpu::bootMode(timing,modes,1,out));
    assert(!gpu::bootMode(timing,nullptr,1,out));
}
