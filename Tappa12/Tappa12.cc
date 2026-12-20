// Tappa12 — Modalita' ispezione: camera orbitale attorno a un'opera
//
// Aggiunge rispetto a Tappa11:
//  - Guardando un'opera da vicino, il tasto I passa alla modalita' ispezione:
//    la camera diventa una camera orbitale centrata sull'opera, come nel Lab 5
//    (04_zoomdolly): trascinando col mouse si gira attorno all'opera (angoli
//    phi e theta), con la rotellina o W/S ci si avvicina e allontana (dolly).
//  - Uscendo dall'ispezione (I o Esc) si torna esattamente al punto della
//    visita in cui ci si trovava.
//  - Il pannello informativo resta visibile durante l'ispezione, e i comandi a
//    schermo cambiano a seconda della modalita'.
// Restano da Tappa11: didascalie (targhe e pannello), luci multiple con un
// faretto per opera, un materiale per oggetto, sala parametrica e scena
// gerarchica, texture con UV-mapping, navigazione FPS (WASD + mouse).
//
// Le mesh .off si passano da riga di comando (come nei laboratori); lo
// script di build le scarica in build/data/. Dalla radice del progetto:
//   ./build/Tappa12 build/data/
//
// Classe Setup, Camera, GPUMesh e i callback sono adattati dal materiale dei
// laboratori del corso (Lab 6-7) — vedi RELAZIONE.md.

#define GLAD_GL_IMPLEMENTATION
#include "glad/gl.h"
#include <SFML/Window.hpp>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/String.hpp>
#include <glm/mat4x4.hpp>
#include <glm/mat3x3.hpp>
#include <glm/matrix.hpp>
#include <glm/geometric.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/trigonometric.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/component_wise.hpp>

#include "include/matrices.hh"
#include "include/mesh.hh"
#include "include/hotshaders.hh"
#include "include/rawmouse.hh"

#include <vector>
#include <algorithm>
#include <string>
#include <iostream>
#include <cstdlib>

// Path degli shader, relativi alla radice del progetto (da cui si lancia
// l'eseguibile). Niente path assoluti.
static const char* SHADER_VERT = "risorse/shaders/shader_phong_tex.vert";
static const char* SHADER_FRAG = "risorse/shaders/shader_phong_lights.frag";

// Texture dell'ambiente (relative alla radice del progetto).
static const char* TEX_WALL  = "risorse/textures/stone_wall.jpg";
static const char* TEX_FLOOR = "risorse/textures/wood_floor.jpg";

// Testo: shader e font (Tuffy, dal materiale del Lab 1)
static const char* TEXT_VERT = "risorse/shaders/shader_text.vert";
static const char* TEXT_FRAG = "risorse/shaders/shader_text.frag";
static const char* FONT_FILE = "risorse/fonts/tuffy.ttf";

// Dimensioni della sala (unita' di mondo). La sala e' centrata nell'origine
// sul piano xz, con il pavimento a y = 0; l'ingresso e' dal lato z positivo.
static const float ROOM_W = 10.0f;  // larghezza (asse x)
static const float ROOM_L = 30.0f;  // lunghezza (asse z)
static const float ROOM_H = 4.0f;   // altezza   (asse y)

// La texture si ripete ogni TEX_TILE_W x TEX_TILE_H unita' (3:2, come
// l'immagine della pietra), cosi' non si deforma.
static const float TEX_TILE_W = 3.0f;
static const float TEX_TILE_H = 2.0f;

// Misure dei piedistalli.
static const float PEDESTAL_W = 0.8f;
static const float PEDESTAL_H = 1.0f;

// Targhe sui piedistalli: dimensioni e altezza del centro.
static const float PLAQUE_W = 0.62f;
static const float PLAQUE_H = 0.24f;
static const float PLAQUE_Y = 0.65f;


/////////////////////////////
// Window and OpenGL setup //
/////////////////////////////

class Setup
{
public:
    static const int window_width = 800;
    static const int window_height = 800;

    sf::Window* window;

    Setup ()
    {
        sf::ContextSettings settings;
        settings.depthBits = 32;
        settings.stencilBits = 8;
        settings.antiAliasingLevel = 4;
        settings.attributeFlags = sf::ContextSettings::Attribute::Core;
        settings.majorVersion = 4;
        settings.minorVersion = 1;

        window = new sf::Window (
                                 sf::VideoMode({window_width, window_height}),
                                 "Galleria 3D - Tappa12",
                                 sf::Style::Default,
                                 sf::State::Windowed,
                                 settings
                                 );
        window->setVerticalSyncEnabled (true);

        if (!window->setActive (true)) {
            std::cerr << "Failure: error during SFML OpenGL Activation." << std::endl;
            exit (1);
        }

        int version = gladLoadGL (sf::Context::getFunction);
        if (!version) {
            std::cerr << "Failure: error during glad loading." << std::endl;
            exit (1);
        }
        std::cout << "GLAD GL version: " << GLAD_VERSION_MAJOR(version) << "." << GLAD_VERSION_MINOR(version) << std::endl;
    }

    ~Setup ()
    {
        delete window;
    }
};


////////////
// Camera //
////////////
// Camera in prima persona. Rotazione pan/tilt col mouse (attivata dal click,
// come in Tappa02). Movimento libero in stile FPS: la funzione move() riceve
// gli input (avanti/indietro, laterale, su/giu') gia' combinati e sposta la
// posizione lungo gli assi della camera, cosi' le diagonali funzionano.

class Camera
{
public:
    glm::mat4 v;
    glm::mat4 inv_v;
    glm::mat4 vp;

private:
    const float normal_fd = 50.0 / 18.0;
    float fd = normal_fd;
    float ar = 1.0;

    glm::vec3 camera_pos = {0.0f, 1.6f, 0.5f * ROOM_L - 1.0f}; // vicino all'ingresso, ad altezza d'occhi
    float phi_deg = 0.0;
    float theta_deg = 0.0;

    const float move_speed = 4.0; // unita' al secondo
    bool pan_tilt_on = false;

    // Modalita' ispezione (camera orbitale del Lab 5): la camera guarda il
    // punto target da distanza orbit_d; phi_deg e theta_deg diventano gli
    // angoli dell'orbita. Gli angoli della visita sono salvati per poi tornare
    // esattamente dove si era (la posizione camera_pos non viene toccata).
    bool inspecting = false;
    glm::vec3 target = {0.0f, 0.0f, 0.0f};
    float orbit_d = 1.1f;
    float saved_phi_deg = 0.0f, saved_theta_deg = 0.0f;
    // limiti dell'orbita: non si scende sotto il piano dell'opera di piu' di
    // pochi gradi e non si va oltre la parete dietro il piedistallo (che dista
    // 1.5 dall'opera)
    static constexpr float ORBIT_THETA_MIN = -5.0f, ORBIT_THETA_MAX = 75.0f;
    static constexpr float ORBIT_D_MIN = 0.5f, ORBIT_D_MAX = 1.35f;

public:
    Camera (int window_width, int window_height)
    {
        set_window_size (window_width, window_height);
        view_projection ();
    }

    void set_window_size (int w, int h)
    {
        ar = ((float) w) / (float) h;
        view_projection ();
    }

    bool pan_tilt_toggle ()
    {
        return pan_tilt_on = !pan_tilt_on;
    }

    // posizione della camera in coordinate mondo (serve allo shader per la
    // componente speculare)
    glm::vec3 eye () const
    {
        // in ispezione l'occhio sta a distanza orbit_d dal target, all'indietro
        // lungo la direzione di vista
        return inspecting ? target - orbit_d * forward () : camera_pos;
    }

    bool is_inspecting () const { return inspecting; }

