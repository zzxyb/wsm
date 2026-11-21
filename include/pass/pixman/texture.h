/**
 * @file        texture.h
 * @brief       Pixman rounded texture render pass.
 * @details     Declares texture drawing with destination-space corner radii
 *              on the active Pixman render pass.
 * @author      YaoBing Xiao
 * @date        2026-11-02
 * @version     v1.0
 * @par Copyright(c):
 * @par History:
 *      version: v1.0, YaoBing Xiao, 2026-11-02, initial version\n
 */
#ifndef PASS_PIXMAN_TEXTURE_H
#define PASS_PIXMAN_TEXTURE_H

#include "pass/texture.h"

/**
 * @brief Draws a texture using the dedicated rounded clipping pass.
 * @param pass Active Pixman render pass.
 * @param options Standard texture drawing options and destination-space corner radii.
 */
void wsm_pixman_render_pass_add_round_texture(struct wlr_render_pass *pass,
	const struct wsm_render_round_texture_options *options);

#endif // PASS_PIXMAN_TEXTURE_H
