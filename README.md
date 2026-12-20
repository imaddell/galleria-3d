# Galleria 3D interattiva — progetto d'esame Grafica

Museo/galleria virtuale esplorabile in prima persona, con opere (sculture
geometriche astratte + statue reali in formato OFF) esposte su piedistalli
lungo un percorso, illuminazione dedicata per opera, didascalie e una
modalità di ispezione a camera orbitante. Dettagli su cosa fa il progetto
e cosa aggiunge ogni tappa: vedi `RELAZIONE.md`.

## Build (tutte le tappe, un solo comando)

Requisiti: CMake >= 3.5, compilatore C++20, connessione internet alla prima
configurazione (il CMakeLists scarica da solo SFML 3.0.2, GLM 1.0.3 e i dati
del corso — le mesh `.off` — nello stesso modo usato nei laboratori).

```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build
```

Ogni tappa produce un eseguibile separato (`Tappa01`, `Tappa02`, ...)
dentro `build/` (cartella non consegnata).

## Lancio

I comandi vanno lanciati **dalla radice del progetto** (così gli shader in
`risorse/` vengono trovati).

```bash
./build/Tappa01            # nessun argomento
./build/Tappa02            # nessun argomento
./build/Tappa03 build/data/   # richiede la cartella delle mesh .off
./build/Tappa04 build/data/   # idem (galleria con piu' piedistalli)
./build/Tappa05 build/data/   # idem (sala con pareti)
./build/Tappa06 build/data/   # idem (sala illuminata, Phong)
./build/Tappa07 build/data/   # idem (texture su pavimento e pareti)
./build/Tappa08 build/data/   # idem (sala grande, scena gerarchica)
./build/Tappa09 build/data/   # idem (un materiale per ogni opera)
./build/Tappa10 build/data/   # idem (luci multiple: un faretto per opera)
./build/Tappa11 build/data/   # idem (didascalie)
./build/Tappa12 build/data/   # idem (modalità ispezione)
```

Dalla Tappa03 in poi il programma carica mesh `.off`: va passata la
cartella che le contiene. Lo script di build le scarica in `build/data/`,
quindi l'argomento è `build/data/`.

## Comandi UI

### Tappa01
| Input | Azione |
|---|---|
| Chiusura finestra / `Esc` | Esce dal programma |

### Tappa02 (aggiunge quanto segue a Tappa01)
| Input | Azione |
|---|---|
| Click sinistro del mouse | Attiva/disattiva la cattura del mouse e la rotazione della vista (toggle) |
| Movimento del mouse (a cattura attiva) | Pan/tilt della camera (orientamento dello sguardo) |
| Barra spaziatrice (tenuta premuta) | Dolly in avanti lungo la direzione di vista |
| `LAlt` + barra spaziatrice | Dolly all'indietro |

### Tappa03 (navigazione in stile FPS)
La scena mostra un piedistallo con un'opera (una mesh 3D) sopra, colorata in
base alle normali. Controlli:

| Input | Azione |
|---|---|
| Click sinistro del mouse | Attiva/disattiva la cattura del mouse e la rotazione della vista (toggle) |
| Movimento del mouse (a cattura attiva) | Pan/tilt della camera (orientamento dello sguardo) |
| `W` / `S` | Avanti / indietro |
| `A` / `D` | Spostamento laterale (strafe) sinistra / destra |
| `E` / `Q` | Sali / scendi |
| `Esc` / chiusura finestra | Esce dal programma |

### Tappa04
Stessi comandi di Tappa03 (navigazione FPS: click per guardare, WASD per
muoversi, E/Q su/giu'). La scena e' ora un percorso di galleria: un
pavimento e piu' piedistalli disposti in sequenza, ciascuno con un'opera
diversa.

### Tappa05
Stessi comandi. La sala e' ora chiusa da tre pareti (fondo, sinistra,
destra), con l'ingresso aperto: si cammina dentro un vero corridoio.

### Tappa06
Stessi comandi. La scena e' ora illuminata con il modello di Phong: una luce
fissa nella sala, con ombreggiatura e riflessi speculari, al posto della
colorazione per-normale.

### Tappa07
Stessi comandi. Pavimento in legno e pareti in pietra (texture).

