// Tappa02 — Camera FPV con raw mouse input
//
// Aggiunge rispetto a Tappa01: una camera in prima persona (paradigma
// Camera-in-hand) con rotazione pan/tilt guidata dall'input raw del mouse
// (fcg::RawMouse, cross-platform) e traslazione avanti/indietro (dolly)
// con la barra spaziatrice (+LAlt per invertire). Il triangolo di Tappa01
// resta l'unico oggetto in scena, ora trasformato da una vera matrice
// view-projection invece di essere disegnato direttamente in NDC.
//
// Classe Setup, Camera e il main loop sono adattati, con semplificazioni
// (niente Lights/Scene/mesh: arrivano in Tappa03/Tappa05), dal materiale
// dei laboratori del corso (Lab 4-7, in particolare 04_first_person_view.cc
// e 05_raw_mouse_input.cc) - vedi RELAZIONE.md.

#define GLAD_GL_IMPLEMENTATION
#include "glad/gl.h"
#include <SFML/Window.hpp>
#include <glm/mat4x4.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/trigonometric.hpp>

#include "include/matrices.hh"
#include "include/rawmouse.hh"

#include <iostream>
#include <string>
#include <cstdlib>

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
                                 "Galleria 3D - Tappa02",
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
// Versione semplificata di quella del Lab 7: solo i parametri e i metodi
// che servono per il movimento FPV; niente ancora location/uniform per le
// luci (arrivano con la classe Scene in Tappa05).

class Camera
{
public:
    glm::mat4 v;
    glm::mat4 inv_v;
    glm::mat4 vp;

private:
    /** Parametri intrinseci **/
    const float normal_fd = 50.0 / 18.0;
    float fd = normal_fd;  // distanza focale
    float ar = 1.0;        // aspect ratio

    /** Parametri estrinseci **/
    glm::vec3 camera_pos = {0.0, 0.0, 2.0};
    float phi_deg = 0.0;
    float theta_deg = 0.0;

    /** Movimento **/
    const float dolly_speed = 1.0;
    bool dolly_on = false;
    bool forward = false;
    bool pan_tilt_on = false;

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

    void pan_tilt (float dx, float dy)
    {
        if (!pan_tilt_on)
            return;

        phi_deg += dx * 0.1;
        theta_deg += dy * 0.1;
        theta_deg = theta_deg > 90.0 ? 90.0 : theta_deg;
        theta_deg = theta_deg < -90.0 ? -90.0 : theta_deg;
        view_projection ();
    }

    void dolly_start (bool fw)
    {
        forward = fw;
        dolly_on = true;
    }

    void dolly_stop ()
    {
        dolly_on = false;
    }

    void dolly (float delta)
    {
        if (!dolly_on)
            return;

        float ds = forward ? -dolly_speed : dolly_speed;
        float r = delta * ds;

        float phi_rad = glm::radians (phi_deg);
        float ps = glm::sin (phi_rad);
        float pc = glm::cos (phi_rad);
        float theta_rad = glm::radians (theta_deg);
        float ts = glm::sin (theta_rad);
        float tc = glm::cos (theta_rad);
        camera_pos.x += r * tc * -ps;
        camera_pos.z += r * tc * pc;
        camera_pos.y += r * ts;

        view_projection ();
    }

    void view_projection ()
    {
        const glm::vec3 cp = camera_pos;
        float od = glm::distance ({0.0, 0.0, 0.0}, cp);
        float ncp = od - 4.0;
        if (ncp < 0.0001)
            ncp = 0.0001;
        float fcp = od + 4.0;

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

        v = rx * ry * t;
        vp = pr * v;
        inv_v = glm::inverse (v);
    }
};


//////////////////////////////
// Minimal shader (inline)  //
//////////////////////////////
// Resta inline come in Tappa01 (non ancora fcg::Shaders): l'unica novita'
// e' la uniform "vp" applicata alla posizione del vertice.

namespace {

const char* vertex_src = R"GLSL(
#version 410 core
layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_color;
out vec3 v_color;
uniform mat4 vp;
void main() {
    gl_Position = vp * vec4(in_position, 1.0);
    v_color = in_color;
}
)GLSL";

const char* fragment_src = R"GLSL(
#version 410 core
in vec3 v_color;
out vec4 out_color;
void main() {
    out_color = vec4(v_color, 1.0);
}
)GLSL";

GLuint compile_shader (GLenum type, const char* source)
{
    GLuint shader = glCreateShader (type);
    glShaderSource (shader, 1, &source, nullptr);
    glCompileShader (shader);

    GLint success = 0;
    glGetShaderiv (shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint log_length = 0;
        glGetShaderiv (shader, GL_INFO_LOG_LENGTH, &log_length);
        std::string log (log_length, '\0');
        glGetShaderInfoLog (shader, log_length, nullptr, log.data ());
        std::cerr << "Shader compile error:\n" << log << std::endl;
        exit (1);
    }
    return shader;
}

