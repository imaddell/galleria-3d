# Galleria 3D interattiva — progetto d'esame Grafica

Museo/galleria virtuale esplorabile in prima persona, con opere (sculture
geometriche astratte + statue reali in formato OFF) esposte su piedistalli
lungo un percorso, illuminazione dedicata per opera, didascalie e una
modalità di ispezione a camera orbitante. Dettagli su cosa fa il progetto
e cosa aggiunge ogni tappa: vedi `RELAZIONE.md`.

## Build (tutte le tappe, un solo comando)

Requisiti: CMake >= 3.5, compilatore C++20, connessione internet alla prima
configurazione (il CMakeLists scarica da solo SFML 3.0.2, GLM 1.0.3 e i dati
del corso — GLAD, header `fcg` e mesh `.off` — nello stesso modo usato nei
laboratori).

```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build
```

Ogni tappa produce un eseguibile separato (`Tappa01`, `Tappa02`, ...)
dentro `build/` (cartella non consegnata).

## Lancio

```bash
./build/Tappa01
```

Dalla tappa in cui si caricano le mesh in poi sarà necessario un argomento
da riga di comando con la cartella dei modelli, come nei laboratori:

```bash
./build/TappaNN <dirname>/
```

*(questa sezione va aggiornata ogni volta che una tappa cambia la riga di
comando o aggiunge risorse da passare al programma)*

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

*(da espandere a ogni tappa: switch shading, modalità ispezione, rotazione
luce, ecc.)*

## Struttura del repository

```
galleria3d/
├── CMakeLists.txt     # fetch SFML/glm/dati del corso + un add_executable per tappa
├── README.md          # questo file
├── RELAZIONE.md       # cosa fa il progetto, cosa aggiunge ogni tappa, problemi/soluzioni, crediti
├── risorse/           # risorse condivise fra le tappe (shader, texture, modelli propri)
│   └── shaders/       # shader_*.vert/frag dei laboratori, riusati dalla tappa che ne ha bisogno
├── Tappa01/
│   └── Tappa01.cc      # finestra + contesto OpenGL + triangolo colorato
├── Tappa02/
│   └── Tappa02.cc      # + camera FPV con raw mouse (pan/tilt, dolly)
└── ...
```

Si segue l'organizzazione manuale "a cartelle" prevista dalle linee guida
del corso: ogni tappa è una cartella con i propri sorgenti/header,
ottenuta copiando quella precedente e aggiungendo una funzionalità; il
`CMakeLists.txt` di root resta unico e aggiunge un `add_executable` per
ogni tappa via via che viene creata, così da avere sempre tutte le
versioni intermedie accessibili e compilabili insieme con un solo
comando, come richiesto.