    // Entra in ispezione attorno al punto c. side dice da che parte della
    // sala sta l'opera (-1 sinistra, +1 destra): si parte guardandola dal
    // corridoio (phi = side * 90), un po' dall'alto.
    void start_inspection (glm::vec3 c, float side)
    {
        if (inspecting)
            return;
        saved_phi_deg = phi_deg;
        saved_theta_deg = theta_deg;
        target = c;
        phi_deg = side * 90.0f;
        theta_deg = 15.0f;
        orbit_d = 1.1f;
        inspecting = true;
        pan_tilt_on = false;
        view_projection ();
    }

    void stop_inspection ()
    {
        if (!inspecting)
            return;
        phi_deg = saved_phi_deg;
        theta_deg = saved_theta_deg;
        inspecting = false;
        pan_tilt_on = false;
        view_projection ();
    }

    // in ispezione l'orbita col mouse e' attiva solo mentre si tiene premuto
    // il tasto sinistro (trascinamento, come nel Lab 5)
    void set_dragging (bool on)
    {
        if (inspecting)
            pan_tilt_on = on;
    }

    // dolly in ispezione: avvicina (d > 0) o allontana la camera dall'opera
    void dolly (float d)
    {
        if (!inspecting)
            return;
        orbit_d = glm::clamp (orbit_d - d, ORBIT_D_MIN, ORBIT_D_MAX);
        view_projection ();
    }

    // direzione in cui guarda la camera, in coordinate mondo (come in move)
    glm::vec3 forward () const
    {
        float pr = glm::radians (phi_deg), tr = glm::radians (theta_deg);
        return { glm::sin (pr) * glm::cos (tr), -glm::sin (tr), -glm::cos (pr) * glm::cos (tr) };
    }

    void pan_tilt (float dx, float dy)
    {
        if (!pan_tilt_on)
            return;

        phi_deg += dx * 0.1;
        theta_deg += dy * 0.1;
        clamp_angles ();
        view_projection ();
    }

    // fwd/strafe/up: input combinati in [-1, 1] (es. W+A => fwd=1, strafe=-1).
    void move (float fwd, float strafe, float up, float dt)
    {
        // in ispezione i tasti non spostano la camera nella sala ma la fanno
        // muovere sull'orbita: W/S dolly, A/D giro orizzontale, E/Q verticale
        if (inspecting) {
            if (fwd == 0.0f && strafe == 0.0f && up == 0.0f)
                return;
            orbit_d = glm::clamp (orbit_d - fwd * 0.8f * dt, ORBIT_D_MIN, ORBIT_D_MAX);
            phi_deg   -= strafe * 60.0f * dt;
            theta_deg += up * 45.0f * dt;
            clamp_angles ();
            view_projection ();
            return;
        }

        float pr = glm::radians (phi_deg);
        float tr = glm::radians (theta_deg);
        float sp = glm::sin (pr), cp = glm::cos (pr);
        float st = glm::sin (tr), ct = glm::cos (tr);

        // assi della camera in coordinate mondo
        glm::vec3 forward_dir = { sp * ct, -st, -cp * ct }; // dove guarda
        glm::vec3 right_dir   = { cp, 0.0f, sp };           // laterale (orizz.)
        glm::vec3 up_dir      = { 0.0f, 1.0f, 0.0f };        // su/giu' (mondo)

        glm::vec3 dir = fwd * forward_dir + strafe * right_dir + up * up_dir;
        if (glm::length (dir) > 1e-6f) {
            camera_pos += glm::normalize (dir) * (move_speed * dt);
            view_projection ();
        }
    }

    void clamp_angles ()
    {
        if (inspecting)
            theta_deg = glm::clamp (theta_deg, ORBIT_THETA_MIN, ORBIT_THETA_MAX);
        else
            theta_deg = glm::clamp (theta_deg, -90.0f, 90.0f);
    }

    void view_projection ()
    {
        const glm::vec3 cp = camera_pos;
        // near/far fissi: la galleria e' un ambiente esteso, non piu' un
        // singolo oggetto centrato nell'origine, quindi serve un frustum ampio.
        float ncp = 0.1;
        float fcp = 100.0;

        glm::mat4 ry = fcg::rotation_y (phi_deg);
        glm::mat4 rx = fcg::rotation_x (theta_deg);
        glm::mat4 t = fcg::translation (-cp.x, -cp.y, -cp.z);

        float a = (fcp + ncp) / (ncp - fcp);
        float b = 2.0 * fcp * ncp / (ncp - fcp);

        glm::mat4 pr = glm::mat4 (
                                  fd,  0.0,     0.0,  0.0,
                                  0.0, fd * ar, 0.0,  0.0,
                                  0.0, 0.0,       a, -1.0,
                                  0.0, 0.0,       b,  0.0
                                  );

        if (inspecting) {
            // camera orbitale come nel Lab 5: si porta il target nell'origine,
            // si ruota (ry, rx) e si allontana la scena di orbit_d lungo -z
            v = fcg::translation (0.0f, 0.0f, -orbit_d) * rx * ry
              * fcg::translation (-target.x, -target.y, -target.z);
        } else {
            v = rx * ry * t;
        }
        vp = pr * v;
        inv_v = glm::inverse (v);
    }
};


/////////////
// GPUMesh //
/////////////
// Wrapper che possiede VAO/VBO/EBO di una mesh e sa disegnarsi da solo.
// Carica una fcg::Mesh (loader OFF), la impacchetta per la GPU (posizione +
// normale, 3 float ciascuno) e calcola la matrice di normalizzazione in un
// cubo unitario (to_unit_extent). Adattato dai laboratori (Lab 6-7).

class GPUMesh
{
public:
    glm::vec3 min_bounds, max_bounds, center, extent;
    float span;
    glm::mat4 to_unit_extent; // normalizza la mesh in un cubo unitario centrato
    glm::vec3 unit_center, unit_extent;
    float unit_span;

private:
    std::vector<float> points = {};
    std::vector<unsigned int> indices = {};
    GLuint vbo = 0, ebo = 0, vao = 0;
    bool initialized = false;

public:
    GPUMesh (const std::string& filename) { load (filename); }
    ~GPUMesh () { clean (); }

    void load (const std::string& filename)
    {
        fcg::Mesh mesh (filename);
        mesh.pack4gpu (points, indices);
        send_arrays_2a3f ();

        min_bounds = mesh.min_bounds;
        max_bounds = mesh.max_bounds;
        center = (min_bounds + max_bounds) * 0.5f;
        span   = glm::distance (max_bounds, min_bounds);
        extent = max_bounds - min_bounds;

        to_unit_extent = fcg::scaling (1.0f / glm::compMax (extent))
                       * fcg::translation (-center);

        unit_center = {0.0, 0.0, 0.0};
        unit_span   = glm::distance (extent, glm::vec3 (0.0));
        unit_extent = extent / glm::compMax (extent);

        std::cout << "MESH: " << filename
                  << "  (extent " << extent.x << " " << extent.y << " " << extent.z << ")\n";

        initialized = true;
    }

    void clean ()
    {
        if (initialized) {
            glDeleteVertexArrays (1, &vao);
            glDeleteBuffers (1, &vbo);
            glDeleteBuffers (1, &ebo);
        }
    }

    void draw ()
    {
        glBindVertexArray (vao);
        glDrawElements (GL_TRIANGLES, (GLsizei) indices.size (), GL_UNSIGNED_INT, 0);
    }

protected:
    // Invia alla GPU: vertici (2 attributi da 3 float: posizione + normale)
    // e indici dei triangoli.
    void send_arrays_2a3f ()
    {
        glGenBuffers (1, &vbo);
        glBindBuffer (GL_ARRAY_BUFFER, vbo);
        glBufferData (GL_ARRAY_BUFFER, points.size () * sizeof (float),
                      points.data (), GL_STATIC_DRAW);

        glGenVertexArrays (1, &vao);
        glBindVertexArray (vao);

        // Attributo 0: posizione (x, y, z)
        glVertexAttribPointer (0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof (float), (void*) 0);
        glEnableVertexAttribArray (0);
        // Attributo 1: normale (nx, ny, nz)
        glVertexAttribPointer (1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof (float), (void*) (3 * sizeof (float)));
        glEnableVertexAttribArray (1);

        glGenBuffers (1, &ebo);
        glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData (GL_ELEMENT_ARRAY_BUFFER, indices.size () * sizeof (unsigned int),
                      indices.data (), GL_STATIC_DRAW);
    }
};


