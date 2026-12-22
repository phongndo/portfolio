#version 300 es

// A three-dimensional slice of a four-dimensional surface, the zero set of
//   F(x, y, z, w) = G(x, y, z) cos w + P(x, y, z) sin w,
// where G is Schoen's gyroid, sin x cos y + sin y cos z + sin z cos x, and P
// is Schwarz's P surface, cos x + cos y + cos z, scaled to the same range.
// The slice moves through the fourth dimension, tilted so that different parts
// of it sit at different w, and the surface turns from one shape into the
// other in waves across it. It is drawn as a thin sheet cut to a sphere that
// holds still, unless the visitor turns it.

precision highp float;

layout(std140) uniform Scene {
  vec4 orientation;
  vec2 resolution;
  vec2 center;
  float focal;
  float time;
  float scroll;
  float text_edge;
  float narrow;
};

flat in vec3 eye;
flat in vec3 key_light;
flat in vec3 back_light;
flat in mat3x4 slice;
flat in vec4 origin;
in vec3 ray;

out vec4 color;

const float frequency = 5.6;
// Half the sheet's thickness, in units of F.
const float sheet = 0.11;
// How near the sheet, in units of F, counts as on it.
const float contact = 0.004;
// F's second derivative in any direction is at most 1 + sqrt(13) / 2, so along
// a ray it is at most this.
const float curvature = 2.803 * frequency * frequency;
const int march_steps = 64;

// How far F is from the sheet at a point in four dimensions.
float gap(vec4 at) {
  vec4 s = sin(at);
  vec4 c = cos(at);
  return abs(dot(s.xyz, c.yzx) * c.w + 0.5 * (c.x + c.y + c.z) * s.w) - sheet;
}

// The same, with the direction in which it grows.
float gap(vec4 at, out vec4 gradient) {
  vec4 s = sin(at);
  vec4 c = cos(at);
  float gyroid = dot(s.xyz, c.yzx);
  float schwarz = 0.5 * (c.x + c.y + c.z);
  float field = gyroid * c.w + schwarz * s.w;
  gradient = sign(field) * vec4((c.xyz * c.yzx - s.zxy * s.xyz) * c.w - 0.5 * s.xyz * s.w,
                                schwarz * c.w - gyroid * s.w);
  return abs(field) - sheet;
}

// F's gradient is bounded, so this fraction of its distance from the sheet is
// a bound on the distance in space.
float reach(float gap) {
  return 0.4 / frequency * gap;
}

// The studio around the sculpture, as a polished surface reflects it: a broad
// light overhead, a long thin one that traces every curve, and a dim glow from
// below on the other side.
float studio(vec3 direction) {
  float height = dot(direction, key_light);
  float across = dot(direction, back_light) / 0.11;
  float overhead = smoothstep(0.35, 1.0, height);
  float strip = exp(-across * across) * smoothstep(-0.7, 0.7, height);
  float below = smoothstep(0.1, 1.0, -height);
  return 0.9 * overhead * overhead + 1.1 * strip + 0.45 * below;
}

// The light that comes back from a point on the sculpture that far along a ray
// and that deep inside the sphere, given its normal.
float shade(vec3 direction, float along, float depth, vec3 normal) {
  normal = faceforward(normal, direction, normal);

  // Occlusion: how open the space is just off the surface.
  vec3 point = eye + direction * along;
  vec4 at = origin + slice * (direction * along);
  vec4 rise = slice * normal;
  float occlusion = 0.0;
  for (float offset = 0.03; offset < 0.13; offset += 0.03) {
    float open = max(reach(gap(at + rise * offset)), length(point + normal * offset) - 1.0);
    occlusion += max(offset - open, 0.0) / offset;
  }
  float openness = clamp(1.0 - 0.34 * occlusion, 0.0, 1.0);

  float diffuse = max(dot(normal, key_light), 0.0);
  float glancing = pow(1.0 - max(dot(normal, -direction), 0.0), 3.0);
  float rim = glancing * (0.35 + 0.65 * max(dot(normal, back_light) + 0.4, 0.0));
  float gloss = (0.20 + 0.80 * glancing) * studio(reflect(direction, normal));
  // Surfaces deeper inside the sphere sit in shadow.
  float lit = 0.22 + 0.78 * exp(-1.2 * depth);
  float light = lit * (0.014 + 0.28 * diffuse * diffuse + openness * gloss) + 0.26 * rim;
  // The brightest highlights ease off instead of clipping.
  return 0.8 * (1.0 - exp(-1.6 * openness * light));
}

