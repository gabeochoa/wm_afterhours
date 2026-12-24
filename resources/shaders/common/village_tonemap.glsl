// Shared by the village shaders, which used to carry a copy each.
vec3 village_tonemap(vec3 lit) {
  return vec3(1.0) - exp(-max(lit, vec3(0.0)) * 1.35);
}
