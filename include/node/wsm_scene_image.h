/* SPDX-License-Identifier: MIT */

/**
 * @file        wsm_scene_image.h
 * @brief       Scene node for displaying images loaded from files.
 * @details     This file defines image scene state and helpers for loading
 *              PNG, JPG, SVG, and XPM files into Cairo surfaces or textures.
 */

#ifndef NODE_WSM_SCENE_IMAGE_H
#define NODE_WSM_SCENE_IMAGE_H

#include "node/wsm_scene_buffer.h"

struct wlr_renderer;
struct wlr_texture;
struct wsm_scene_tree;

typedef struct _cairo_surface cairo_surface_t;

/**
 * @brief Image displayed by a scene buffer node.
 * @details Destroying the buffer node also destroys the image.
 */
struct wsm_scene_image {
	struct wsm_scene_buffer *buffer; /**< Scene buffer node used for rendering and rounded clipping. */

	int width; /**< Image width in logical pixels. */
	int height; /**< Image height in logical pixels. */
	float alpha; /**< Alpha value supplied at creation. */
};

/**
 * @brief Adds an image node to the scene-graph.
 * @details The node may be empty if the image file could not be loaded.
 * @param parent Parent scene tree.
 * @param width Initial destination width in logical pixels, or zero for automatic sizing.
 * @param height Initial destination height in logical pixels, or zero for automatic sizing.
 * @param path Path to the image file.
 * @param alpha Alpha value stored in the image.
 * @return Newly created image node, or NULL on failure to create the node.
 */
struct wsm_scene_image *wsm_scene_image_create(struct wsm_scene_tree *parent,
	int width, int height, char *path, float alpha);

/**
 * @brief Sets the scene buffer opacity.
 * @param node Image node to update.
 * @param alpha New buffer opacity.
 */
void wsm_scene_image_update_alpha(struct wsm_scene_image *node, float alpha);

/**
 * @brief Loads an image file into a Cairo image surface.
 * @param file_path Path to the image file.
 * @return New image surface, or NULL on failure. Release it with cairo_surface_destroy().
 */
cairo_surface_t *create_cairo_surface_frome_file(const char *file_path);

/**
 * @brief Creates a texture from a Cairo image surface.
 * @param renderer Renderer used to create the texture.
 * @param surface Source Cairo image surface.
 * @return New texture, or NULL on failure. Release it with wlr_texture_destroy().
 */
struct wlr_texture *create_texture_from_cairo_surface(struct wlr_renderer *renderer, cairo_surface_t *surface);

/**
 * @brief Loads an image file into a texture.
 * @param renderer Renderer used to create the texture.
 * @param file_path Path to the image file.
 * @return New texture, or NULL on failure. Release it with wlr_texture_destroy().
 */
struct wlr_texture *create_texture_from_file_v1(struct wlr_renderer *renderer, const char *file_path);

/**
 * @brief Loads an image file into the scene buffer.
 * @details The current content is retained if loading fails. Passing the
 *          same path again skips loading.
 * @param node Image node to update.
 * @param file_path Path to the image file.
 */
void wsm_scene_image_load(struct wsm_scene_image *node, const char *file_path);

/**
 * @brief Sets the destination size used to scale the image.
 * @param node Image node to update.
 * @param width Destination width in logical pixels, or zero for the buffer width.
 * @param height Destination height in logical pixels, or zero for the buffer height.
 */
void wsm_scene_image_set_size(struct wsm_scene_image *node, int width, int height);

#endif // NODE_WSM_SCENE_IMAGE_H
