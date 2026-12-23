#include "node/wsm_scene_text.h"
#include "scene/wsm_scene_output.h"
#include "util/wsm_log.h"
#include "util/wsm_cairo.h"
#include "util/wsm_pango.h"
#include "util/wsm_desktop.h"

#include <math.h>
#include <stdlib.h>
#include <drm_fourcc.h>

#include <wayland-server-core.h>

#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_buffer.h>
#include <wlr/interfaces/wlr_buffer.h>

struct cairo_buffer {
	struct wlr_buffer base;
	cairo_surface_t *surface;
	cairo_t *cairo;
};

static void cairo_buffer_handle_destroy(struct wlr_buffer *wlr_buffer) {
	struct cairo_buffer *buffer = wl_container_of(wlr_buffer, buffer, base);

	cairo_surface_destroy(buffer->surface);
	cairo_destroy(buffer->cairo);
	free(buffer);
}

static bool cairo_buffer_handle_begin_data_ptr_access(struct wlr_buffer *wlr_buffer,
		uint32_t flags, void **data, uint32_t *format, size_t *stride) {
	struct cairo_buffer *buffer = wl_container_of(wlr_buffer, buffer, base);
	*data = cairo_image_surface_get_data(buffer->surface);
	*stride = cairo_image_surface_get_stride(buffer->surface);
	*format = DRM_FORMAT_ARGB8888;
	return true;
}

static void cairo_buffer_handle_end_data_ptr_access(struct wlr_buffer *wlr_buffer) {
}

static const struct wlr_buffer_impl cairo_buffer_impl = {
	.destroy = cairo_buffer_handle_destroy,
	.begin_data_ptr_access = cairo_buffer_handle_begin_data_ptr_access,
	.end_data_ptr_access = cairo_buffer_handle_end_data_ptr_access,
};

struct text_buffer {
	struct wsm_desktop_interface *interface;
	char *text;
	struct wsm_scene_text props;

	bool visible;
	float scale;
	enum wl_output_subpixel subpixel;

	struct wl_listener outputs_update;
	struct wlr_addon addon;
};

static int get_text_width(struct wsm_scene_text *props) {
	int width = props->width;
	if (props->max_width >= 0) {
		width = MIN(width, props->max_width);
	}
	return MAX(width, 0);
}

static void update_source_box(struct text_buffer *buffer) {
	struct wsm_scene_text *props = &buffer->props;
	struct wlr_fbox source_box = {
		.x = 0,
		.y = 0,
		.width = ceil(get_text_width(props) * buffer->scale),
		.height = ceil(props->height * buffer->scale),
	};

	wsm_scene_buffer_set_source_box(buffer->props.base, &source_box);
}