### Tappa08
Stessi comandi. La galleria e' una sala grande e chiusa (10 x 30, alta 4,
con soffitto); si parte vicino all'ingresso, con i piedistalli su due file
lungo le pareti.

### Tappa09
Stessi comandi. Ogni opera ha il proprio materiale (porcellana, bronzo, giada,
terracotta, oro, argento) e i piedistalli sono in marmo.

### Tappa10
Stessi comandi. Illuminazione da museo: due luci generali deboli e un faretto
dal soffitto puntato su ogni opera.

### Tappa11
Stessi comandi di movimento, più:

| Comando | Azione |
|---|---|
| H | Mostra / nasconde il riquadro dei comandi (in alto a sinistra) |

Ogni piedistallo ha una targa con nome e materiale dell'opera. Avvicinandosi a
un'opera (meno di 3 unità) e guardandola, in basso compare un pannello con il
nome e una breve descrizione.

### Tappa12
Comandi della visita come in Tappa11, più **I** per ispezionare l'opera che si
sta guardando da vicino (quando compare il pannello in basso). In ispezione:

| Comando | Azione |
|---|---|
| Trascinamento col tasto sinistro | Gira attorno all'opera |
| Rotellina, W / S | Avvicina / allontana |
| A / D | Gira attorno all'opera in orizzontale |
| E / Q | Sale / scende sull'orbita |
| I oppure Esc | Torna alla visita, nel punto in cui si era |
| H | Mostra / nasconde i comandi |

*(da espandere a ogni tappa: illuminazione, didascalie, modalità ispezione,
switch shading, ecc.)*

## Struttura del repository

```
progetto_fcg/
├── CMakeLists.txt     # fetch SFML/glm + download mesh del corso, un add_executable per tappa
├── README.md          # questo file
├── RELAZIONE.md       # cosa fa il progetto, cosa aggiunge ogni tappa, problemi/soluzioni, crediti
├── risorse/           # risorse condivise fra le tappe
│   ├── glad/          # glad/gl.h (materiale del corso)
│   ├── include/       # header fcg: matrices, mesh, hotshaders, trackball, rawmouse (materiale del corso)
│   ├── fonts/         # tuffy.ttf (font del Lab 1, pubblico dominio)
│   ├── shaders/       # shader_*.vert/frag (del corso) + shader_phong_tex, shader_phong_lights, shader_text (nostri)
│   └── textures/      # immagini per pavimento e pareti
├── Tappa01/
│   └── Tappa01.cc      # finestra + contesto OpenGL + triangolo colorato
├── Tappa02/
│   └── Tappa02.cc      # + camera FPV con raw mouse (pan/tilt, dolly)
├── Tappa03/
│   └── Tappa03.cc      # + caricamento mesh OFF (fcg::Mesh/GPUMesh, fcg::Shaders) e piedistallo con opera
├── Tappa04/
│   └── Tappa04.cc      # + percorso della galleria: pavimento e piu' piedistalli con opere
├── Tappa05/
│   └── Tappa05.cc      # + pareti (fondo/sinistra/destra): la sala si chiude
├── Tappa06/
│   └── Tappa06.cc      # + illuminazione Phong (luce fissa + materiale)
├── Tappa07/
│   └── Tappa07.cc      # + texture su pavimento (legno) e pareti (pietra)
├── Tappa08/
│   └── Tappa08.cc      # + sala grande parametrica, scena gerarchica (parent_mm)
├── Tappa09/
│   └── Tappa09.cc      # + un materiale per ogni oggetto (opere, piedistalli, soffitto)
├── Tappa10/
│   └── Tappa10.cc      # + luci multiple: luci generali + un faretto (spot) per ogni opera
├── Tappa11/
│   └── Tappa11.cc      # + didascalie: targhe sui piedistalli, pannello informativo e comandi a schermo
├── Tappa12/
│   └── Tappa12.cc      # + modalità ispezione: camera orbitale attorno a un'opera (Lab 5)
└── ...
```

Si segue l'organizzazione manuale "a cartelle" prevista dalle linee guida
del corso: ogni tappa è una cartella con i propri sorgenti, ottenuta
copiando quella precedente e aggiungendo una funzionalità; il
`CMakeLists.txt` di root resta unico e aggiunge un `add_executable` per ogni
tappa, così da avere tutte le versioni intermedie accessibili e compilabili
insieme con un solo comando.