/////////////
// Texture //
/////////////
// Carica un'immagine da file con sf::Image e la invia alla GPU come texture
// 2D con mipmap. Il wrap GL_MIRRORED_REPEAT nasconde le giunture quando
// l'immagine (una foto, non pensata per ripetersi) viene ripetuta.

class Texture
{
public:
    GLuint id = 0;

    Texture (const std::string& filename)
    {
        sf::Image image;
        if (!image.loadFromFile (filename)) {
            std::cerr << "Errore: impossibile caricare la texture " << filename << std::endl;
            exit (1);
        }
        // OpenGL ha l'origine delle texture in basso a sinistra
        image.flipVertically ();
        sf::Vector2u size = image.getSize ();

        glGenTextures (1, &id);
        glBindTexture (GL_TEXTURE_2D, id);
        glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei) size.x, (GLsizei) size.y,
                      0, GL_RGBA, GL_UNSIGNED_BYTE, image.getPixelsPtr ());
        glGenerateMipmap (GL_TEXTURE_2D);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        std::cout << "TEXTURE: " << filename << " (" << size.x << "x" << size.y << ")\n";
    }

    ~Texture () { glDeleteTextures (1, &id); }

    void bind ()
    {
        glActiveTexture (GL_TEXTURE0);
        glBindTexture (GL_TEXTURE_2D, id);
    }
};


/////////////
// TexQuad //
/////////////
// Rettangolo con coordinate di texture (s,t) per vertice (UV-mapping, come
// visto a lezione). Ogni vertice ha posizione (3), normale (3) e (s,t) (2).
// E' costruito nel piano XY, centrato nell'origine, con normale +Z, e si
// posiziona nella scena con una matrice di modellazione.
// s_rep, t_rep: valore massimo di s e t, cioe' quante volte la texture si
// ripete lungo i due lati (coordinate > 1 con wrap di tipo "repeat").

class TexQuad
{
private:
    GLuint vao = 0, vbo = 0, ebo = 0;

public:
    TexQuad (float w, float h, float s_rep, float t_rep)
    {
        float x = 0.5f * w, y = 0.5f * h;
        float vertices[] = {
            //  posizione          normale            (s, t)
            -x, -y, 0.0f,    0.0f, 0.0f, 1.0f,    0.0f,  0.0f,
             x, -y, 0.0f,    0.0f, 0.0f, 1.0f,    s_rep, 0.0f,
             x,  y, 0.0f,    0.0f, 0.0f, 1.0f,    s_rep, t_rep,
            -x,  y, 0.0f,    0.0f, 0.0f, 1.0f,    0.0f,  t_rep,
        };
        // due triangoli, antiorari visti dal lato della normale (+Z)
        unsigned int indices[] = { 0, 1, 2,   0, 2, 3 };

        glGenBuffers (1, &vbo);
        glBindBuffer (GL_ARRAY_BUFFER, vbo);
        glBufferData (GL_ARRAY_BUFFER, sizeof (vertices), vertices, GL_STATIC_DRAW);

        glGenVertexArrays (1, &vao);
        glBindVertexArray (vao);
        // attributo 0: posizione, 1: normale, 2: coordinate di texture (s,t)
        glVertexAttribPointer (0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof (float), (void*) 0);
        glEnableVertexAttribArray (0);
        glVertexAttribPointer (1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof (float), (void*) (3 * sizeof (float)));
        glEnableVertexAttribArray (1);
        glVertexAttribPointer (2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof (float), (void*) (6 * sizeof (float)));
        glEnableVertexAttribArray (2);

        glGenBuffers (1, &ebo);
        glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData (GL_ELEMENT_ARRAY_BUFFER, sizeof (indices), indices, GL_STATIC_DRAW);
    }

    ~TexQuad ()
    {
        glDeleteVertexArrays (1, &vao);
        glDeleteBuffers (1, &vbo);
        glDeleteBuffers (1, &ebo);
    }

    void draw ()
    {
        glBindVertexArray (vao);
        glDrawElements (GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    }
};


////////////
// Lights //
////////////
// Le luci della scena, fino a MAX_LIGHTS, piu' la luce ambientale. Ogni luce
// e' puntiforme oppure un faretto con cutoff (cutoff_deg > 0): illumina solo
// dentro un cono di semi-apertura cutoff_deg attorno a direction, con il bordo
// sfumato tra inner_deg e cutoff_deg. Le uniform sono l'array lights[] dello
// shader shader_phong_lights.frag.

struct Light
{
    glm::vec3 position;
    glm::vec3 color;
    glm::vec3 direction  = {0.0f, -1.0f, 0.0f};
    float     cutoff_deg = -1.0f;   // < 0: luce puntiforme (nessun cono)
    float     inner_deg  = -1.0f;
};

class Lights
{
public:
    static const int MAX_LIGHTS = 8;   // deve coincidere con MAX_LIGHTS nello shader

    glm::vec3 ambient_val = {0.25f, 0.25f, 0.28f};
    std::vector<Light> lights;

private:
    struct Locations { GLint position, color, direction, cos_cutoff, cos_inner; };
    Locations locs[MAX_LIGHTS];
    GLint num_lights_loc = -1, ambient_val_loc = -1;

public:
    Lights (fcg::Shaders& shaders) { locations (shaders); }

    void locations (fcg::Shaders& shaders)
    {
        for (int i = 0; i < MAX_LIGHTS; i++) {
            std::string b = "lights[" + std::to_string (i) + "].";
            locs[i].position   = glGetUniformLocation (shaders.program, (b + "position").c_str ());
            locs[i].color      = glGetUniformLocation (shaders.program, (b + "color").c_str ());
            locs[i].direction  = glGetUniformLocation (shaders.program, (b + "direction").c_str ());
            locs[i].cos_cutoff = glGetUniformLocation (shaders.program, (b + "cos_cutoff").c_str ());
            locs[i].cos_inner  = glGetUniformLocation (shaders.program, (b + "cos_inner").c_str ());
        }
        num_lights_loc  = glGetUniformLocation (shaders.program, "num_lights");
        ambient_val_loc = glGetUniformLocation (shaders.program, "ambient_val");
    }

    // aggiunge una luce e ne restituisce l'indice (-1 se sono gia' al massimo)
    int add (const Light& l)
    {
        if ((int) lights.size () >= MAX_LIGHTS) {
            std::cerr << "Attenzione: superato il numero massimo di luci (" << MAX_LIGHTS << ")" << std::endl;
            return -1;
        }
        lights.push_back (l);
        return (int) lights.size () - 1;
    }

