# CMakeLists.txt — Galleria 3D interattiva (progetto d'esame Grafica)
#
# Struttura e meccanismo di download (fetch di SFML/glm/dati dei laboratori)
# adattati dal CMakeLists.txt fornito dal docente per i laboratori del corso
# (Lab 4-7): vedi RELAZIONE.md, sezione "Codice e risorse esterne utilizzate".

cmake_minimum_required(VERSION 3.5...4.0)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "Minimum policy version for all subprojects")

project(Galleria3D LANGUAGES CXX)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# Genera build/compile_commands.json: serve all'editor (VS Code / clangd) per
# conoscere include path e opzioni di compilazione, e non segnalare falsi errori.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

#############################################################
### Dati del corso: mesh .off scaricate in build/data/    ###
### (stesso archivio data.zip usato nei laboratori)        ###
#############################################################

set(FETCH_CONTENT_NAME "content")
set(DOWNLOAD_FILENAME "data.zip")
FetchContent_Declare(
    ${FETCH_CONTENT_NAME}
    URL https://www.dropbox.com/scl/fi/xgg0udmvwfp92r34c1oor/data.zip?rlkey=s0vnvqe7qzwyk7lmf58vg4bno&dl=1
    DOWNLOAD_NAME ${DOWNLOAD_FILENAME}
    DOWNLOAD_NO_EXTRACT TRUE
    SOURCE_DIR ${CMAKE_BINARY_DIR}/
)
FetchContent_MakeAvailable(${FETCH_CONTENT_NAME})

execute_process(
    COMMAND ${CMAKE_COMMAND} -E tar -xzf "${CMAKE_BINARY_DIR}/${DOWNLOAD_FILENAME}"
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)
file(REMOVE_RECURSE "${CMAKE_BINARY_DIR}/_deps/${FETCH_CONTENT_NAME}-build")
file(REMOVE_RECURSE "${CMAKE_BINARY_DIR}/_deps/${FETCH_CONTENT_NAME}-tmp")

# Le mesh finiscono in ${CMAKE_BINARY_DIR}/data/ (cube.off, sphere.off, ...).
# Serviranno dalla tappa che carica le mesh in poi (fcg::Mesh): il programma
# le cerchera' con un path passato da riga di comando, come nei laboratori.

############################
### Library dependencies ###
############################

FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
)
FetchContent_MakeAvailable(glm)

add_library(common INTERFACE)
target_compile_features(common INTERFACE cxx_std_20)
target_compile_options(common INTERFACE
  $<$<OR:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:AppleClang>,$<CXX_COMPILER_ID:GNU>>: -Wall -DGL_SILENCE_DEPRECATION>
  $<$<CXX_COMPILER_ID:MSVC>: /W4>
)

find_package(OpenGL REQUIRED)

if(APPLE)
    find_library(CORE_GRAPHICS_LIB CoreGraphics REQUIRED)
endif()

###############################
### Sources and executables ###
###############################
# Una tappa = un eseguibile autonomo e compilabile, come richiesto dal
# regolamento d'esame. Ogni tappa parte dal codice della precedente e
# aggiunge una funzionalita' (vedi RELAZIONE.md per il dettaglio).
#
# Gli header del corso (glad/gl.h e include/*.hh del namespace fcg) stanno
# nella cartella-risorse condivisa risorse/: nel template dei laboratori i
# .cc li trovano "a vista" perche' stanno nella stessa cartella, qui invece
# ogni tappa ha la sua cartella, quindi si aggiunge risorse/ agli include
# path con -I cosi' gli #include "glad/gl.h" e "include/..." restano
# invariati (vedi RELAZIONE.md, "Soluzioni tecniche adottate").

add_executable(Tappa01 Tappa01/Tappa01.cc)
target_include_directories(Tappa01 PRIVATE ${CMAKE_SOURCE_DIR}/risorse)
target_link_libraries(Tappa01 PRIVATE common SFML::Window OpenGL::GL glm::glm-header-only)

