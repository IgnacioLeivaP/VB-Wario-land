#pragma once
#include <stddef.h>
#include "palette.h"

int  renderer_init(void);
void renderer_set_frame(const void *data, unsigned width, unsigned height,
                        size_t pitch, int pixel_fmt);
void renderer_set_palette(const Palette *p);
void renderer_draw(void);
void renderer_shutdown(void);