    void send ()
    {
        int n = (int) lights.size ();
        glUniform1i (num_lights_loc, n);
        glUniform3fv (ambient_val_loc, 1, &ambient_val[0]);
        for (int i = 0; i < n; i++) {
            const Light& l = lights[i];
            glm::vec3 d = glm::normalize (l.direction);
            float cos_cutoff = -2.0f, cos_inner = -2.0f;  // -2: puntiforme
            if (l.cutoff_deg > 0.0f) {
                cos_cutoff = glm::cos (glm::radians (l.cutoff_deg));
                cos_inner  = glm::cos (glm::radians (l.inner_deg));
            }
            glUniform3fv (locs[i].position, 1, &l.position[0]);
            glUniform3fv (locs[i].color, 1, &l.color[0]);
            glUniform3fv (locs[i].direction, 1, &d[0]);
            glUniform1f (locs[i].cos_cutoff, cos_cutoff);
            glUniform1f (locs[i].cos_inner, cos_inner);
        }
    }
};


//////////////
// Material //
//////////////
// Materiale di Phong di un oggetto. Seguendo la scheda del Lab 7 ("dovrebbe
// potercene essere uno diverso per ogni oggetto"), ogni oggetto della scena ha
// il suo. I valori sono scelti a mano per richiamare materiali reali; la
// componente ambientale e' uguale al colore diffuso, perche' nello shader
// viene gia' moltiplicata per la luce ambientale (debole).

struct Material
{
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    float shininess;
};

// materiale dal colore di base, dal colore speculare e dalla lucentezza
static Material make_material (glm::vec3 color, glm::vec3 specular, float shininess)
{
    return Material {color, color, specular, shininess};
}

namespace materials
{
    // ambiente: sotto le texture si lascia il colore dell'immagine
    const Material texture_base = make_material ({0.90f, 0.90f, 0.90f}, glm::vec3 (0.10f), 10.0f);
    const Material plaster      = make_material ({0.85f, 0.84f, 0.80f}, glm::vec3 (0.00f),  1.0f); // soffitto
    const Material marble       = make_material ({0.88f, 0.87f, 0.84f}, glm::vec3 (0.35f), 40.0f); // piedistalli
    // opere
    const Material porcelain    = make_material ({0.92f, 0.92f, 0.96f}, glm::vec3 (0.80f), 90.0f);
    const Material bronze       = make_material ({0.70f, 0.44f, 0.20f}, {0.45f, 0.32f, 0.20f}, 25.0f);
    const Material jade         = make_material ({0.35f, 0.70f, 0.48f}, glm::vec3 (0.30f), 15.0f);
    const Material terracotta   = make_material ({0.72f, 0.38f, 0.24f}, glm::vec3 (0.05f),  5.0f);
    const Material gold         = make_material ({0.80f, 0.62f, 0.22f}, {0.70f, 0.60f, 0.40f}, 50.0f);
    const Material silver       = make_material ({0.55f, 0.55f, 0.57f}, glm::vec3 (0.80f), 60.0f);
    // targhe delle didascalie: bronzo scuro
    const Material plaque       = make_material ({0.16f, 0.12f, 0.08f}, {0.35f, 0.30f, 0.22f}, 30.0f);
}


/////////////
// Artwork //
/////////////
// Un'opera esposta: la mesh, il suo materiale, la scala e i testi delle
// didascalie (nome, materiale, descrizione). Le informazioni specifiche di ogni
// opera stanno nei dati e non nel codice di disegno.

struct Artwork
{
    GPUMesh*    mesh;
    Material    material;
    float       scale;
    std::string name;
    std::string material_name;
    std::string description;
    glm::vec3   position = {0.0f, 0.0f, 0.0f}; // base del piedistallo, nel sistema della sala
};

// Posizione della targa rispetto al piedistallo dell'opera: sul lato rivolto
// verso il centro della sala (il corridoio), a PLAQUE_Y da terra, appena fuori
// dalla faccia del piedistallo. Il rettangolo della targa (piano XY, normale
// +Z) viene ruotato di 90 gradi attorno a y perche' guardi verso il corridoio:
// verso +X per le opere a sinistra, verso -X per quelle a destra.
static glm::mat4 plaque_local (const Artwork& art)
{
    float side = art.position.x < 0.0f ? -1.0f : 1.0f;
    return fcg::translation (-side * (0.5f * PEDESTAL_W + 0.004f), PLAQUE_Y, 0.0f)
         * fcg::rotation_y (-side * 90.0f);
}


///////////
// Scene //
///////////
// La scena della galleria, costruita in modo gerarchico come nel Capitolo 3
// del Lab 7: ogni funzione draw_* riceve la matrice di modellazione
// "genitore" (parent_mm) e la compone con la propria. Scene::draw parte da una
// matrice root (identita') e la passa in cascata:
//   sala -> piedistalli (posizionati rispetto alla sala)
//        -> opere (posizionate rispetto al proprio piedistallo).

class Scene
{
public:
    Camera camera;
    Lights lights;
    Texture wall_tex;    // pietra, per le pareti
    Texture floor_tex;   // legno, per il pavimento
    TexQuad floor_quad;  // pavimento e soffitto  (ROOM_W x ROOM_L)
    TexQuad end_quad;    // parete di fondo e d'ingresso (ROOM_W x ROOM_H)
    TexQuad side_quad;   // pareti laterali (ROOM_L x ROOM_H)
    TexQuad plaque_quad; // targa delle didascalie
    GPUMesh cube;        // usata per i piedistalli
    GPUMesh teapot, bunny, dragon, mushroom, apple, sphere; // mesh delle opere
    std::vector<Artwork> artworks;                          // opere esposte

private:
    GLint model_loc = -1, vp_loc = -1, tr_inv_model_loc = -1, camera_pos_loc = -1;
    GLint use_texture_loc = -1, tex_loc = -1;
    GLint mat_amb_loc = -1, mat_diff_loc = -1, mat_spec_loc = -1, mat_shin_loc = -1;

public:
    Scene (const std::string& dirname, fcg::Shaders& shaders)
        : camera (Setup::window_width, Setup::window_height),
          lights (shaders),
          wall_tex  (TEX_WALL),
          floor_tex (TEX_FLOOR),
          floor_quad (ROOM_W, ROOM_L, ROOM_W / TEX_TILE_W, ROOM_L / TEX_TILE_H),
          end_quad   (ROOM_W, ROOM_H, ROOM_W / TEX_TILE_W, ROOM_H / TEX_TILE_H),
          side_quad  (ROOM_L, ROOM_H, ROOM_L / TEX_TILE_W, ROOM_H / TEX_TILE_H),
          plaque_quad (PLAQUE_W, PLAQUE_H, 1.0f, 1.0f),
          cube     (dirname + "cube.off"),
          teapot   (dirname + "teapot.off"),
          bunny    (dirname + "bunny.off"),
          dragon   (dirname + "dragon.off"),
          mushroom (dirname + "mushroom.off"),
          apple    (dirname + "apple.off"),
          sphere   (dirname + "sphere.off")
    {
        // le opere, in ordine dall'ingresso verso il fondo della sala
        artworks = {
            { &teapot,   materials::porcelain,  0.7f, "Teiera",   "porcellana",
              "La teiera dello Utah (1975), un classico della grafica 3D." },
            { &bunny,    materials::bronze,     0.7f, "Coniglio", "bronzo",
              "Il coniglio di Stanford (1994), ottenuto da una scansione 3D." },
            { &dragon,   materials::jade,       0.7f, "Drago",    "giada",
              "Il drago di Stanford, anch'esso acquisito con uno scanner 3D." },
            { &mushroom, materials::terracotta, 0.7f, "Fungo",    "terracotta",
              "Terracotta opaca: quasi nessun riflesso speculare." },
            { &apple,    materials::gold,       0.7f, "Mela",     "oro",
              "Oro: anche il riflesso speculare prende il colore del metallo." },
            { &sphere,   materials::silver,     0.7f, "Sfera",    "argento",
              "Sulla sfera il riflesso del faretto mostra bene la speculare di Phong." },
        };
        place_artworks_and_lights ();
        locations (shaders);
    }

    void locations (fcg::Shaders& shaders)
    {
        model_loc        = glGetUniformLocation (shaders.program, "model");
        vp_loc           = glGetUniformLocation (shaders.program, "vp");
        tr_inv_model_loc = glGetUniformLocation (shaders.program, "tr_inv_model");
        camera_pos_loc   = glGetUniformLocation (shaders.program, "camera_pos");
        use_texture_loc  = glGetUniformLocation (shaders.program, "use_texture");
        tex_loc          = glGetUniformLocation (shaders.program, "tex");
        mat_amb_loc      = glGetUniformLocation (shaders.program, "material.ambient");
        mat_diff_loc     = glGetUniformLocation (shaders.program, "material.diffuse");
        mat_spec_loc     = glGetUniformLocation (shaders.program, "material.specular");
        mat_shin_loc     = glGetUniformLocation (shaders.program, "material.shininess");
        lights.locations (shaders);
    }

