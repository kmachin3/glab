// glab_layout.h
//
// Physical layout of the keyboard's 98 keys, used to draw it on screen.
// The sizes and positions were measured from the keyboard; the drawing code
// itself is original.
#pragma once

#include <vector>

namespace glab {

// One key's rectangle, in "key units" (1.0 is the width of a normal key).
struct KeyBox {
    int slot;  // the key's slot in the color table (see glab_protocol.h)
    float x;   // position, measured from the top-left corner of the keyboard
    float y;
    float w;   // size
    float h;
};

// All 98 keys, ordered by row and column.
const std::vector<KeyBox>& keyboardLayout();

// Overall size of the drawing, in key units.
float layoutWidth();
float layoutHeight();

}  // namespace glab
