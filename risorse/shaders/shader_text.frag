#version 410 core

// Shader per il testo (nostro). La texture del font contiene i glifi in
// bianco: il canale alfa vale 1 dentro la lettera e 0 fuori (con i bordi
// sfumati). Il colore del testo e' una uniform; l'alfa del glifo e' usato
// per la trasparenza (blending). Senza texture disegna un rettangolo pieno
// del colore dato (sfondi semitrasparenti dei pannelli).

in vec2 interpolated_tex_px;

uniform sampler2D tex;
uniform vec2 tex_size;      // dimensioni della texture del font, in pixel
uniform vec4 color;
uniform bool use_texture;

out vec4 frag_color;

void main()
{
    float a = use_texture ? texture (tex, interpolated_tex_px / tex_size).a : 1.0;
    frag_color = vec4 (color.rgb, color.a * a);
    if (frag_color.a < 0.01)
        discard;
}
