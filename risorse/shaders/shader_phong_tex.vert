#version 410 core

// shader_phong.vert del corso, esteso con le coordinate di texture (s,t)
// per vertice (UV-mapping): vengono passate al rasterizzatore, che le
// interpola sui frammenti del triangolo.

layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 tex_coord;   // (s,t) del vertice

uniform mat4 model;
uniform mat4 vp;
uniform mat3 tr_inv_model; // transpose (inverse (model_matrix))

out vec3 interpolated_pos;
out vec3 interpolated_normal;
out vec2 interpolated_tex_coord;

void main()
{
    vec4 p = model * vec4 (pos, 1.0); // world space

    gl_Position = vp * p;

    interpolated_pos = p.xyz;
    interpolated_normal = normalize (tr_inv_model * normal);
    interpolated_tex_coord = tex_coord;
}
