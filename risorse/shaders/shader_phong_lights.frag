#version 410 core

// Phong per-fragment con texture opzionale (come shader_phong_tex.frag),
// esteso a piu' luci: un numero fisso massimo di luci (MAX_LIGHTS), sommate in
// un ciclo. Ogni luce e' puntiforme oppure un faretto con "cutoff": illumina
// solo dentro un cono attorno alla sua direzione, con il bordo sfumato tra
// l'angolo interno e quello esterno.

#define MAX_LIGHTS 8   // deve coincidere con Lights::MAX_LIGHTS nel programma

struct Light {
    vec3  position;    // posizione nel mondo
    vec3  color;       // colore / intensita'
    vec3  direction;   // direzione del faretto (normalizzata)
    float cos_cutoff;  // coseno dell'angolo esterno del cono; < -1.5 = puntiforme
    float cos_inner;   // coseno dell'angolo interno (piena intensita')
};
uniform Light lights[MAX_LIGHTS];
uniform int   num_lights;
uniform vec3  ambient_val;   // luce ambientale

struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};
uniform Material material;

uniform vec3 camera_pos;

uniform sampler2D tex;     // texture dell'oggetto (unita' 0)
uniform int use_texture;   // 1 = usa la texture, 0 = solo materiale

in vec3 interpolated_pos;
in vec3 interpolated_normal;
in vec2 interpolated_tex_coord;

out vec4 fragment_color;

void main()
{
    vec3 pos = interpolated_pos;
    vec3 normal = normalize (interpolated_normal);
    vec3 view_dir = normalize (camera_pos - pos);

    vec3 albedo = vec3 (1.0);
    if (use_texture == 1)
        albedo = texture (tex, interpolated_tex_coord).rgb;

    // Ambient: una sola volta, indipendente dalle luci
    vec3 color = material.ambient * ambient_val * albedo;

    // Diffuse + Specular: somma dei contributi di tutte le luci
    for (int i = 0; i < num_lights; i++) {
        vec3 light_dir = normalize (lights[i].position - pos);

        // faretto: fattore 0..1 in base all'angolo rispetto all'asse del cono
        float spot = 1.0;
        if (lights[i].cos_cutoff > -1.5) {
            float c = dot (-light_dir, lights[i].direction);
            spot = smoothstep (lights[i].cos_cutoff, lights[i].cos_inner, c);
            if (spot <= 0.0)
                continue;
        }

        float diff = max (dot (normal, light_dir), 0.0);
        vec3 diffuse = material.diffuse * diff * lights[i].color * albedo;

        vec3 reflect_dir = reflect (-light_dir, normal);
        float spec = 0.0;
        if (diff > 0.0)
            spec = pow (max (dot (view_dir, reflect_dir), 0.0), material.shininess);
        vec3 specular = material.specular * spec * lights[i].color;

        color += spot * (diffuse + specular);
    }

    fragment_color = vec4 (clamp (color, 0.0, 1.0), 1.0);
}
