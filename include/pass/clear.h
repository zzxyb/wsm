/* SPDX-License-Identifier: MIT */

/**
 * @file        clear.h
 * @brief       Shared render pass clear interface.
 * @details     Defines opaque RGB clear options, backend dispatch, and
 *              a helper for computing the destination region.
 * @author      YaoBing Xiao
 * @date        2026-11-30
 * @version     v1.0
 * @par Copyright(c):
 *              See LICENSE for wsm copyright and license.
 * @par History:
 *      version: v1.0, YaoBing Xiao, 2026-11-30, initial version\n
 */

#ifndef PASS_CLEAR_H
#define PASS_CLEAR_H

#include <wlr/render/pass.h>

/**
 * @brief Opaque sRGB clear color with components in [0, 1].
 */
struct wlr_clear_color {
	float r, g, b; /**< Red, green, and blue components, respectively. */
};

/**
 * @brief Destination and color for one opaque clear operation.
 */
struct wsm_render_clear_options {
	struct wlr_box box; /**< Buffer-coordinate rectangle. An empty box selects the full target. */
	struct wlr_clear_color color; /**< Opaque source color. */
	const pixman_region32_t *clip; /**< Borrowed buffer-coordinate clip region, or NULL. */
};

/**
 * @brief Replaces a region of the render target with an opaque RGB color.
 * @param pass Active wsm render pass.
 * @param options Destination geometry, color, and optional clipping.
 * @return true on success, including an empty region. Returns false for NULL
 *         arguments, an absent backend callback, or a backend failure.
 */
bool wsm_render_pass_add_clear(struct wlr_render_pass *pass,
	const struct wsm_render_clear_options *options);

/**
 * @brief Gets the destination rectangle in buffer coordinates.
 * @details An empty destination rectangle selects the full buffer.
 * @param options Clear options containing the destination rectangle.
 * @param buffer Target buffer supplying the default dimensions.
 * @param box Output destination rectangle.
 */
void wsm_render_clear_options_get_box(const struct wsm_render_clear_options *options,
	const struct wlr_buffer *buffer, struct wlr_box *box);

#endif