// The light from where a ray meets the sculpture, given the gap's gradient there.
float shade_at(float along, float entry, vec3 direction, vec4 gradient) {
  // Where the ray enters the sphere, it meets the face the sphere cuts.
  vec3 normal = along == entry ? eye + direction * along : gradient * slice;
  return shade(direction, along, along - entry, normalize(normal));
}

// The light a ray brings back from the sculpture, given where along it the ray
// enters and leaves the sphere.
float trace(vec3 direction, float entry, float exit) {
  // A ray through the slice is a line in four dimensions.
  vec4 heading = slice * direction;
  float pixel = 2.0 / (resolution.y * focal);

  // Where the ray first grazes an edge, the edge covers part of the pixel, and
  // whatever the ray hits behind it shows through the rest.
  float edge_cover = 0.0;
  float edge_along;
  vec4 edge_gradient;

  // The gap's slope is known and its curvature is bounded, so it stays
  // positive at least up to the root of a parabola. Stepping to that root never
  // crosses the sheet, crosses open space in a few strides, and closes in on
  // the sheet as fast as Newton's method.
  float along = entry;
  vec4 gradient;
  bool hit = false;
  bool nearing = true;
  for (int index = 0; index < march_steps && along <= exit; ++index) {
    float open = gap(origin + heading * along, gradient);
    if (open < contact) {
      hit = true;
      break;
    }
    float slope = dot(gradient, heading);
    if (edge_cover == 0.0 && nearing && (index == 0 || slope >= 0.0)) {
      edge_cover = 1.0 - smoothstep(0.0, 1.0, reach(open) / (pixel * along));
      edge_along = along;
      edge_gradient = gradient;
    }
    nearing = slope < 0.0;
    along += (slope + sqrt(slope * slope + 2.0 * curvature * open)) / curvature;
  }

  float light = hit ? shade_at(along, entry, direction, gradient) : 0.0;
  if (edge_cover > 0.0) {
    light = mix(light, shade_at(edge_along, entry, direction, edge_gradient), edge_cover);
  }
  return light;
}

void main() {
  vec3 direction = normalize(ray);
  float middle = -dot(eye, direction);
  float miss_squared = max(dot(eye, eye) - middle * middle, 0.0);
  float halo = exp(-3.2 * max(sqrt(miss_squared) - 1.0, 0.0));
  float light = 0.0;
  if (miss_squared < 1.0) {
    float half_chord = sqrt(1.0 - miss_squared);
    // The sphere's own outline is anti-aliased here.
    float inset = (1.0 - sqrt(miss_squared)) * resolution.y * focal / (2.0 * middle);
    light = min(inset, 1.0) * trace(direction, middle - half_chord, middle + half_chord);
  }

  // The sculpture recedes behind the text: beside the column on wide screens,
  // and as the text scrolls over it on narrow ones. Everything fades toward the
  // frame, over a faint glow around the sculpture.
  vec2 uv = gl_FragCoord.xy / resolution;
  float beside = mix(0.30, 1.0, smoothstep(text_edge - 0.04, text_edge + 0.14, uv.x));
  float under = mix(1.0, 0.28, smoothstep(0.06, 0.45, scroll));
  float clearing = mix(beside, under, narrow);
  vec2 edges = smoothstep(0.0, 0.08, uv) * smoothstep(0.0, 0.08, 1.0 - uv);
  float frame = 0.65 + 0.35 * edges.x * edges.y;
  // Gradients this dark show their steps, so noise finer than a step hides them.
  float noise = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
  color = vec4(vec3((0.022 + (0.020 * halo + light) * clearing) * frame + (noise - 0.5) / 255.0), 1.0);
}
