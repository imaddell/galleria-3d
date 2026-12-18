# Relazione — Galleria 3D interattiva

## Cosa si propone di fare il progetto

Un museo/galleria 3D virtuale esplorabile in prima persona. Il visitatore
percorre una sequenza di piedistalli che espongono opere — un mix di
sculture geometriche astratte (composte da primitive) e statue/opere
figurative reali scaricate da archivi open access — ciascuna con
un'illuminazione dedicata pensata per esaltarne la forma. Avvicinandosi a
un'opera compare una didascalia; è possibile passare a una modalità di
ispezione con camera orbitante in cui, oltre a zoomare/muoversi, si può
trascinare il mouse per ruotare la luce attorno all'opera. Alcune opere
hanno luce fissa, altre luce spostabile liberamente dal visitatore. È
inoltre possibile confrontare a runtime i diversi modelli di shading (flat,
Gouraud, Phong) e la scena include un elemento trasparente (blending) e
texture su pavimento/pareti.

## Cosa aggiunge o risolve ciascuna tappa

### Tappa01 — Setup finestra + contesto OpenGL + shader minimo
Crea la finestra SFML con contesto OpenGL 4.1 Core (classe `Setup`,
adattata dal materiale di laboratorio), carica le funzioni OpenGL con
GLAD, compila/linka uno shader minimo (non ancora `fcg::Shaders`) e
disegna un triangolo colorato, per validare l'intera toolchain di build
(CMake + fetch di SFML/GLM/dati del corso) prima di procedere.

### Tappa02 — Camera FPV con raw mouse
Aggiunge una camera in prima persona (paradigma Camera-in-hand): rotazione
pan/tilt guidata dall'input raw del mouse (`fcg::RawMouse`, cross-platform,
con cattura/rilascio del cursore al click sinistro) e traslazione
avanti/indietro (dolly) con la barra spaziatrice (`LAlt` per invertire). Il
triangolo di Tappa01 resta l'unico oggetto in scena, ora trasformato da una
vera matrice view-projection invece di essere disegnato direttamente in
NDC.

*(le tappe successive verranno descritte qui mano a mano che vengono
sviluppate: cosa aggiungono, eventuali difficoltà incontrate e soluzioni
adottate)*

## Problemi riscontrati

- **Risoluzione degli `#include` del corso nella struttura a cartelle.** Nel
  template dei laboratori i file `.cc` stanno nella cartella radice, accanto
  a `glad/` e `include/` (gli header del corso), quindi gli
  `#include "glad/gl.h"` e `#include "include/matrices.hh"` si risolvono "a
  vista". `data.zip`, invece, contiene **solo le mesh** `.off` (viene estratto
  in `build/data/`), non gli header. Organizzando il progetto con una cartella
  per tappa, i `.cc` non sono più accanto agli header e la compilazione
  falliva (header non trovati).

## Soluzioni tecniche adottate

- **Header del corso nella cartella-risorse + include path esplicito.** Gli
  header del corso (`glad/gl.h` e `include/*.hh` del namespace `fcg`) sono
  stati messi nella cartella-risorse condivisa `risorse/` (in `risorse/glad/`
  e `risorse/include/`), e per ogni tappa si aggiunge
  `target_include_directories(TappaX PRIVATE ${CMAKE_SOURCE_DIR}/risorse)`.
  Così gli `#include "glad/gl.h"` e `#include "include/..."` usati nei
  laboratori restano invariati, senza alcun path assoluto nel codice.

*(altre scelte non banali verranno aggiunte qui durante lo sviluppo — es.
come si adatta la gestione delle luci da "relativa alla camera" a "fissa
per piedistallo", come si gestisce la rotazione/lo spostamento libero della
luce per le opere scelte, ecc.)*

## Codice e risorse esterne utilizzate

- `CMakeLists.txt` (meccanismo di fetch SFML/GLM + download delle mesh del
  corso) e classe `Setup` in `Tappa01/Tappa01.cc`: adattati dal materiale
  dei laboratori del corso di Grafica (Lab 4–7, in particolare
  `05_raw_mouse_input.cc`).
- `risorse/glad/gl.h` (GLAD) e `risorse/include/*.hh` (moduli `fcg`:
  `matrices.hh`, `mesh.hh`, `hotshaders.hh`, `trackball.hh`, `rawmouse.hh`):
  materiale del corso, non sviluppato autonomamente, incluso nel repo perché
  necessario alla compilazione.
- Shader flat/Gouraud/Phong/normali in `risorse/shaders/`: materiale del
  corso (Lab 6–7).
- Mesh `.off` di base (cube, sphere, teapot, bunny, dragon, ...): scaricate
  automaticamente in fase di build dall'archivio `data.zip` del corso.
- Modelli delle statue: Smithsonian Open Access / Met Museum Open Access
  (fonte e licenza di ciascun modello da elencare qui una volta scelti e
  convertiti in `.off`).
- Texture pavimento/pareti: da sessioni precedenti del corso (da citare
  singolarmente una volta inserite in `risorse/`).

*(sezione da tenere aggiornata a ogni tappa — qualunque risorsa o codice
non sviluppato autonomamente va segnalato qui, pena l'invalidazione del
progetto)*
