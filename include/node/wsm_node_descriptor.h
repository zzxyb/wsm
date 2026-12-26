/* SPDX-License-Identifier: MIT */

/**
 * @file        wsm_node_descriptor.h
 * @brief       Typed descriptors for scene nodes.
 * @details     This file defines descriptor types and helpers for attaching,
 *              looking up, and removing user data on scene nodes.
 *
 * @author      YaoBing Xiao
 * @date        2026-12-26
 * @version     v1.0
 * @par Copyright(c):
 *              See LICENSE in the project root for copyright and license.
 * @par History:
 *      version: v1.0, YaoBing Xiao, 2026-12-26, initial version\n
 */

#ifndef NODE_WSM_NODE_DESCRIPTOR_H
#define NODE_WSM_NODE_DESCRIPTOR_H

#include <stdbool.h>

struct wsm_scene_node;

/**
 * @brief Descriptor types used to identify data attached to a scene node.
 */
enum wsm_scene_descriptor_type {
	WSM_SCENE_DESC_BUFFER_TIMER, /**< Buffer timer. */
	WSM_SCENE_DESC_NON_INTERACTIVE, /**< Marker for a non-interactive node. */
	WSM_SCENE_DESC_CONTAINER, /**< Container. */
	WSM_SCENE_DESC_WINDOW, /**< Window. */
	WSM_SCENE_DESC_LAYER_SHELL, /**< Layer-shell surface. */
	WSM_SCENE_DESC_XWAYLAND_UNMANAGED, /**< Unmanaged Xwayland surface. */
	WSM_SCENE_DESC_POPUP, /**< Popup. */
	WSM_SCENE_DESC_DRAG_ICON, /**< Drag icon. */
	WSM_SCENE_DESC_BUTTON, /**< Button. */
};

/**
 * @brief Attach a descriptor to a scene node.
 * @param node Scene node to receive the descriptor.
 * @param type Descriptor type, which must be unused on this node.
 * @param data User data whose ownership stays with the caller.
 * @return true on success, false if allocation fails.
 */
bool wsm_scene_descriptor_assign(struct wsm_scene_node *node,
	enum wsm_scene_descriptor_type type, void *data);

/**
 * @brief Look up descriptor data by type.
 * @param node Scene node to search.
 * @param type Descriptor type to look up.
 * @return The stored data pointer, or NULL if the descriptor is absent.
 */
void *wsm_scene_descriptor_try_get(struct wsm_scene_node *node,
	enum wsm_scene_descriptor_type type);

/**
 * @brief Remove a descriptor if present, leaving its data untouched.
 * @param node Scene node holding the descriptor.
 * @param type Descriptor type to remove.
 */
void wsm_scene_descriptor_destroy(struct wsm_scene_node *node,
	enum wsm_scene_descriptor_type type);

#endif // NODE_WSM_NODE_DESCRIPTOR_H