    // centro dell'opera i in coordinate mondo (sopra il suo piedistallo):
    // e' il punto attorno a cui gira la camera in ispezione
    glm::vec3 artwork_center (int i) const
    {
        const Artwork& art = artworks[i];
        float half_h = 0.5f * art.scale * art.mesh->unit_extent.y;
        return art.position + glm::vec3 (0.0f, PEDESTAL_H + half_h, 0.0f);
    }

    void draw ()
    {
        glClear (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // uniform comuni a tutta la scena: view-projection, posizione della
        // camera (per la speculare) e parametri della luce.
        glUniformMatrix4fv (vp_loc, 1, GL_FALSE, &camera.vp[0][0]);
        glm::vec3 eye = camera.eye ();
        glUniform3fv (camera_pos_loc, 1, &eye[0]);
        lights.send ();
        glUniform1i (tex_loc, 0); // la texture attiva e' sempre sull'unita' 0

        // radice della gerarchia: tutti gli oggetti ereditano questa matrice
        glm::mat4 root = fcg::identity ();

        draw_room (root);

        // ogni opera, sul suo piedistallo, nella posizione calcolata all'avvio
        for (const Artwork& art : artworks)
            draw_pedestal_with_artwork (root * fcg::translation (art.position), art);
    }

private:
    // Dispone le opere e crea le luci (una volta, all'avvio):
    //  - piedistalli su due file lungo le pareti laterali (a 1.5 unita' dalla
    //    parete), su tre campate: l'opera i va a sinistra se i e' pari, a destra
    //    se e' dispari, nella campata i / 2 (dall'ingresso verso il fondo);
    //  - due luci generali deboli sotto il soffitto, al centro delle due meta'
    //    della sala;
    //  - per ogni opera, un faretto sul soffitto spostato verso il centro della
    //    sala e puntato sull'opera.
    void place_artworks_and_lights ()
    {
        float x  = 0.5f * ROOM_W - 1.5f;
        float dz = 0.25f * ROOM_L;

        lights.add ({ {0.0f, ROOM_H - 0.3f,  dz}, glm::vec3 (0.30f) });
        lights.add ({ {0.0f, ROOM_H - 0.3f, -dz}, glm::vec3 (0.30f) });

        for (size_t i = 0; i < artworks.size (); i++) {
            Artwork& art = artworks[i];
            float side = (i % 2 == 0) ? -1.0f : 1.0f;
            float z    = dz * (1.0f - (float) (i / 2));
            art.position = {side * x, 0.0f, z};

            // punto mirato: circa il centro dell'opera, sopra il piedistallo
            glm::vec3 target = art.position + glm::vec3 (0.0f, PEDESTAL_H + 0.35f, 0.0f);
            Light spot;
            spot.position   = {side * (x - 1.2f), ROOM_H - 0.05f, z};
            spot.color      = {0.85f, 0.82f, 0.75f};   // luce calda
            spot.direction  = target - spot.position;
            spot.cutoff_deg = 22.0f;
            spot.inner_deg  = 15.0f;
            lights.add (spot);
        }
    }

    // Invia allo shader la matrice di modellazione e la sua inversa trasposta
    // (per trasformare le normali).
    void send_model (const glm::mat4& model)
    {
        glm::mat3 tr_inv = glm::transpose (glm::inverse (glm::mat3 (model)));
        glUniformMatrix4fv (model_loc, 1, GL_FALSE, &model[0][0]);
        glUniformMatrix3fv (tr_inv_model_loc, 1, GL_FALSE, &tr_inv[0][0]);
    }

    // Invia allo shader il materiale degli oggetti che si disegnano dopo.
    void send_material (const Material& m)
    {
        glUniform3fv (mat_amb_loc, 1, &m.ambient[0]);
        glUniform3fv (mat_diff_loc, 1, &m.diffuse[0]);
        glUniform3fv (mat_spec_loc, 1, &m.specular[0]);
        glUniform1fv (mat_shin_loc, 1, &m.shininess);
    }

    void draw_mesh (GPUMesh& m, const glm::mat4& model)
    {
        send_model (model);
        m.draw ();
    }

    // Attiva una texture per i prossimi oggetti, o la disattiva con nullptr.
    void set_texture (Texture* t)
    {
        if (t) {
            t->bind ();
            glUniform1i (use_texture_loc, 1);
        } else {
            glUniform1i (use_texture_loc, 0);
        }
    }

    // La sala: pavimento, quattro pareti e soffitto, tutti rettangoli
    // (TexQuad) rivolti verso l'interno, posizionati rispetto a parent_mm.
    void draw_room (const glm::mat4& parent_mm)
    {
        float hw = 0.5f * ROOM_W, hl = 0.5f * ROOM_L, hh = 0.5f * ROOM_H;

        send_material (materials::texture_base);

        // pavimento in legno: il rettangolo (normale +Z) ruotato di -90 gradi
        // attorno a x diventa orizzontale (normale +Y), a quota y = 0
        set_texture (&floor_tex);
        send_model (parent_mm * fcg::rotation_x (-90.0f));
        floor_quad.draw ();

        // pareti in pietra, rivolte verso l'interno della sala
        set_texture (&wall_tex);
        send_model (parent_mm * fcg::translation (0.0f, hh, -hl));                             // fondo    (normale +Z)
        end_quad.draw ();
        send_model (parent_mm * fcg::translation (0.0f, hh,  hl) * fcg::rotation_y (180.0f));  // ingresso (normale -Z)
        end_quad.draw ();
        send_model (parent_mm * fcg::translation (-hw, hh, 0.0f) * fcg::rotation_y ( 90.0f));  // sinistra (normale +X)
        side_quad.draw ();
        send_model (parent_mm * fcg::translation ( hw, hh, 0.0f) * fcg::rotation_y (-90.0f));  // destra   (normale -X)
        side_quad.draw ();

        // soffitto in intonaco, senza texture: rettangolo ruotato di +90 gradi
        // attorno a x (normale verso il basso), a quota ROOM_H
        set_texture (nullptr);
        send_material (materials::plaster);
        send_model (parent_mm * fcg::translation (0.0f, ROOM_H, 0.0f) * fcg::rotation_x (90.0f));
        floor_quad.draw ();
    }

    // Un piedistallo in marmo (il cubo riscalato) con la base nell'origine del
    // sistema genitore. Restituisce l'altezza della sua cima (come draw_table
    // nel lab).
    float draw_pedestal (const glm::mat4& parent_mm)
    {
        const float w = PEDESTAL_W, h = PEDESTAL_H;
        send_material (materials::marble);
        glm::mat4 mm = parent_mm
                     * fcg::translation (0.0f, 0.5f * h, 0.0f)
                     * fcg::scaling (w, h, w)
                     * cube.to_unit_extent;
        draw_mesh (cube, mm);
        return h;
    }

    // Piedistallo con un'opera appoggiata sopra, col materiale dell'opera:
    // l'opera e' posizionata rispetto al piedistallo, sulla sua cima.
    void draw_pedestal_with_artwork (const glm::mat4& parent_mm, const Artwork& art)
    {
        float top = draw_pedestal (parent_mm);
        float half_h = 0.5f * art.scale * art.mesh->unit_extent.y;
        glm::mat4 mm = parent_mm
                     * fcg::translation (0.0f, top + half_h, 0.0f)
                     * fcg::scaling (art.scale)
                     * art.mesh->to_unit_extent;
        send_material (art.material);
        draw_mesh (*art.mesh, mm);

        // la targa della didascalia (il testo lo disegna la classe Captions)
        send_material (materials::plaque);
        send_model (parent_mm * plaque_local (art));
        plaque_quad.draw ();
    }
};


//////////
// Text //
//////////
// Testo in OpenGL. Nel Lab 1 il testo si disegnava con sf::Text su una
// sf::RenderWindow, ma la parte di disegno 2D di SFML usa l'OpenGL
// "compatibility" e non funziona nel contesto core 4.1 usato qui. Si usa allora
// sf::Font solo per rasterizzare i glifi: SFML li mette in una texture (un
// "atlante" di glifi) e per ognuno fornisce la posizione nella texture, le
// dimensioni e l'avanzamento. Ogni carattere diventa un rettangolo con le
// coordinate di texture del suo glifo: e' il texture mapping visto a lezione,
// applicato a una texture generata a runtime.

class Font
{
public:
    // dimensione in pixel con cui i glifi vengono rasterizzati: grande, per
    // avere testo nitido anche visto da vicino
    static constexpr unsigned SIZE = 64;
    sf::Font font;

