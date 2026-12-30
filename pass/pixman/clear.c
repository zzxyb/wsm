/* SPDX-License-Identifier: MIT */

#include "pass/pixman/clear.h"
#include "pass/pixman/pass.h"

bool wsm_pixman_render_pass_add_clear(struct wlr_render_pass *target,
		const struct wsm_render_clear_options *options) {
	struct wlr_box box;
	struct wsm_pixman_render_pass *pass = wsm_pixman_render_pass_from_render_pass(target);
	struct wsm_pixman_buffer *buffer = pass->buffer;
	struct wlr_buffer *wlr_buffer = pass->buffer->base;

	wsm_render_clear_options_get_box(options, wlr_buffer, &box);

	const pixman_color_t color = {
		.red = options->color.r * 0xFFFF,
		.green = options->color.g * 0xFFFF,
		.blue = options->color.b * 0xFFFF,
		.alpha = options->color.a * 0xFFFF,
	};

	pixman_image_t *fill = pixman_image_create_solid_fill(&color);

	pixman_image_set_clip_region32(buffer->image, options->clip);
	pixman_image_composite32(PIXMAN_OP_SRC, fill, NULL, buffer->image,
		0, 0, 0, 0, box.x, box.y, box.width, box.height);
	pixman_image_set_clip_region32(buffer->image, NULL);

	pixman_image_unref(fill);

	return true;
}