static void render_backing_buffer(struct text_buffer *buffer) {
	if (!buffer->visible) {
		return;
	}

	if (buffer->props.max_width == 0) {
		wsm_scene_buffer_set_buffer(buffer->props.base, NULL);
		return;
	}

	float scale = buffer->scale;
	int width = ceil(get_text_width(&buffer->props) * scale);
	int height = ceil(buffer->props.height * scale);
	float *color = (float *)&buffer->props.color;
	float *background = (float *)&buffer->props.background;
	PangoContext *pango = NULL;
	cairo_font_options_t *fo = cairo_font_options_create();
	cairo_font_options_set_hint_style(fo, CAIRO_HINT_STYLE_SLIGHT);
	enum wl_output_subpixel subpixel = buffer->subpixel;
	if (subpixel == WL_OUTPUT_SUBPIXEL_NONE || subpixel == WL_OUTPUT_SUBPIXEL_UNKNOWN) {
		cairo_font_options_set_antialias(fo, CAIRO_ANTIALIAS_GRAY);
	} else {
		cairo_font_options_set_antialias(fo, CAIRO_ANTIALIAS_SUBPIXEL);
		cairo_font_options_set_subpixel_order(fo, to_cairo_subpixel_order(subpixel));
	}

	cairo_surface_t *surface = cairo_image_surface_create(
		CAIRO_FORMAT_ARGB32, width, height);
	cairo_status_t status = cairo_surface_status(surface);
	if (status != CAIRO_STATUS_SUCCESS) {
		wsm_log(WSM_ERROR, "cairo_image_surface_create failed: %s",
			cairo_status_to_string(status));
		goto err;
	}

	struct cairo_buffer *cairo_buffer = calloc(1, sizeof(*cairo_buffer));
	if (!cairo_buffer) {
		wsm_log(WSM_ERROR, "Could not create cairo_buffer: allocation failed!");
		goto err;
	}

	cairo_t *cairo = cairo_create(surface);
	if (!cairo) {
		wsm_log(WSM_ERROR, "cairo_create failed");
		free(cairo_buffer);
		goto err;
	}

	cairo_set_antialias(cairo, CAIRO_ANTIALIAS_BEST);
	cairo_set_font_options(cairo, fo);
	pango = pango_cairo_create_context(cairo);
	cairo_set_source_rgba(cairo, background[0], background[1], background[2], background[3]);
	cairo_rectangle(cairo, 0, 0, width, height);
	cairo_fill(cairo);
	cairo_set_source_rgba(cairo, color[0], color[1], color[2], color[3]);
	cairo_move_to(cairo, 0, (buffer->interface->font_baseline - buffer->props.baseline) * scale);
	if (buffer->props.ellipsize && buffer->props.max_width >= 0) {
		PangoLayout *layout = get_pango_layout(cairo,
			buffer->interface->font_description,
			buffer->text, scale, buffer->props.pango_markup);
		pango_layout_set_width(layout,
			buffer->props.max_width * scale * PANGO_SCALE);
		pango_layout_set_ellipsize(layout, PANGO_ELLIPSIZE_END);
		pango_cairo_update_layout(cairo, layout);
		pango_cairo_show_layout(cairo, layout);
		g_object_unref(layout);
	} else {
		render_text(cairo, buffer->interface->font_description,
			scale, buffer->props.pango_markup, "%s", buffer->text);
	}
	cairo_surface_flush(surface);

	wlr_buffer_init(&cairo_buffer->base, &cairo_buffer_impl, width, height);
	cairo_buffer->surface = surface;
	cairo_buffer->cairo = cairo;

	wsm_scene_buffer_set_buffer(buffer->props.base, &cairo_buffer->base);
	wlr_buffer_drop(&cairo_buffer->base);
	update_source_box(buffer);

	pixman_region32_t opaque;
	pixman_region32_init(&opaque);
	if (background[3] == 1) {
		pixman_region32_union_rect(&opaque, &opaque, 0, 0,
			buffer->props.width, buffer->props.height);
	}
	wsm_scene_buffer_set_opaque_region(buffer->props.base, &opaque);
	pixman_region32_fini(&opaque);

err:
	if (pango) g_object_unref(pango);
	cairo_font_options_destroy(fo);
}

static void handle_outputs_update(struct wl_listener *listener, void *data) {
	struct text_buffer *buffer = wl_container_of(listener, buffer, outputs_update);
	struct wsm_scene_outputs_update_event *event = data;

	float scale = 0;
	enum wl_output_subpixel subpixel = WL_OUTPUT_SUBPIXEL_UNKNOWN;

	for (size_t i = 0; i < event->size; i++) {
		struct wsm_scene_output *output = event->active[i];
		if (subpixel == WL_OUTPUT_SUBPIXEL_UNKNOWN) {
			subpixel = output->output->subpixel;
		} else if (subpixel != output->output->subpixel) {
			subpixel = WL_OUTPUT_SUBPIXEL_NONE;
		}

		if (scale != 0 && scale != output->output->scale) {
			subpixel = WL_OUTPUT_SUBPIXEL_NONE;
		}

		if (scale < output->output->scale) {
			scale = output->output->scale;
		}
	}

	buffer->visible = event->size > 0;

	if (scale != buffer->scale || subpixel != buffer->subpixel) {
		buffer->scale = scale;
		buffer->subpixel = subpixel;
		render_backing_buffer(buffer);
	}
}

static void text_addon_destroy(struct wlr_addon *addon) {
	struct text_buffer *buffer = wl_container_of(addon, buffer, addon);

	wl_list_remove(&buffer->outputs_update.link);
	wlr_addon_finish(addon);

	free(buffer->text);
	free(buffer);
}

static const struct wlr_addon_interface text_addon_impl = {
	.name = "wsm_scene_text",
	.destroy = text_addon_destroy,
};

static struct wlr_addon *find_text_addon(struct wsm_scene_node *node) {
	if (node == NULL) {
		return NULL;
	}

	return wlr_addon_find(&node->addons, node, &text_addon_impl);
}

bool wsm_scene_node_is_text(struct wsm_scene_node *node) {
	return find_text_addon(node) != NULL;
}

struct wsm_scene_text *wsm_scene_text_from_node(struct wsm_scene_node *node) {
	struct wlr_addon *addon = find_text_addon(node);
	if (addon == NULL) {
		return NULL;
	}

