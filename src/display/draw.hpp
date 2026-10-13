#pragma once

#include "../Color.hpp"
#include <atomic>
#include <vector>

struct RenderBuffer {
    std::vector<std::vector<color_t>> colors;
    std::vector<std::atomic<bool>>    row_ready;
    std::atomic<bool>                 shaders_done{false};
    std::atomic<bool>                 reset_rows{false};
    int w, h;

    RenderBuffer(int w, int h)
        : colors(h, std::vector<color_t>(w)), row_ready(h), w(w), h(h)
    {
        for (auto &flag : row_ready)
            flag.store(false, std::memory_order_relaxed);
    }
};

void draw_sfml_live(RenderBuffer &buf);