    Font (const std::string& path)
    {
        if (!font.openFromFile (path)) {
            std::cerr << "Errore: impossibile aprire il font " << path << std::endl;
            exit (1);
        }
        font.setSmooth (true);
    }

    const sf::Texture& texture () const { return font.getTexture (SIZE); }
};

// Una riga di testo come insieme di rettangoli (due triangoli per carattere).
// Le coordinate sono in pixel della dimensione Font::SIZE, con la linea di base
// su y = 0 e il testo che parte da x = 0 verso destra; chi la disegna la
// scala e la posiziona con la matrice di modellazione.
class TextMesh
{
private:
    GLuint vao = 0, vbo = 0;
    GLsizei count = 0;

public:
    float width = 0.0f; // larghezza della riga, in pixel

    TextMesh (Font& f, const std::string& utf8)
    {
        // il testo e' in UTF-8 (lettere accentate): lo si converte in punti di
        // codice Unicode con sf::String
        sf::String str = sf::String::fromUtf8 (utf8.begin (), utf8.end ());

        std::vector<float> v; // per ogni vertice: x, y, s, t (s, t in pixel)
        float pen = 0.0f;
        char32_t prev = 0;
        for (char32_t c : str) {
            if (prev)
                pen += f.font.getKerning (prev, c, Font::SIZE);
            const sf::Glyph& g = f.font.getGlyph (c, Font::SIZE, false);

            // rettangolo del glifo: in SFML bounds ha y verso il basso rispetto
            // alla linea di base, qui y e' verso l'alto
            float x0 = pen + g.bounds.position.x, x1 = x0 + g.bounds.size.x;
            float y0 = -g.bounds.position.y,      y1 = y0 - g.bounds.size.y; // cima, fondo
            // stesso rettangolo nella texture del font (riga 0 = in alto)
            float s0 = (float) g.textureRect.position.x, s1 = s0 + (float) g.textureRect.size.x;
            float t0 = (float) g.textureRect.position.y, t1 = t0 + (float) g.textureRect.size.y;

            // due triangoli antiorari visti da +Z
            float quad[] = {
                x0, y1, s0, t1,   x1, y1, s1, t1,   x1, y0, s1, t0,
                x0, y1, s0, t1,   x1, y0, s1, t0,   x0, y0, s0, t0,
            };
            v.insert (v.end (), std::begin (quad), std::end (quad));

            pen += g.advance;
            prev = c;
        }
        width = pen;
        count = (GLsizei) (v.size () / 4);

        glGenVertexArrays (1, &vao);
        glBindVertexArray (vao);
        glGenBuffers (1, &vbo);
        glBindBuffer (GL_ARRAY_BUFFER, vbo);
        glBufferData (GL_ARRAY_BUFFER, v.size () * sizeof (float), v.data (), GL_STATIC_DRAW);
        glVertexAttribPointer (0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof (float), (void*) 0);
        glEnableVertexAttribArray (0);
        glVertexAttribPointer (1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof (float), (void*) (2 * sizeof (float)));
        glEnableVertexAttribArray (1);
        glBindVertexArray (0);
    }

    // non copiabile (possiede oggetti OpenGL), ma spostabile (per std::vector)
    TextMesh (const TextMesh&) = delete;
    TextMesh& operator= (const TextMesh&) = delete;
    TextMesh (TextMesh&& o) noexcept : vao (o.vao), vbo (o.vbo), count (o.count), width (o.width)
    {
        o.vao = o.vbo = 0;
        o.count = 0;
    }

    ~TextMesh ()
    {
        if (vbo) glDeleteBuffers (1, &vbo);
        if (vao) glDeleteVertexArrays (1, &vao);
    }

    void draw ()
    {
        glBindVertexArray (vao);
        glDrawArrays (GL_TRIANGLES, 0, count);
    }
};


//////////////
// Captions //
//////////////
// Le didascalie: il testo sulle targhe dei piedistalli (nella scena 3D) e i
// pannelli sullo schermo (HUD): i comandi in alto a sinistra e, in basso, nome
// e descrizione dell'opera che si sta guardando da vicino. Usa un suo shader
// (shader_text) e si disegna dopo la scena, con il blending attivo perche' i
// bordi dei glifi sono semitrasparenti.

class Captions
{
private:
    fcg::Shaders shaders;
    Font font;
    GLint mvp_loc = -1, color_loc = -1, tex_size_loc = -1, use_texture_loc = -1, tex_loc = -1;

    struct Caption { TextMesh name, material, description; };
    std::vector<Caption> captions;   // una per opera, nello stesso ordine
    std::vector<TextMesh> help;          // comandi durante la visita
    std::vector<TextMesh> help_inspect;  // comandi in ispezione
    TextMesh hint_visit;                 // suggerimento nel pannello (visita)
    TextMesh hint_inspect;               // suggerimento nel pannello (ispezione)

    GLuint rect_vao = 0, rect_vbo = 0; // quadrato [0,1]x[0,1] per gli sfondi

public:
    bool show_help = true;

    Captions (const std::vector<Artwork>& artworks)
        : shaders (TEXT_VERT, TEXT_FRAG), font (FONT_FILE),
          hint_visit   (font, "Premi I per ispezionare l'opera da vicino"),
          hint_inspect (font, "Premi I (o Esc) per tornare alla visita")
    {
        for (const Artwork& art : artworks)
            captions.push_back ({ TextMesh (font, art.name),
                                  TextMesh (font, art.material_name),
                                  TextMesh (font, art.description) });
        for (const char* line : { "W A S D: cammina     E / Q: sali / scendi",
                                  "Click: guarda col mouse (di nuovo per liberarlo)",
                                  "I: ispeziona l'opera che stai guardando",
                                  "H: mostra / nascondi i comandi     Esc: esci" })
            help.emplace_back (font, line);
        for (const char* line : { "Trascina col mouse: gira attorno all'opera",
                                  "Rotellina o W / S: avvicina / allontana",
                                  "A / D: gira     E / Q: sali / scendi",
                                  "I o Esc: torna alla visita     H: comandi" })
            help_inspect.emplace_back (font, line);

        // Tutti i glifi sono ormai nella texture del font: se ne calcolano le
        // MIP-map, cosi' le targhe viste da lontano non sfarfallano
        // (minificazione, vedi lezione sul texture mapping).
        glBindTexture (GL_TEXTURE_2D, font.texture ().getNativeHandle ());
        glGenerateMipmap (GL_TEXTURE_2D);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        float rect[] = { 0,0, 0,0,  1,0, 0,0,  1,1, 0,0,   0,0, 0,0,  1,1, 0,0,  0,1, 0,0 };
        glGenVertexArrays (1, &rect_vao);
        glBindVertexArray (rect_vao);
        glGenBuffers (1, &rect_vbo);
        glBindBuffer (GL_ARRAY_BUFFER, rect_vbo);
        glBufferData (GL_ARRAY_BUFFER, sizeof (rect), rect, GL_STATIC_DRAW);
        glVertexAttribPointer (0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof (float), (void*) 0);
        glEnableVertexAttribArray (0);
        glVertexAttribPointer (1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof (float), (void*) (2 * sizeof (float)));
        glEnableVertexAttribArray (1);
        glBindVertexArray (0);

        mvp_loc         = glGetUniformLocation (shaders.program, "mvp");
        color_loc       = glGetUniformLocation (shaders.program, "color");
        tex_size_loc    = glGetUniformLocation (shaders.program, "tex_size");
        use_texture_loc = glGetUniformLocation (shaders.program, "use_texture");
        tex_loc         = glGetUniformLocation (shaders.program, "tex");
    }

