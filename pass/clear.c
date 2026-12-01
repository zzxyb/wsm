/* SPDX-License-Identifier: MIT */

#include "pass/pass.h"

bool wsm_render_pass_add_clear(struct wlr_render_pass *pass,
		const struct wsm_render_clear_options *options) {
	if (pass == NULL || options == NULL) {
		return false;
	}
	const struct wsm_render_pass_impl *impl = wsm_render_pass_get_impl(pass);
	return impl && impl->add_clear && impl->add_clear(pass, options);
}

void wsm_render_clear_options_get_box(const struct wsm_render_clear_options *options,
		const struct wlr_buffer *buffer, struct wlr_box *box) {
	if (wlr_box_empty(&options->box)) {
		*box = (struct wlr_box){
				.width = buffer->width,
				.height = buffer->height,
		};

		return;
	}

	*box = options->box;
}
