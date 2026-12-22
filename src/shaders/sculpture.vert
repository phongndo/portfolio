#version 300 es

// Everything the picture depends on, laid out as Scene in renderer.cpp.
layout(std140) uniform Scene {
  // The unit quaternion that turns the sculpture's axes to the view's.
  vec4 orientation;
  // The canvas in pixels, and the sculpture's center as a fraction of it.
  vec2 resolution;
  vec2 center;
  float focal;
  // Seconds since an arbitrary start; it stands still when motion is reduced.
  float time;
  // How far the page has scrolled, in viewport heights.
  float scroll;
  // The right edge of the text column, as a fraction of the width.
  float text_edge;
  // From 0 with the sculpture beside the text to 1 with it above.
  float narrow;
};

// The view's axes, camera, and lights in the sculpture's own axes, where its
// surface is defined. They hold for the whole frame, so they are worked out
// once per vertex instead of once per pixel.
flat out vec3 eye;
flat out vec3 key_light;
flat out vec3 back_light;
flat out mat3x4 slice;
flat out vec4 origin;
out vec3 ray;

// The surfaces' frequency inside the unit sphere, and the camera's distance
// from its center, which the renderer assumes when it places the sculpture.
const float frequency = 5.6;
const float camera_distance = 3.3;

vec3 to_sculpture(vec3 view) {
  vec3 axis = -orientation.xyz;
  return view + 2.0 * cross(axis, cross(axis, view) + orientation.w * view);
}

void main() {
  // One triangle that covers the canvas.
  vec2 corner = vec2(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0);
  gl_Position = vec4(corner, 0.0, 1.0);

  vec3 right = to_sculpture(vec3(1.0, 0.0, 0.0));
  vec3 up = to_sculpture(vec3(0.0, 1.0, 0.0));
  vec3 forward = to_sculpture(vec3(0.0, 0.0, -1.0));
  // The key is dim, from the upper left. The back light catches the edges.
  key_light = normalize(-0.55 * right + 0.70 * up - 0.45 * forward);
  back_light = normalize(0.45 * right + 0.35 * up + 0.85 * forward);

  // Screen positions are measured in half heights from the sculpture's center.
  vec2 screen = (0.5 * corner + 0.5 - center) * resolution / (0.5 * resolution.y);
  eye = -camera_distance * forward;
  ray = focal * forward + screen.x * right + screen.y * up;

  // The slice advances along w and tilts in the x-w and y-w planes. Its
  // columns are the sculpture's axes in four dimensions. They stay orthogonal
  // and equally long, so the slice bends nothing.
  float a = 0.60 * sin(0.070 * time);
  float b = 0.50 * sin(0.053 * time + 1.3);
  slice = frequency * mat3x4(cos(a), -sin(a) * sin(b), 0.0, sin(a) * cos(b),
                             0.0, cos(b), 0.0, sin(b),
                             0.0, 0.0, 1.0, 0.0);
  origin = slice * eye + vec4(0.0, 0.0, 0.0, 0.16 * time);
}
