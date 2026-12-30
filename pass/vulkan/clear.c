/* SPDX-License-Identifier: MIT */

#include "pass/vulkan/clear.h"
#include "pass/vulkan/pass.h"
#include "buffer/vulkan/buffer.h"
#include "renderer/vulkan/renderer.h"

#include <math.h>

bool wsm_vk_render_pass_add_clear(struct wlr_render_pass *target,
		const struct wsm_render_clear_options *options) {
	struct wsm_vk_render_pass *pass = wsm_vk_render_pass_from_render_pass(target);
	struct wlr_buffer *buffer = pass->render_buffer->wlr_buffer;
	VkCommandBuffer cb = pass->command_buffer->vk;

	struct wlr_box box;
	wsm_render_clear_options_get_box(options, buffer, &box);

	pixman_region32_t clip;
	if (options->clip) {
		pixman_region32_init(&clip);
		pixman_region32_intersect_rect(&clip, options->clip,
			box.x, box.y, box.width, box.height);
	} else {
		pixman_region32_init_rect(&clip,
			box.x, box.y, box.width, box.height);
	}

	int clip_rects_len;
	const pixman_box32_t *clip_rects = pixman_region32_rectangles(&clip, &clip_rects_len);
	if (clip_rects_len == 0) {
		pixman_region32_fini(&clip);
		return true;
	}

	VkClearAttachment clear_att = {
		.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
		.colorAttachment = 0,
		.clearValue.color.float32 = {
			options->color.r,
			options->color.g,
			options->color.b,
			options->color.a,
		},
	};
	VkClearRect clear_rect = {
		.layerCount = 1,
	};
	for (int i = 0; i < clip_rects_len; i++) {
		const pixman_box32_t *rect = &clip_rects[i];
		render_pass_mark_box_updated(pass, rect);
		convert_pixman_box_to_vk_rect(rect, &clear_rect.rect);
		vkCmdClearAttachments(cb, 1, &clear_att, 1, &clear_rect);
	}

	pixman_region32_fini(&clip);

	return true;
}