	struct text_buffer *buffer = wl_container_of(addon, buffer, addon);
	return &buffer->props;
}

static void text_calc_size(struct text_buffer *buffer) {
	struct wsm_scene_text *props = &buffer->props;
	cairo_t *c = cairo_create(NULL);
	if (!c) {
		wsm_log(WSM_ERROR, "cairo_t allocation failed");
		return;
	}

	cairo_set_antialias(c, CAIRO_ANTIALIAS_BEST);
	get_text_size(c, buffer->interface->font_description, &props->width, NULL,
		&props->baseline, 1, props->pango_markup, "%s", buffer->text);
	cairo_destroy(c);

	wsm_scene_buffer_set_dest_size(buffer->props.base,
		get_text_width(props), props->height);
}

struct wsm_scene_text *wsm_scene_text_create(struct wsm_scene_tree *parent,
		struct wsm_desktop_interface *font,
		char *text, float color[4], bool pango_markup) {
	struct text_buffer *buffer = calloc(1, sizeof(*buffer));
	if (!buffer) {
		wsm_log(WSM_ERROR, "Could not create text_buffer: allocation failed!");
		return NULL;
	}

	struct wsm_scene_buffer *node = wsm_scene_buffer_create(parent, NULL);
	if (!node) {
		wsm_log(WSM_ERROR, "Could not create wlr_scene_buffer: allocation failed!");
		free(buffer);
		return NULL;
	}

	buffer->props.base = node;
	buffer->props.max_width = -1;
	buffer->text = strdup(text);
	buffer->scale = 1;
	if (!buffer->text) {
		free(buffer);
		wsm_scene_node_destroy(&node->node);
		return NULL;
	}

	buffer->props.height = font->font_height;
	buffer->props.pango_markup = pango_markup;
	buffer->interface = font;
	memcpy(&buffer->props.color, color, sizeof(*color) * 4);

	buffer->outputs_update.notify = handle_outputs_update;
	wl_signal_add(&node->events.outputs_update, &buffer->outputs_update);
	wlr_addon_init(&buffer->addon, &node->node.addons, &node->node,
		&text_addon_impl);

	text_calc_size(buffer);

	return &buffer->props;
}

void wsm_scene_text_ensure_buffer(struct wsm_scene_text *node) {
	struct text_buffer *buffer = wl_container_of(node, buffer, props);
	if (buffer->props.base->buffer != NULL) {
		return;
	}

	bool visible = buffer->visible;
	buffer->visible = true;
	render_backing_buffer(buffer);
	buffer->visible = visible;
}

void wsm_scene_text_set_color(struct wsm_scene_text *node, float color[4]) {
	if (memcmp(&node->color, color, sizeof(*color) * 4) == 0) {
		return;
	}

	memcpy(&node->color, color, sizeof(*color) * 4);
	struct text_buffer *buffer = wl_container_of(node, buffer, props);

	render_backing_buffer(buffer);
}

void wsm_scene_text_set_text(struct wsm_scene_text *node, char *text) {
	struct text_buffer *buffer = wl_container_of(node, buffer, props);
	if (strcmp(buffer->text, text) == 0) {
		return;
	}

	char *new_text = strdup(text);
	if (!new_text) {
		return;
	}

	free(buffer->text);
	buffer->text = new_text;

	text_calc_size(buffer);
	render_backing_buffer(buffer);
}

void wsm_scene_text_set_max_width(struct wsm_scene_text *node, int max_width) {
	struct text_buffer *buffer = wl_container_of(node, buffer, props);
	if (max_width == buffer->props.max_width) {
		return;
	}
	buffer->props.max_width = max_width;
	wsm_scene_buffer_set_dest_size(buffer->props.base,
		get_text_width(&buffer->props), buffer->props.height);
	update_source_box(buffer);
	render_backing_buffer(buffer);
}

void wsm_scene_text_set_ellipsize(struct wsm_scene_text *node, bool enabled) {
	if (node->ellipsize == enabled) {
		return;
	}
	node->ellipsize = enabled;
	struct text_buffer *buffer = wl_container_of(node, buffer, props);
	render_backing_buffer(buffer);
}

void wsm_scene_text_set_background(struct wsm_scene_text *node, float background[4]) {
	struct text_buffer *buffer = wl_container_of(node, buffer, props);
	if (memcmp(&node->background, background, sizeof(*background) * 4) == 0) {
		return;
	}
	memcpy(&node->background, background, sizeof(*background) * 4);
	render_backing_buffer(buffer);
}
