/* Ojo: vitaGL cambia las palabras s y t por x e y; no usarlas como nombres. */
/* Los tres shaders que mas pintan (casillas, agua y objetos), escritos con pocas operaciones. Mismo resultado que los del juego
   (comprobado con tools/h2/sombras.py: diferencia maxima en docs/ROADMAP.md). q es la distancia al ancla de la casilla, que viene de los vertices.
   u: altura contando la inclinacion del rombo; con ella salen las tres franjas (agua, foso y suelo). */
#define SO_CAB "precision highp float;\nuniform sampler2D gm_BaseTexture;\nvarying vec4 v_vColour;\nvarying vec2 fae_uv;\nvarying vec2 fae_d;\nuniform vec3 set_c; uniform vec3 set_f; uniform vec3 set_g; uniform float set_b;\n"
#define SO_FIN " half3 pf = half3(set_f), pg = half3(set_g); half p = half(clamp(1.0 + u * 0.12, 0.0, 1.0)), g = half(clamp(u * 0.1 - 0.6, 0.0, 1.0));\n c = mix(mix(c, pf, p), pg, g);\n"
static const struct { const char *nombre, *fs; } SOMBRAS[] = {
{"shader_tile_body", SO_CAB "uniform vec3 set_w; uniform float set_er; uniform float set_el; uniform float set_wr; uniform float set_wl;\n"
 "void main() {\n half4 tx = half4(texture2D(gm_BaseTexture, fae_uv));\n"
 " if (tx.a < 0.999) {\n  if (!((set_er == 1.0 && tx.r == 0.0 && tx.g == 1.0 && tx.b == 0.0) || (set_el == 1.0 && tx.r == 1.0 && tx.g == 0.0 && tx.b == 0.0))) discard;\n  tx.rgb = half3(set_c * 0.5);\n }\n"
 " half3 c = half3(clamp(mix(tx.rgb, half3(set_c - 0.2), half(set_b)), 0.0, 1.0)); float u = fae_d.y + abs(fae_d.x) * 0.5;\n"
 " half w = half(clamp(clamp(fae_d.x, 0.0, 1.0) * set_wr + clamp(-fae_d.x, 0.0, 1.0) * set_wl, 0.0, 0.8) * clamp(u * 0.2 + 2.6, 0.0, 1.0));\n c = mix(c, half3(set_w), w);\n"
 SO_FIN " gl_FragColor = vec4(c, 1.0);\n}\n"},
{"shader_objects", SO_CAB "uniform float set_a;\n"
 "void main() {\n half4 tx = half4(texture2D(gm_BaseTexture, fae_uv)); if (tx.a <= 0.0) { gl_FragColor = vec4(0.0, 0.0, 0.0, 0.0); return; }\n"
 " half3 c = half3(clamp(mix(tx.rgb, half3(set_c - 0.2), half(set_b)), 0.0, 1.0)); float u = fae_d.y + abs(fae_d.x) * 0.5;\n"
 SO_FIN " gl_FragColor = vec4(c, tx.a * half(set_a));\n}\n"},
{"shader_water", SO_CAB "uniform float set_ss; uniform float set_n; uniform float set_ne; uniform float set_e; uniform float set_se; uniform float set_s; uniform float set_sw; uniform float set_w; uniform float set_nw;\n"
 "void main() {\n half4 tx = half4(texture2D(gm_BaseTexture, fae_uv)); if (tx.a <= 0.0) { gl_FragColor = vec4(0.0, 0.0, 0.0, 0.0); return; }\n"
 " float x = fae_d.x, y = fae_d.y + 24.0, ax = abs(x), r = min(16.0, x * 0.5), l = min(16.0, -x * 0.5);\n"
 " vec4 a = vec4(ax, ax, abs(x - 32.0), abs(x + 32.0)) + abs(vec4(y + 16.0, y - 16.0, y, y));\n"
 " vec4 b = abs(vec4(y + 16.0 - r, y - 16.0 + r, y + 16.0 - l, y - 16.0 + l));\n"
 " a = (1.0 - clamp(a * 0.1875, 0.0, 2.0)) * vec4(set_n, set_s, set_e, set_w); b = (1.0 - clamp(b * 0.1875, 0.0, 2.0)) * vec4(set_ne, set_se, set_nw, set_sw);\n"
 " a = max(a, b); half so = half(clamp(set_b + max(max(a.x, a.y), max(a.z, a.w)), 0.0, 1.0));\n"
 " half3 c = half3(clamp(mix(tx.rgb, half3(set_c - 0.2), so), 0.0, 1.0)) * half(1.0 - set_ss); c = clamp(c, 0.0, 1.0); float u = fae_d.y + ax * 0.5;\n"
 SO_FIN " gl_FragColor = vec4(c, tx.a);\n}\n"},
};
/* el color no se usa, pero tiene que estar: con un hueco en los datos de los vertices vitaGL los desordena */
#define SO_VS "attribute vec3 p; attribute vec4 c; attribute vec2 t; attribute vec2 o; uniform mat4 m; uniform float fy; uniform float fz; uniform float zk; uniform vec2 fae_v; uniform vec2 set_pos;\nvarying vec4 v_vColour;\nvarying vec2 fae_uv;\nvarying vec2 fae_d;\n" \
              "void main() { vec4 q = m * vec4(p, 1.0); q.y = q.y * fy; q.z = (fz - zk * p.z) * q.w; gl_Position = q; fae_uv = t * fae_v + o; fae_d = p.xy - set_pos; v_vColour = c; }\n"
