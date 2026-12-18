// Tappa01 — Setup finestra + contesto OpenGL + shader minimo
//
// Obiettivo: verificare l'intera pipeline di build (CMake + fetch di
// SFML/glm/dati del corso + GLAD) disegnando un triangolo colorato.
//
// La classe Setup è ripresa, con adattamenti minimi, da quella definita nei
// laboratori del corso (Lab 4-7, es. 05_raw_mouse_input.cc) — vedi
// RELAZIONE.md, sezione "Codice e risorse esterne utilizzate".

#define GLAD_GL_IMPLEMENTATION
#include "glad/gl.h"
#include <SFML/Window.hpp>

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
                                 "Galleria 3D - Tappa01",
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


//////////////////////////////
// Minimal shader (inline)  //
//////////////////////////////
// Tappa01 non ha ancora bisogno di fcg::Shaders (hot-reload da file): il
// programma è compilato direttamente da due stringhe GLSL, per tenere la
// tappa più semplice possibile. Da Tappa02/Tappa03 in poi si userà
// fcg::Shaders, come nei laboratori.

namespace {

const char* vertex_src = R"GLSL(
#version 410 core
layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_color;
out vec3 v_color;
void main() {
    gl_Position = vec4(in_position, 1.0);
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

    bool running = true;
    while (running)
    {
        while (const std::optional event = window.pollEvent ())
        {
            if (event->is<sf::Event::Closed> ())
                running = false;
            else if (const auto* resized = event->getIf<sf::Event::Resized> ())
                glViewport (0, 0, resized->size.x, resized->size.y);
            else if (const auto* key = event->getIf<sf::Event::KeyPressed> ())
                if (key->scancode == sf::Keyboard::Scancode::Escape)
                    running = false;
        }

        glClearColor (0.08f, 0.08f, 0.1f, 1.0f);
        glClear (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram (program);
        glBindVertexArray (vao);
        glDrawArrays (GL_TRIANGLES, 0, 3);

        window.display ();
    }

    glDeleteVertexArrays (1, &vao);
    glDeleteBuffers (1, &vbo);
    glDeleteProgram (program);

    return 0;
}
