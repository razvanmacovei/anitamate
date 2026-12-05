// The AnitaMate mark drawn as shapes: a dark ring, a rust disc and a tilted cream coffee bean with its crease.
#pragma once

#include <lvgl.h>

namespace anita {

// Creates the logo centred on (cx, cy), diameter d.
lv_obj_t *createLogo(lv_obj_t *parent, lv_coord_t cx, lv_coord_t cy, lv_coord_t d);

} // namespace anita
