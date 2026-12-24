#include "village_tonemap.glsl"

vec3 village_finish(vec3 lit) {
  vec3 mapped = village_tonemap(lit);
  float luma = dot(mapped, vec3(0.2126, 0.7152, 0.0722));
  return mix(vec3(luma), mapped, 1.08);
}
