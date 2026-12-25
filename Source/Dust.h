#pragma once
#include <cstdint>
#include <vector>
namespace ip
{
/** A wave drawn as lit dust: a bright crust along the curve, threads beside it and light that falls off up and down. */
struct Trace { std::vector<float> y; float r = 1, g = 1, b = 1, light = 1, veil = 1, thick = 1; float centre = 0, reach = 100; };      // y in pixels, one per column
class Dust
{
public:
    void draw (std::uint32_t* argb, int stride, const std::uint32_t* plate, int plateStride, int w, int h, float scale, const std::vector<const Trace*>&, float time);
private:
    std::vector<float> rgb, veil[3], hy, hu, hd, hc, a, up, dn, cr, th[3], noise; int nw = 0; void grow (int w, int h);
};
}
