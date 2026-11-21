#include "pass/rect.h"
#include "pass/pass.h"
#include "rounded.h"

#include <math.h>
#include <wlr/types/wlr_buffer.h>

bool wsm_render_pass_add_round_rect(struct wlr_render_pass *pass,
		const struct wsm_render_round_rect_options *options) {
	if (pass == NULL || options == NULL) {
		return false;
	}
	bool square = true;
	for (int i = 0; i < 4; i++) {
		float radius = options->radii[i];
		square &= !isfinite(radius) || radius <= 0;
	}
	if (square) {
		wlr_render_pass_add_rect(pass, &options->base);
		return true;
	}

	const struct wsm_render_pass_impl *impl = wsm_render_pass_get_impl(pass);
	if (!impl || !impl->add_round_rect) {
		return false;
	}

	impl->add_round_rect(pass, options);
	return true;
}

void wsm_render_round_rect_options_get_box(const struct wsm_render_round_rect_options *options,
		const struct wlr_buffer *buffer, struct wlr_box *box) {
	if (wlr_box_empty(&options->base.box)) {
		*box = (struct wlr_box){
			.width = buffer->width,
			.height = buffer->height,
		};
		return;
	}

	*box = options->base.box;
}

void wsm_render_pass_draw_round_rect(struct wlr_render_pass *pass,
		const struct wlr_buffer *target, const struct wsm_render_round_rect_options *options,
		void (*draw_corners)(struct wlr_render_pass *, const struct wsm_render_round_rect_options *)) {
	struct wsm_render_round_rect_options corners_options = *options;
	wsm_render_round_rect_options_get_box(options, target, &corners_options.base.box);
	if (wlr_box_empty(&corners_options.base.box)) {
		return;
	}

	float max_radius = fminf(corners_options.base.box.width, corners_options.base.box.height) / 2.f;
	for (int i = 0; i < 4; i++) {
		float radius = options->radii[i];
		corners_options.radii[i] = isfinite(radius) && radius > 0 ?
			fminf(radius, max_radius) : 0;
	}

	pixman_region32_t solid, corners;
	split_rounded_region(&corners_options.base.box, corners_options.radii, options->base.clip,
		&solid, &corners);
	if (pixman_region32_not_empty(&solid)) {
		corners_options.base.clip = &solid;
		wlr_render_pass_add_rect(pass, &corners_options.base);
	}
	if (pixman_region32_not_empty(&corners)) {
		corners_options.base.clip = &corners;
		draw_corners(pass, &corners_options);
	}
	pixman_region32_fini(&corners);
	pixman_region32_fini(&solid);
}
