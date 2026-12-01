/* SPDX-License-Identifier: MIT */

/**
 * @file        clear.h
 * @brief       Pixman render pass clear callback.
 * @details     Replaces destination pixels with a solid fill using
 *              pixman_image_composite32() and PIXMAN_OP_SRC.
 * @author      YaoBing Xiao
 * @date        2026-11-30
 * @version     v1.0
 * @par Copyright(c):
 *              See LICENSE for wsm copyright and license.
 * @par History:
 *      version: v1.0, YaoBing Xiao, 2026-11-30, initial version\n
 */

#ifndef PASS_PIXMAN_CLEAR_H
#define PASS_PIXMAN_CLEAR_H

#include "pass/clear.h"

/**
 * @brief Replaces pixels in a Pixman render target with an opaque RGB color.
 * @param pass Active wsm Pixman render pass.
 * @param options Destination geometry, color, and optional clipping.
 * @return true on success, including an empty region, or false on failure.
 */
bool wsm_pixman_render_pass_add_clear(struct wlr_render_pass *pass,
	const struct wsm_render_clear_options *options);

#endif
