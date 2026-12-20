#version 410 core

// shader_phong.frag del corso, esteso con una texture opzionale (diffuse/
// color map): il colore di base del frammento viene letto dalla texture alle
// coordinate (s,t) interpolate (texture look-up), poi illuminato con Phong.

uniform vec3 camera_pos;

struct Light {
    vec3 direct_pos;
    vec3 direct_val;
    vec3 ambient_val;
};
uniform Light light;

struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};
uniform Material material;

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

    // colore di base: dalla texture (look-up alle coordinate s,t), oppure
    // bianco = solo il materiale
    vec3 albedo = vec3 (1.0);
    if (use_texture == 1)
        albedo = texture (tex, interpolated_tex_coord).rgb;

    // Ambient
    vec3 ambient = material.ambient * light.ambient_val * albedo;

    // Diffuse
    vec3 light_dir = normalize (light.direct_pos - pos);
    float diff = max (dot (normal, light_dir), 0.0);
    vec3 diffuse = material.diffuse * diff * light.direct_val * albedo;

    // Specular
    vec3 view_dir = normalize (camera_pos - pos);
    vec3 reflect_dir = reflect (-light_dir, normal);
    float spec = pow (max (dot (view_dir, reflect_dir), 0.0), material.shininess);
    vec3 specular = material.specular * spec * light.direct_val;

    fragment_color = vec4 (clamp (ambient + diffuse + specular, 0.0, 1.0), 1.0);
}
