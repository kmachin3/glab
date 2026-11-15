// glab_layout.cpp
#include "glab_layout.h"

#include <algorithm>

#include "glab_protocol.h"

namespace glab {
namespace {

// A key as measured on screen, in pixels.
struct RawKey {
    int row;
    int column;
    float x;
    float y;
    float width;
    float height;
};

// Measurements are in pixels of the manufacturer's on-screen keyboard:
// a key body is 31.6 px wide and keys are 42.2 px apart.
constexpr float kBody = 31.6f;
constexpr float kPitch = 42.2f;   // distance between two neighbouring 1u keys
constexpr float kInset = 5.3f;    // margin between a key's body and its outer edge
constexpr float kOrigin = 15.1f;  // top-left corner of the Esc key's body

// One entry per key: row, column (the matrix position that defines the color
// table slot), then x, y, width and height in pixels.
const RawKey kRawKeys[] = {
    // Row 0 - function row
    {0, 0, 15.1f, 15.1f, kBody, kBody},   {0, 2, 71.9f, 15.1f, kBody, kBody},  {0, 3, 114.1f, 15.1f, kBody, kBody},
    {0, 4, 156.3f, 15.1f, kBody, kBody},  {0, 5, 198.4f, 15.1f, kBody, kBody}, {0, 6, 250.8f, 15.1f, kBody, kBody},
    {0, 7, 293.0f, 15.1f, kBody, kBody},  {0, 8, 335.1f, 15.1f, kBody, kBody}, {0, 9, 377.3f, 15.1f, kBody, kBody},
    {0, 10, 429.7f, 15.1f, kBody, kBody}, {0, 11, 471.8f, 15.1f, kBody, kBody}, {0, 12, 514.0f, 15.1f, kBody, kBody},
    {0, 13, 556.2f, 15.1f, kBody, kBody}, {0, 17, 608.5f, 15.1f, kBody, kBody}, {0, 18, 671.0f, 15.1f, kBody, kBody},
    {0, 19, 713.2f, 15.1f, kBody, kBody},
    // Row 1 - number row and top of the numeric keypad
    {1, 0, 15.1f, 71.9f, kBody, kBody},   {1, 1, 61.8f, 71.9f, kBody, kBody},   {1, 2, 103.9f, 71.9f, kBody, kBody},
    {1, 3, 146.1f, 71.9f, kBody, kBody},  {1, 4, 188.3f, 71.9f, kBody, kBody},  {1, 5, 230.5f, 71.9f, kBody, kBody},
    {1, 6, 272.6f, 71.9f, kBody, kBody},  {1, 7, 314.8f, 71.9f, kBody, kBody},  {1, 8, 357.0f, 71.9f, kBody, kBody},
    {1, 9, 399.2f, 71.9f, kBody, kBody},  {1, 10, 441.3f, 71.9f, kBody, kBody}, {1, 11, 483.5f, 71.9f, kBody, kBody},
    {1, 12, 525.7f, 71.9f, kBody, kBody}, {1, 13, 567.9f, 71.9f, 72.3f, kBody}, {1, 17, 671.0f, 71.9f, kBody, kBody},
    {1, 18, 713.2f, 71.9f, kBody, kBody}, {1, 19, 755.4f, 71.9f, kBody, kBody}, {1, 20, 797.6f, 71.9f, kBody, kBody},
    // Row 2 - QWERTY row. The tall Enter key and the keypad "+" span two rows.
    {2, 0, 15.1f, 114.1f, 52.0f, kBody},   {2, 1, 82.1f, 114.1f, kBody, kBody},   {2, 2, 124.3f, 114.1f, kBody, kBody},
    {2, 3, 166.4f, 114.1f, kBody, kBody},  {2, 4, 208.6f, 114.1f, kBody, kBody},  {2, 5, 250.8f, 114.1f, kBody, kBody},
    {2, 6, 293.0f, 114.1f, kBody, kBody},  {2, 7, 335.1f, 114.1f, kBody, kBody},  {2, 8, 377.3f, 114.1f, kBody, kBody},
    {2, 9, 419.5f, 114.1f, kBody, kBody},  {2, 10, 461.7f, 114.1f, kBody, kBody}, {2, 11, 503.8f, 114.1f, kBody, kBody},
    {2, 12, 546.0f, 114.1f, kBody, kBody}, {2, 13, 588.2f, 114.1f, 52.0f, 72.3f}, {2, 17, 671.0f, 114.1f, kBody, kBody},
    {2, 18, 713.2f, 114.1f, kBody, kBody}, {2, 19, 755.4f, 114.1f, kBody, kBody}, {2, 20, 797.6f, 114.1f, kBody, 72.3f},
    // Row 3 - home row
    {3, 0, 15.1f, 156.3f, 62.1f, kBody},   {3, 1, 92.3f, 156.3f, kBody, kBody},   {3, 2, 134.4f, 156.3f, kBody, kBody},
    {3, 3, 176.6f, 156.3f, kBody, kBody},  {3, 4, 218.8f, 156.3f, kBody, kBody},  {3, 5, 261.0f, 156.3f, kBody, kBody},
    {3, 6, 303.1f, 156.3f, kBody, kBody},  {3, 7, 345.3f, 156.3f, kBody, kBody},  {3, 8, 387.5f, 156.3f, kBody, kBody},
    {3, 9, 429.7f, 156.3f, kBody, kBody},  {3, 10, 471.8f, 156.3f, kBody, kBody}, {3, 11, 514.0f, 156.3f, kBody, kBody},
    {3, 13, 556.2f, 156.3f, kBody, kBody}, {3, 17, 669.5f, 156.3f, kBody, kBody}, {3, 18, 711.7f, 156.3f, kBody, kBody},
    {3, 19, 753.9f, 156.3f, kBody, kBody},
    // Row 4 - bottom letter row. The Up arrow sits slightly lower than the row.
    {4, 0, 15.1f, 198.4f, 41.8f, kBody},   {4, 1, 71.9f, 198.4f, kBody, kBody},   {4, 2, 114.1f, 198.4f, kBody, kBody},
    {4, 3, 156.3f, 198.4f, kBody, kBody},  {4, 4, 198.4f, 198.4f, kBody, kBody},  {4, 5, 240.6f, 198.4f, kBody, kBody},
    {4, 6, 282.8f, 198.4f, kBody, kBody},  {4, 7, 325.0f, 198.4f, kBody, kBody},  {4, 8, 367.1f, 198.4f, kBody, kBody},
    {4, 9, 409.3f, 198.4f, kBody, kBody},  {4, 10, 451.5f, 198.4f, kBody, kBody}, {4, 11, 493.7f, 198.4f, kBody, kBody},
    {4, 13, 535.8f, 198.4f, 62.1f, kBody}, {4, 15, 618.7f, 208.6f, kBody, kBody}, {4, 17, 671.0f, 198.4f, kBody, kBody},
    {4, 18, 713.2f, 198.4f, kBody, kBody}, {4, 19, 755.4f, 198.4f, kBody, kBody}, {4, 20, 797.6f, 198.4f, kBody, 72.3f},
    // Row 5 - modifiers, space bar, arrows and the bottom of the keypad
    {5, 0, 15.1f, 240.6f, 41.8f, kBody},   {5, 1, 71.9f, 240.6f, 41.8f, kBody},   {5, 2, 124.3f, 240.6f, 41.8f, kBody},
    {5, 6, 176.6f, 240.6f, 245.1f, kBody}, {5, 11, 432.3f, 240.6f, kBody, kBody}, {5, 12, 474.5f, 240.6f, kBody, kBody},
    {5, 13, 516.6f, 240.6f, kBody, kBody}, {5, 14, 569.0f, 250.8f, kBody, kBody}, {5, 15, 611.2f, 250.8f, kBody, kBody},
    {5, 16, 653.3f, 250.8f, kBody, kBody}, {5, 17, 705.7f, 240.6f, kBody, kBody}, {5, 19, 747.9f, 240.6f, kBody, kBody},
};

// Converts the pixel measurements to key units.
std::vector<KeyBox> buildLayout() {
    std::vector<KeyBox> boxes;
    for (const RawKey& key : kRawKeys) {
        KeyBox box;
        box.slot = key.row * kMatrixColumns + key.column;
        box.x = (key.x - kOrigin) / kPitch;
        box.y = (key.y - kOrigin) / kPitch;
        box.w = (key.width + 2 * kInset) / kPitch;
        box.h = (key.height + 2 * kInset) / kPitch;
        boxes.push_back(box);
    }
    return boxes;
}

}  // namespace

const std::vector<KeyBox>& keyboardLayout() {
    static const std::vector<KeyBox> boxes = buildLayout();
    return boxes;
}

float layoutWidth() {
    float right = 0;
    for (const KeyBox& key : keyboardLayout()) right = std::max(right, key.x + key.w);
    return right;
}

float layoutHeight() {
    float bottom = 0;
    for (const KeyBox& key : keyboardLayout()) bottom = std::max(bottom, key.y + key.h);
    return bottom;
}

}  // namespace glab
