/**
 * @file        rect.h
 * @brief       Rounded rectangle render pass API.
 * @details     This file defines the rendering options and dispatch helper for
 *              rounded rectangles on wsm GLES2 and Pixman render passes.
 * @author      YaoBing Xiao
 * @date        2026-10-21
 * @version     v1.0
 * @par Copyright(c):
 * @par History:
 *      version: v1.0, YaoBing Xiao, 2026-10-21, initial version\n
 */

#ifndef PASS_RECT_H
#define PASS_RECT_H

#include <pixman.h>
#include <wlr/render/pass.h>
#include <wlr/util/box.h>

/**
 * @brief Options for drawing one rounded rectangle.
 */
struct wsm_render_round_rect_options {
	struct wlr_render_rect_options base; /**< Standard rectangle drawing options. */
	float radii[4]; /**< Top-left, top-right, bottom-left, bottom-right radii in buffer pixels. */
	float corner_smoothness; /**< Superellipse exponent; zero selects the default of 4. */
};

/**
 * @brief Adds a rounded rectangle to an active render pass.
 * @param pass Destination render pass.
 * @param options Rectangle geometry, color, radii, and clipping options.
 * @return true when the pass supports drawing the rectangle, false otherwise.
 */
bool wsm_render_pass_add_round_rect(struct wlr_render_pass *pass,
	const struct wsm_render_round_rect_options *options);

/**
 * @brief Gets the rounded rectangle destination in buffer coordinates.
 * @param options Rounded rectangle options. An empty box selects the full buffer.
 * @param buffer Target buffer supplying the default dimensions.
 * @param box Output destination rectangle.
 */
void wsm_render_round_rect_options_get_box(const struct wsm_render_round_rect_options *options,
	const struct wlr_buffer *buffer, struct wlr_box *box);

#endif // PASS_RECT_H
