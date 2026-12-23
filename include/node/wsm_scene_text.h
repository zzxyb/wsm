/* SPDX-License-Identifier: MIT */

/**
 * @file        wsm_scene_text.h
 * @brief       Scene node for displaying text rendered with Pango and Cairo.
 * @details     This file defines text scene state and helpers for updating
 *              text, colors, width limits, and ellipsizing.
 *
 * @par Upstream:
 *              Uses wlroots buffers and addons; see LICENSE.wlroots in the
 *              project root.
 *
 * @author      YaoBing Xiao
 * @date        2026-12-23
 * @version     v1.0
 * @par Copyright(c):
 *              See LICENSE for wsm copyright and license.
 * @par History:
 *      version: v1.0, YaoBing Xiao, 2026-12-23, initial version\n
 */

#ifndef NODE_WSM_SCENE_TEXT_H
#define NODE_WSM_SCENE_TEXT_H

#include "node/wsm_scene_buffer.h"

#include <stdbool.h>

struct wsm_scene_tree;

struct wsm_desktop_interface;

/**
 * @brief Text displayed by a scene buffer node.
 * @details Destroying the scene buffer node also destroys the text node.
 */
struct wsm_scene_text {
	float color[4]; /**< Foreground RGBA color. */
	float background[4]; /**< Background RGBA color, initially transparent. */

	struct wsm_scene_buffer *base; /**< Scene buffer node used to display the rendered text. */
	int width; /**< Measured text width before applying the width limit, in logical pixels. */
	int max_width; /**< Width limit in logical pixels. Negative values disable the limit. */
	int height; /**< Font height in logical pixels. */
	int baseline; /**< Measured layout baseline in logical pixels. */
	bool pango_markup; /**< Whether to interpret the text as Pango markup. */
	bool ellipsize; /**< Whether to use an end ellipsis for text that exceeds the width limit. */
};

/**
 * @brief Adds a text node to the scene-graph.
 * @details The text is copied. The font interface must remain valid for the
 *          lifetime of the node.
 * @param parent Parent scene tree.
 * @param font Desktop interface providing the font description and metrics.
 * @param text NUL-terminated text to display.
 * @param color Foreground RGBA color.
 * @param pango_markup Whether to interpret the text as Pango markup.
 * @return Newly created text node, or NULL on failure.
 */
struct wsm_scene_text *wsm_scene_text_create(struct wsm_scene_tree *parent,
	struct wsm_desktop_interface *font, char *text, float color[4], bool pango_markup);

/**
 * @brief Tests whether a scene node belongs to a text node.
 * @param node Scene node to check, or NULL.
 * @return True for a text node's scene buffer, false otherwise.
 */
bool wsm_scene_node_is_text(struct wsm_scene_node *node);

/**
 * @brief Retrieves the text node associated with a scene node.
 * @param node Scene node to look up, or NULL.
 * @return Associated text node, or NULL if there is none.
 */
struct wsm_scene_text *wsm_scene_text_from_node(struct wsm_scene_node *node);

/**
 * @brief Renders a backing buffer on demand, including for off-screen nodes.
 * @details Rendering is skipped if a backing buffer already exists or the
 *          width limit is zero.
 * @param node Text node to render.
 */
void wsm_scene_text_ensure_buffer(struct wsm_scene_text *node);

/**
 * @brief Sets the foreground color of the text.
 * @param node Text node to update.
 * @param color New foreground RGBA color.
 */
void wsm_scene_text_set_color(struct wsm_scene_text *node, float color[4]);

/**
 * @brief Replaces the text and recalculates its width and baseline.
 * @param node Text node to update.
 * @param text NUL-terminated replacement text. The node stores a copy.
 */
void wsm_scene_text_set_text(struct wsm_scene_text *node, char *text);

/**
 * @brief Sets the maximum display width of the text.
 * @details Text that exceeds the limit is clipped by default. Enable
 *          ellipsizing to show an ellipsis at the end instead.
 * @param node Text node to update.
 * @param max_width Width limit in logical pixels. A negative value removes
 *                  the limit, and zero hides the text.
 */
void wsm_scene_text_set_max_width(struct wsm_scene_text *node, int max_width);

/**
 * @brief Controls end ellipsizing when text exceeds the width limit.
 * @param node Text node to update.
 * @param enabled Whether to show an ellipsis at the end of overflowing text.
 */
void wsm_scene_text_set_ellipsize(struct wsm_scene_text *node, bool enabled);

/**
 * @brief Sets the background color of the text.
 * @param node Text node to update.
 * @param background New background RGBA color.
 */
void wsm_scene_text_set_background(struct wsm_scene_text *node, float background[4]);

#endif // NODE_WSM_SCENE_TEXT_H