GLuint link_program (GLuint vert, GLuint frag)
{
    GLuint program = glCreateProgram ();
    glAttachShader (program, vert);
    glAttachShader (program, frag);
    glLinkProgram (program);

    GLint success = 0;
    glGetProgramiv (program, GL_LINK_STATUS, &success);
    if (!success) {
        GLint log_length = 0;
        glGetProgramiv (program, GL_INFO_LOG_LENGTH, &log_length);
        std::string log (log_length, '\0');
        glGetProgramInfoLog (program, log_length, nullptr, log.data ());
        std::cerr << "Shader link error:\n" << log << std::endl;
        exit (1);
    }
    return program;
}

}  // namespace


////////////////////
// SFML Callbacks //
////////////////////

void handle (const sf::Event::Resized& resized, Camera& camera)
{
    glViewport (0, 0, resized.size.x, resized.size.y);
    camera.set_window_size (resized.size.x, resized.size.y);
}

void handle (const sf::Event::KeyPressed& key, bool& running, Camera& camera)
{
    switch (key.scancode) {
    case sf::Keyboard::Scancode::Escape:
        running = false;
        return;
    case sf::Keyboard::Scancode::Space:
        camera.dolly_start (!sf::Keyboard::isKeyPressed (sf::Keyboard::Key::LAlt));
        return;
    default:
        return;
    }
}

void handle (const sf::Event::KeyReleased& key, Camera& camera)
{
    switch (key.scancode) {
    case sf::Keyboard::Scancode::Space:
        camera.dolly_stop ();
        return;
    default:
        return;
    }
}

void handle (sf::Vector2f delta, Camera& camera)
{
    camera.pan_tilt (delta.x, delta.y);
}

void handle (const sf::Event::MouseButtonPressed& mouse_pressed, Camera& camera, sf::Window& window)
{
    if (mouse_pressed.button == sf::Mouse::Button::Left) {
        bool pan_tilt_on = camera.pan_tilt_toggle ();
        window.setMouseCursorGrabbed (pan_tilt_on);
        window.setMouseCursorVisible (!pan_tilt_on);
    }
}


//////////
// Main //
//////////

int main ()
{
    Setup setup;
    sf::Window& window = *setup.window;

    GLuint vert = compile_shader (GL_VERTEX_SHADER, vertex_src);
    GLuint frag = compile_shader (GL_FRAGMENT_SHADER, fragment_src);
    GLuint program = link_program (vert, frag);
    glDeleteShader (vert);
    glDeleteShader (frag);
    GLint vp_loc = glGetUniformLocation (program, "vp");

    // Triangolo: posizione (vec3) + colore (vec3), interleaved
    float vertices[] = {
        // x,     y,    z,     r,    g,    b
         0.0f,  0.5f, 0.0f,  1.0f, 0.2f, 0.2f,
        -0.5f, -0.5f, 0.0f,  0.2f, 1.0f, 0.2f,
         0.5f, -0.5f, 0.0f,  0.2f, 0.2f, 1.0f,
    };

    GLuint vao = 0, vbo = 0;
    glGenVertexArrays (1, &vao);
    glGenBuffers (1, &vbo);

    glBindVertexArray (vao);
    glBindBuffer (GL_ARRAY_BUFFER, vbo);
    glBufferData (GL_ARRAY_BUFFER, sizeof (vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer (0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof (float), (void*) 0);
    glEnableVertexAttribArray (0);
    glVertexAttribPointer (1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof (float), (void*) (3 * sizeof (float)));
    glEnableVertexAttribArray (1);

    glBindVertexArray (0);
    glEnable (GL_DEPTH_TEST);

    Camera camera (Setup::window_width, Setup::window_height);

    bool running = true;
    sf::Clock clock;
    fcg::RawMouse raw_mouse;
    while (running)
    {
        while (const std::optional event = window.pollEvent ())
        {
            if (event->is<sf::Event::Closed> ())
                running = false;
            else if (const auto* resized = event->getIf<sf::Event::Resized> ())
                handle (*resized, camera);
            else if (const auto* key_pressed = event->getIf<sf::Event::KeyPressed> ())
                handle (*key_pressed, running, camera);
            else if (const auto* key_released = event->getIf<sf::Event::KeyReleased> ())
                handle (*key_released, camera);
            else if (const auto* mouse_pressed = event->getIf<sf::Event::MouseButtonPressed> ())
                handle (*mouse_pressed, camera, window);
            else if (const auto* mouse_moved_raw = event->getIf<sf::Event::MouseMovedRaw> ())
                raw_mouse.event (*mouse_moved_raw);
        }
        handle (raw_mouse.delta (), camera);

        float elapsed = clock.restart ().asSeconds ();
        camera.dolly (elapsed);

        glClearColor (0.08f, 0.08f, 0.1f, 1.0f);
        glClear (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram (program);
        glUniformMatrix4fv (vp_loc, 1, GL_FALSE, &camera.vp[0][0]);
        glBindVertexArray (vao);
        glDrawArrays (GL_TRIANGLES, 0, 3);

        window.display ();
    }

    glDeleteVertexArrays (1, &vao);
    glDeleteBuffers (1, &vbo);
    glDeleteProgram (program);

    return 0;
}
