#include "pass/vulkan/rect.h"
#include "pass/vulkan/pass.h"
#include "../rounded.h"
#include "renderer/vulkan/renderer.h"
#include "buffer/vulkan/buffer.h"
#include "util/wsm_matrix.h"

#include <math.h>
#include <string.h>

static void draw_corners(struct wlr_render_pass *target,
		const struct wsm_render_round_rect_options *options) {
	struct wsm_vk_render_pass *pass = wsm_vk_render_pass_from_render_pass(target);
	const struct wlr_box *box = &options->base.box;
	pixman_region32_t clip;
	pixman_region32_init(&clip);
	pixman_region32_intersect_rect(&clip, options->base.clip, 0, 0,
		pass->render_buffer->wlr_buffer->width, pass->render_buffer->wlr_buffer->height);
	int count;
	const pixman_box32_t *rects = pixman_region32_rectangles(&clip, &count);
	if (count == 0) {
		pixman_region32_fini(&clip);
		return;
	}

	struct wsm_vk_pipeline *pipe = setup_get_or_create_pipeline(pass->render_setup,
		&(struct wsm_vk_pipeline_key){.source = WLR_VK_SHADER_SOURCE_ROUNDED_RECT});
	if (!pipe) {
		goto fail;
	}

	const VkDeviceSize instance_size = 4 * sizeof(float);
	struct wsm_vk_buffer_span span = vulkan_get_stage_span(pass->renderer,
		count * instance_size, 16);
	if (!span.buffer) {
		goto fail;
	}

	float *instance_data = (float *)((char *)span.buffer->cpu_mapping + span.offset);
	for (int i = 0; i < count; i++) {
		const pixman_box32_t *rect = &rects[i];
		render_pass_mark_box_updated(pass, rect);
		instance_data[i * 4 + 0] = (float)(rect->x1 - box->x) / box->width;
		instance_data[i * 4 + 1] = (float)(rect->y1 - box->y) / box->height;
		instance_data[i * 4 + 2] = (float)(rect->x2 - rect->x1) / box->width;
		instance_data[i * 4 + 3] = (float)(rect->y2 - rect->y1) / box->height;
	}

	float identity[9], matrix[9];
	wlr_matrix_identity(identity);
	wlr_matrix_project_box(matrix, box, WL_OUTPUT_TRANSFORM_NORMAL, identity);
	wlr_matrix_multiply(matrix, pass->projection, matrix);
	struct wsm_vk_vert_pcr_data vert = {.uv_size = {1, 1}};
	memcpy(vert.proj_packed, matrix, sizeof(vert.proj_packed));
	float alpha = options->base.color.a;
	struct {
		float color[4], radius[4], size[2], smoothness;
	} frag = {
		.color = {
			color_to_linear_premult(options->base.color.r, alpha),
			color_to_linear_premult(options->base.color.g, alpha),
			color_to_linear_premult(options->base.color.b, alpha),
			alpha,
		},
		.radius = {options->radii[0], options->radii[1], options->radii[2], options->radii[3]},
		.size = {box->width, box->height},
		.smoothness = options->corner_smoothness > 0 ? fmaxf(1, options->corner_smoothness) : 4,
	};
	VkCommandBuffer cb = pass->command_buffer->vk;
	if (pass->bound_pipeline != pipe->vk) {
		vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe->vk);
		pass->bound_pipeline = pipe->vk;
	}
	vkCmdPushConstants(cb, pipe->layout->vk, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(vert), &vert);
	vkCmdPushConstants(cb, pipe->layout->vk, VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(vert), sizeof(frag), &frag);
	vkCmdBindVertexBuffers(cb, 0, 1, &span.buffer->buffer, &span.offset);
	vkCmdDraw(cb, 4, count, 0, 0);
	pixman_region32_fini(&clip);
	return;

fail:
	pass->failed = true;
	pixman_region32_fini(&clip);
}

void wsm_vk_render_pass_add_round_rect(struct wlr_render_pass *wlr_pass,
		const struct wsm_render_round_rect_options *options) {
	struct wsm_vk_render_pass *pass = wsm_vk_render_pass_from_render_pass(wlr_pass);
	wsm_render_pass_draw_round_rect(wlr_pass, pass->render_buffer->wlr_buffer, options, draw_corners);
}
