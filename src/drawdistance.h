#pragma once
namespace ct {
// 1 (the original), 2 or 3: how much farther the city is drawn. Any time, guest thread.
void set_draw_distance(int times);
float draw_distance();
}  // namespace ct
