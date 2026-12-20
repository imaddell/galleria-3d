#version 410 core

// Shader per il testo (nostro). Ogni carattere e' un rettangolo con le
// coordinate di texture del suo glifo nella texture del font. Le coordinate
// di texture arrivano in pixel e sono normalizzate nel fragment shader.

layout(location = 0) in vec2 pos;       // posizione nel piano della scritta
layout(location = 1) in vec2 tex_px;    // (s,t) in pixel della texture del font

uniform mat4 mvp;                       // proiezione * vista * modellazione

out vec2 interpolated_tex_px;

void main()
{
    gl_Position = mvp * vec4 (pos, 0.0, 1.0);
    interpolated_tex_px = tex_px;
}
