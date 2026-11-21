#ifdef GL_OES_standard_derivatives
#extension GL_OES_standard_derivatives : enable
#define HAS_DERIVATIVES 1
#endif

#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#else
precision mediump float;
#endif

varying vec2 v_texcoord;
uniform vec4 color;
/* top_left, top_right, bottom_left, bottom_right corner radii in pixels */
uniform vec4 radius;
/* rectangle dimensions in pixels */
uniform vec2 size;
/* superellipse exponent for smoother, Apple-style rounded rectangles */
uniform float corner_smoothness;

/* Select the per-corner radius for p's quadrant without dynamic branching. */
float cornerRadius(vec2 p, vec4 r) {
	vec2 quadrant = step(vec2(0.0), p);
	float top = mix(r.x, r.y, quadrant.x);
	float bottom = mix(r.z, r.w, quadrant.x);
	return mix(top, bottom, quadrant.y);
}

float cornerAxisAAPinch(vec2 q, float rad) {
	vec2 dir = abs(q) / max(rad, 0.0001);
	float axis = 1.0 - min(dir.x, dir.y);
	return mix(1.0, 0.55, smoothstep(0.55, 0.98, axis));
}

void main() {
	vec2 half_size = size * 0.5;
	/* Convert UV [0,1] → pixel-space coordinates relative to rectangle centre */
	vec2 p = (v_texcoord - 0.5) * size;

	float rad = cornerRadius(p, radius);
	vec2 q = abs(p) - half_size + rad;
	vec2 outside = max(q, 0.0);
	float n = corner_smoothness;
	float dist = pow(pow(outside.x, n) + pow(outside.y, n), 1.0 / n) - rad
		+ min(max(q.x, q.y), 0.0);

#ifdef HAS_DERIVATIVES
	/* Keep the AA ramp in screen pixels, including transformed/scaled outputs. */
	float aa = max(fwidth(dist), 1.0);
#else
	float aa = 1.0;
#endif
	aa *= cornerAxisAAPinch(q, rad);
	/* Fade into full coverage where the corner joins the ordinary rect. */
	float corner = smoothstep(0.0, 1.0, min(q.x, q.y));
	float alpha = 1.0 - corner * smoothstep(-aa, aa, dist);

	/* color is premultiplied; scale all channels by the AA factor */
	gl_FragColor = color * alpha;
}