add_executable(Tappa02 Tappa02/Tappa02.cc)
target_include_directories(Tappa02 PRIVATE ${CMAKE_SOURCE_DIR}/risorse)
target_link_libraries(Tappa02 PRIVATE common SFML::Window OpenGL::GL glm::glm-header-only ${CORE_GRAPHICS_LIB})

add_executable(Tappa03 Tappa03/Tappa03.cc)
target_include_directories(Tappa03 PRIVATE ${CMAKE_SOURCE_DIR}/risorse)
target_link_libraries(Tappa03 PRIVATE common SFML::Window OpenGL::GL glm::glm-header-only ${CORE_GRAPHICS_LIB})

add_executable(Tappa04 Tappa04/Tappa04.cc)
target_include_directories(Tappa04 PRIVATE ${CMAKE_SOURCE_DIR}/risorse)
target_link_libraries(Tappa04 PRIVATE common SFML::Window OpenGL::GL glm::glm-header-only ${CORE_GRAPHICS_LIB})

add_executable(Tappa05 Tappa05/Tappa05.cc)
target_include_directories(Tappa05 PRIVATE ${CMAKE_SOURCE_DIR}/risorse)
target_link_libraries(Tappa05 PRIVATE common SFML::Window OpenGL::GL glm::glm-header-only ${CORE_GRAPHICS_LIB})

add_executable(Tappa06 Tappa06/Tappa06.cc)
target_include_directories(Tappa06 PRIVATE ${CMAKE_SOURCE_DIR}/risorse)
target_link_libraries(Tappa06 PRIVATE common SFML::Window OpenGL::GL glm::glm-header-only ${CORE_GRAPHICS_LIB})

# Da Tappa07 serve anche il modulo Graphics di SFML (sf::Image per caricare le texture)
add_executable(Tappa07 Tappa07/Tappa07.cc)
target_include_directories(Tappa07 PRIVATE ${CMAKE_SOURCE_DIR}/risorse)
target_link_libraries(Tappa07 PRIVATE common SFML::Graphics SFML::Window OpenGL::GL glm::glm-header-only ${CORE_GRAPHICS_LIB})

add_executable(Tappa08 Tappa08/Tappa08.cc)
target_include_directories(Tappa08 PRIVATE ${CMAKE_SOURCE_DIR}/risorse)
target_link_libraries(Tappa08 PRIVATE common SFML::Graphics SFML::Window OpenGL::GL glm::glm-header-only ${CORE_GRAPHICS_LIB})

add_executable(Tappa09 Tappa09/Tappa09.cc)
target_include_directories(Tappa09 PRIVATE ${CMAKE_SOURCE_DIR}/risorse)
target_link_libraries(Tappa09 PRIVATE common SFML::Graphics SFML::Window OpenGL::GL glm::glm-header-only ${CORE_GRAPHICS_LIB})

add_executable(Tappa10 Tappa10/Tappa10.cc)
target_include_directories(Tappa10 PRIVATE ${CMAKE_SOURCE_DIR}/risorse)
target_link_libraries(Tappa10 PRIVATE common SFML::Graphics SFML::Window OpenGL::GL glm::glm-header-only ${CORE_GRAPHICS_LIB})

add_executable(Tappa11 Tappa11/Tappa11.cc)
target_include_directories(Tappa11 PRIVATE ${CMAKE_SOURCE_DIR}/risorse)
target_link_libraries(Tappa11 PRIVATE common SFML::Graphics SFML::Window OpenGL::GL glm::glm-header-only ${CORE_GRAPHICS_LIB})

add_executable(Tappa12 Tappa12/Tappa12.cc)
target_include_directories(Tappa12 PRIVATE ${CMAKE_SOURCE_DIR}/risorse)
target_link_libraries(Tappa12 PRIVATE common SFML::Graphics SFML::Window OpenGL::GL glm::glm-header-only ${CORE_GRAPHICS_LIB})

# add_executable aggiuntivi via via che si procede: Tappa03, Tappa04, ...
# Ogni tappa e' una copia della precedente rinominata, con le sue modifiche.
