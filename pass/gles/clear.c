/* SPDX-License-Identifier: MIT */

#include "pass/gles/clear.h"
#include "pass/gles/pass.h"
#include "renderer/gles/renderer.h"

#include <GLES2/gl2.h>

bool wsm_gles2_render_pass_add_clear(struct wlr_render_pass *target,
		const struct wsm_render_clear_options *options) {
	pixman_region32_t region;
	struct wlr_box box;
	struct wsm_gles2_render_pass *pass = wlr_gles2_render_pass_from_render_pass(target);
	struct wlr_buffer *buffer = pass->buffer->base;
	struct wlr_buffer *wlr_buffer = pass->buffer->base;

	wsm_render_clear_options_get_box(options, wlr_buffer, &box);

	pixman_region32_init_rect(&region, box.x, box.y, box.width, box.height);
	if (options->clip != NULL) {
		pixman_region32_intersect(&region, &region, options->clip);
	}

	int count;
	const pixman_box32_t *boxes = pixman_region32_rectangles(&region, &count);
	if (count > 0) {
		struct wsm_gles2_renderer *renderer = pass->buffer->renderer;
		wsm_gles2_push_debug(renderer);
		glClearColor(options->color.r, options->color.g, options->color.b, options->color.a);
		if (count == 1 && boxes[0].x1 == 0 && boxes[0].y1 == 0 &&
				boxes[0].x2 == buffer->width && boxes[0].y2 == buffer->height) {
			glClear(GL_COLOR_BUFFER_BIT);
		} else {
			/* The pass projection maps buffer coordinates directly to framebuffer pixels. */
			glEnable(GL_SCISSOR_TEST);
			for (int i = 0; i < count; i++) {
				const pixman_box32_t *box = &boxes[i];
				glScissor(box->x1, box->y1, box->x2 - box->x1, box->y2 - box->y1);
				glClear(GL_COLOR_BUFFER_BIT);
			}
			glDisable(GL_SCISSOR_TEST);
		}
		wsm_gles2_pop_debug(renderer);
	}

	pixman_region32_fini(&region);

	return true;
}