    ~Captions ()
    {
        glDeleteBuffers (1, &rect_vbo);
        glDeleteVertexArrays (1, &rect_vao);
    }

    // inspected: indice dell'opera in ispezione, -1 durante la visita
    void draw (const Scene& scene, unsigned win_w, unsigned win_h, int inspected)
    {
        shaders.use ();

        // texture del font sull'unita' 0. La si chiede a SFML a ogni frame:
        // se SFML dovesse ingrandirla per nuovi glifi, cambierebbe oggetto.
        const sf::Texture& ft = font.texture ();
        glActiveTexture (GL_TEXTURE0);
        glBindTexture (GL_TEXTURE_2D, ft.getNativeHandle ());
        glUniform1i (tex_loc, 0);
        glUniform2f (tex_size_loc, (float) ft.getSize ().x, (float) ft.getSize ().y);

        // trasparenza dei bordi dei glifi; il testo non scrive nello z-buffer
        // (e' appoggiato sulle targhe, gia' disegnate)
        glEnable (GL_BLEND);
        glBlendFunc (GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask (GL_FALSE);
        glDisable (GL_CULL_FACE);

        // 1) testo sulle targhe, nella scena 3D (con z-buffer: le targhe
        //    nascoste da altri oggetti non si vedono)
        const glm::vec4 engraved = {0.93f, 0.86f, 0.66f, 1.0f}; // lettere dorate
        for (size_t i = 0; i < captions.size (); i++) {
            const Artwork& art = scene.artworks[i];
            glm::mat4 plaque = scene.camera.vp * fcg::translation (art.position) * plaque_local (art)
                             * fcg::translation (0.0f, 0.0f, 0.003f); // appena davanti alla targa
            draw_line (captions[i].name, plaque, 0.0f, 0.012f, 0.085f, PLAQUE_W - 0.08f, engraved);
            draw_line (captions[i].material, plaque, 0.0f, -0.085f, 0.055f, PLAQUE_W - 0.08f, engraved);
        }

        // 2) pannelli sullo schermo: proiezione ortografica in pixel della
        //    finestra (origine in basso a sinistra), senza z-buffer
        glDisable (GL_DEPTH_TEST);
        glm::mat4 ortho = glm::ortho (0.0f, (float) win_w, 0.0f, (float) win_h);
        const glm::vec4 white = {1.0f, 1.0f, 1.0f, 1.0f};
        const glm::vec4 panel = {0.0f, 0.0f, 0.0f, 0.55f};

        if (show_help) {
            std::vector<TextMesh>& lines = inspected >= 0 ? help_inspect : help;
            const float px = 19.0f, lh = 26.0f;   // altezza del font e interlinea
            float w = 0.0f;
            for (TextMesh& t : lines) w = std::max (w, t.width * px / Font::SIZE);
            float h = lh * lines.size () + 14.0f;
            draw_rect (ortho, 10.0f, win_h - 10.0f - h, w + 24.0f, h, panel);
            for (size_t i = 0; i < lines.size (); i++)
                draw_line_2d (lines[i], ortho, 22.0f, win_h - 10.0f - lh * (i + 1), px, white);
        }

        // in ispezione il pannello mostra sempre l'opera ispezionata
        int i = inspected >= 0 ? inspected : looked_at (scene);
        if (i >= 0) {
            Caption& c = captions[i];
            float x = 20.0f, w = (float) win_w - 40.0f;
            draw_rect (ortho, x, 20.0f, w, 124.0f, panel);
            // nome in grande, poi il materiale a fianco, la descrizione sotto;
            // se una riga non ci sta nella finestra, la si rimpicciolisce
            float max_w = w - 32.0f;
            float s_name = std::min (36.0f, max_w * 0.6f * Font::SIZE / c.name.width);
            float name_w = c.name.width * s_name / Font::SIZE;
            draw_line_2d (c.name, ortho, x + 16.0f, 100.0f, s_name, white);
            draw_line_2d (c.material, ortho, x + 32.0f + name_w, 100.0f,
                          std::min (24.0f, (max_w - name_w - 16.0f) * Font::SIZE / c.material.width),
                          {0.85f, 0.78f, 0.6f, 1.0f});
            draw_line_2d (c.description, ortho, x + 16.0f, 62.0f,
                          std::min (22.0f, max_w * Font::SIZE / c.description.width), white);
            TextMesh& hint = inspected >= 0 ? hint_inspect : hint_visit;
            draw_line_2d (hint, ortho, x + 16.0f, 32.0f,
                          std::min (17.0f, max_w * Font::SIZE / hint.width), {0.85f, 0.78f, 0.6f, 1.0f});
        }

        // ripristina lo stato usato dalla scena
        glEnable (GL_DEPTH_TEST);
        glEnable (GL_CULL_FACE);
        glDepthMask (GL_TRUE);
        glDisable (GL_BLEND);
    }

    // L'opera "guardata": la piu' vicina entro 3 unita' (in orizzontale), che
    // stia davanti alla camera (angolo con la direzione di vista < ~45 gradi).
    // -1 se non ce n'e' nessuna.
    int looked_at (const Scene& scene)
    {
        glm::vec3 eye = scene.camera.eye ();
        glm::vec3 f = scene.camera.forward ();
        glm::vec2 f2 = glm::vec2 (f.x, f.z);
        if (glm::length (f2) < 1e-3f)
            return -1;   // si guarda dritto in alto o in basso
        f2 = glm::normalize (f2);

        int best = -1;
        float best_d = 3.0f;
        for (size_t i = 0; i < scene.artworks.size (); i++) {
            glm::vec3 p = scene.artworks[i].position;
            glm::vec2 d = glm::vec2 (p.x - eye.x, p.z - eye.z);
            float dist = glm::length (d);
            if (dist < best_d && dist > 1e-3f && glm::dot (d / dist, f2) > 0.7f) {
                best = (int) i;
                best_d = dist;
            }
        }
        return best;
    }

private:
    // Disegna una riga di testo nel piano XY del sistema "frame" (che include
    // gia' la proiezione), centrata in x = cx, con la linea di base a y = y e
    // altezza del font h; se e' piu' larga di max_w la si rimpicciolisce.
    void draw_line (TextMesh& t, const glm::mat4& frame, float cx, float y, float h,
                    float max_w, const glm::vec4& color)
    {
        float s = std::min (h / Font::SIZE, max_w / t.width);
        glm::mat4 mvp = frame * fcg::translation (cx - 0.5f * t.width * s, y, 0.0f) * fcg::scaling (s);
        send (mvp, color, true);
        t.draw ();
    }

    // Riga di testo sullo schermo: (x, y) e' l'inizio della linea di base, in
    // pixel; px e' l'altezza del font in pixel.
    void draw_line_2d (TextMesh& t, const glm::mat4& ortho, float x, float y, float px, const glm::vec4& color)
    {
        glm::mat4 mvp = ortho * fcg::translation (x, y, 0.0f) * fcg::scaling (px / Font::SIZE);
        send (mvp, color, true);
        t.draw ();
    }

    // Rettangolo pieno (sfondo dei pannelli), in pixel.
    void draw_rect (const glm::mat4& ortho, float x, float y, float w, float h, const glm::vec4& color)
    {
        glm::mat4 mvp = ortho * fcg::translation (x, y, 0.0f) * fcg::scaling (w, h, 1.0f);
        send (mvp, color, false);
        glBindVertexArray (rect_vao);
        glDrawArrays (GL_TRIANGLES, 0, 6);
    }

    void send (const glm::mat4& mvp, const glm::vec4& color, bool use_texture)
    {
        glUniformMatrix4fv (mvp_loc, 1, GL_FALSE, &mvp[0][0]);
        glUniform4fv (color_loc, 1, &color[0]);
        glUniform1i (use_texture_loc, use_texture ? 1 : 0);
    }
};


////////////////////
// SFML Callbacks //
////////////////////

void handle (const sf::Event::Resized& resized, Camera& camera)
{
    glViewport (0, 0, resized.size.x, resized.size.y);
    camera.set_window_size (resized.size.x, resized.size.y);
}

// Stato dei tasti di movimento, aggiornato dagli eventi KeyPressed/
// KeyReleased della finestra. Su macOS gli eventi finestra sono piu'
// affidabili del polling globale sf::Keyboard::isKeyPressed (che richiede
// il permesso "Input Monitoring" e altrimenti ritorna sempre "non premuto").
struct MoveKeys { bool w = false, a = false, s = false, d = false, e = false, q = false; };

void handle (const sf::Event::KeyPressed& key, bool& running, MoveKeys& mk, Captions& captions)
{
    switch (key.scancode) {
    case sf::Keyboard::Scancode::Escape: running = false; break;
    case sf::Keyboard::Scancode::H: captions.show_help = !captions.show_help; break;
    case sf::Keyboard::Scancode::W: mk.w = true; break;
    case sf::Keyboard::Scancode::A: mk.a = true; break;
    case sf::Keyboard::Scancode::S: mk.s = true; break;
    case sf::Keyboard::Scancode::D: mk.d = true; break;
    case sf::Keyboard::Scancode::E: mk.e = true; break;
    case sf::Keyboard::Scancode::Q: mk.q = true; break;
    default: break;
    }
}

void handle (const sf::Event::KeyReleased& key, MoveKeys& mk)
{
    switch (key.scancode) {
    case sf::Keyboard::Scancode::W: mk.w = false; break;
    case sf::Keyboard::Scancode::A: mk.a = false; break;
    case sf::Keyboard::Scancode::S: mk.s = false; break;
    case sf::Keyboard::Scancode::D: mk.d = false; break;
    case sf::Keyboard::Scancode::E: mk.e = false; break;
    case sf::Keyboard::Scancode::Q: mk.q = false; break;
    default: break;
    }
}

void handle (sf::Vector2f delta, Camera& camera)
{
    camera.pan_tilt (delta.x, delta.y);
}

void handle (const sf::Event::MouseButtonPressed& mouse_pressed, Camera& camera, sf::Window& window)
{
    if (mouse_pressed.button != sf::Mouse::Button::Left)
        return;
    if (camera.is_inspecting ()) {
        camera.set_dragging (true);   // in ispezione: inizio del trascinamento
        return;
    }
    bool pan_tilt_on = camera.pan_tilt_toggle ();
    window.setMouseCursorGrabbed (pan_tilt_on);
    window.setMouseCursorVisible (!pan_tilt_on);
}


void handle (const sf::Event::MouseButtonReleased& mouse_released, Camera& camera)
{
    if (mouse_released.button == sf::Mouse::Button::Left)
        camera.set_dragging (false);  // fine del trascinamento
}

void handle (const sf::Event::MouseWheelScrolled& wheel, Camera& camera)
{
    camera.dolly (wheel.delta * 0.1f);
}

// Tasto I (o Esc in ispezione): entra in ispezione dell'opera che si sta
// guardando, oppure torna alla visita. inspected e' l'indice dell'opera
// ispezionata (-1 durante la visita).
void toggle_inspection (Scene& scene, Captions& captions, sf::Window& window, int& inspected)
{
    Camera& camera = scene.camera;
    if (camera.is_inspecting ()) {
        camera.stop_inspection ();
        inspected = -1;
        return;
    }
    int i = captions.looked_at (scene);
    if (i < 0)
        return;   // nessuna opera abbastanza vicina davanti a noi
    float side = scene.artworks[i].position.x < 0.0f ? -1.0f : 1.0f;
    camera.start_inspection (scene.artwork_center (i), side);
    inspected = i;
    // il mouse torna libero (in ispezione si trascina)
    window.setMouseCursorGrabbed (false);
    window.setMouseCursorVisible (true);
}


//////////
// Main //
//////////

int main (int argc, char* argv[])
{
    // argomento obbligatorio: cartella in cui si trovano le mesh .off
    if (argc != 2) {
        std::cout << "Uso: " << argv[0] << " <cartella_mesh>/\n"
                  << "  es: " << argv[0] << " build/data/\n";
        return 1;
    }
    std::string dirname = argv[1];
    if (dirname.empty () || dirname.back () != '/')
        dirname.push_back ('/');

    Setup setup;
    sf::Window& window = *setup.window;

    fcg::Shaders shaders (SHADER_VERT, SHADER_FRAG);
    shaders.use ();

    Scene scene (dirname, shaders);
    Captions captions (scene.artworks);

    glEnable (GL_DEPTH_TEST);
    glEnable (GL_CULL_FACE);
    glCullFace (GL_BACK);

    bool running = true;
    sf::Clock clock;
    fcg::RawMouse raw_mouse;
    MoveKeys mk;
    int inspected = -1;
    while (running)
    {
        while (const std::optional event = window.pollEvent ())
        {
            if (event->is<sf::Event::Closed> ())
                running = false;
            else if (const auto* resized = event->getIf<sf::Event::Resized> ())
                handle (*resized, scene.camera);
            else if (const auto* key_pressed = event->getIf<sf::Event::KeyPressed> ()) {
                bool esc = key_pressed->scancode == sf::Keyboard::Scancode::Escape;
                if (key_pressed->scancode == sf::Keyboard::Scancode::I
                    || (esc && scene.camera.is_inspecting ()))
                    toggle_inspection (scene, captions, window, inspected);
                else
                    handle (*key_pressed, running, mk, captions);
            }
            else if (const auto* key_released = event->getIf<sf::Event::KeyReleased> ())
                handle (*key_released, mk);
            else if (const auto* mouse_pressed = event->getIf<sf::Event::MouseButtonPressed> ())
                handle (*mouse_pressed, scene.camera, window);
            else if (const auto* mouse_released = event->getIf<sf::Event::MouseButtonReleased> ())
                handle (*mouse_released, scene.camera);
            else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled> ())
                handle (*wheel, scene.camera);
            else if (const auto* mouse_moved_raw = event->getIf<sf::Event::MouseMovedRaw> ())
                raw_mouse.event (*mouse_moved_raw);
        }
        handle (raw_mouse.delta (), scene.camera);

        float elapsed = clock.restart ().asSeconds ();
        float fwd    = (mk.w ? 1.0f : 0.0f) - (mk.s ? 1.0f : 0.0f);
        float strafe = (mk.d ? 1.0f : 0.0f) - (mk.a ? 1.0f : 0.0f);
        float up     = (mk.e ? 1.0f : 0.0f) - (mk.q ? 1.0f : 0.0f);
        scene.camera.move (fwd, strafe, up, elapsed);

        glClearColor (0.08f, 0.08f, 0.1f, 1.0f);
        shaders.use ();     // la scena usa lo shader di Phong con piu' luci...
        scene.draw ();
        sf::Vector2u ws = window.getSize ();
        captions.draw (scene, ws.x, ws.y, inspected);   // ...le didascalie lo shader del testo
        window.display ();
    }

    return 0;
}
