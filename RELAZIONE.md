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

### Tappa03 — Caricamento mesh OFF + primo piedistallo con un'opera
Introduce il caricamento di mesh 3D in formato OFF (`fcg::Mesh`: lettura
header/vertici/facce e calcolo delle normali per vertice) tramite una
classe `GPUMesh` che possiede VAO/VBO/EBO, normalizza la mesh in un cubo
unitario e sa disegnarsi da sola. Lo shader inline viene sostituito da
`fcg::Shaders`, che carica gli shader da file (`shader_normals`, che colora
in base alle normali: mostra la forma 3D senza bisogno di illuminazione,
che arriverà in una tappa dedicata). La scena mostra un primo piedistallo
(un cubo) con un'opera sopra (il coniglio di Stanford), esplorabile con la
camera in prima persona.

### Tappa04 — Percorso della galleria: pavimento + piu' piedistalli
Primo abbozzo dell'ambiente museo: un pavimento (un grande cubo appiattito)
fa da camminamento e piu' piedistalli sono disposti in sequenza lungo il
percorso, a coppie sinistra/destra, ciascuno con un'opera diversa (teapot,
bunny, dragon, mushroom, apple, sphere). La camera passa a un frustum ampio
(near/far fissi) con velocita' maggiore, adatta a muoversi in un ambiente
esteso invece che attorno a un singolo oggetto.

### Tappa05 — Pareti: chiusura della sala
La galleria viene racchiusa da tre pareti (di fondo, sinistra e destra),
costruite come scatole sottili dal cubo normalizzato, lasciando aperto
l'ingresso: il percorso diventa una vera sala/corridoio invece di
piedistalli su un pavimento isolato. Introdotti due helper, draw_box() (una
scatola da scala e posizione) e draw_room() (composizione dell'ambiente).

### Tappa06 — Illuminazione (Phong)
Si introduce l'illuminazione vera della scena con il modello di Phong
(per-fragment), passando dallo shader_normals allo shader_phong del corso.
Una classe Lights tiene i parametri di una luce puntiforme in posizione fissa
nella sala, della luce ambientale e del materiale, e li invia come uniform; la
camera invia la propria posizione (camera_pos), necessaria al calcolo della
componente speculare. E' il primo passo dell'illuminazione: nelle tappe
successive si avranno luci dedicate per opera e una luce spostabile dal
visitatore.

### Tappa07 — Texture su pavimento e pareti
L'ambiente riceve texture fotografiche: pietra sulle pareti e legno sul
pavimento, seguendo la lezione del corso sul texture mapping. Pavimento e
pareti diventano rettangoli (`TexQuad`) con **UV-mapping**: ogni vertice ha,
oltre a posizione e normale, le coordinate di texture `(s,t)`, che il
rasterizzatore interpola e il fragment shader usa per il *texture look-up*.
Le immagini sono caricate con `sf::Image` (modulo Graphics di SFML) e inviate
in memoria video prima del rendering, con MIP-map per la minificazione e
interpolazione bilineare per la magnificazione. Gli shader
`shader_phong_tex.vert/.frag` estendono il Phong del corso con le coordinate
`(s,t)` e una texture opzionale; piedistalli e opere restano senza texture.

### Tappa08 — Sala grande parametrica, scena gerarchica
Seguendo il Capitolo 3 della scheda del Lab 7 ("Scena contenente diversi
oggetti"), la scena è riorganizzata in modo gerarchico: ogni funzione
`draw_*` riceve la matrice di modellazione genitore (`parent_mm`) e la compone
con la propria; `Scene::draw` parte da una matrice `root` e la passa in
cascata (sala → piedistalli → opere appoggiate sui piedistalli).
`draw_pedestal` restituisce l'altezza della propria cima, come `draw_table` nel
laboratorio, così l'opera si posiziona rispetto al piedistallo. Le misure
della sala sono raccolte in costanti (`ROOM_W`, `ROOM_L`, `ROOM_H`), da cui si
calcolano pareti, pavimento, ripetizione delle texture, posizione dei
piedistalli, della camera e della luce. La sala diventa più grande (10 × 30,
alta 4), chiusa su quattro lati e con soffitto, con i piedistalli su due file
lungo le pareti e spazio per girare attorno a ogni opera.

### Tappa09 — Un materiale per ogni opera
Prima parte dell'estensione "Luci e materiali multipli" proposta nella scheda
del Lab 7, che osserva come la classe `Lights` imponga un solo materiale a
tutta la scena e suggerisce che ogni oggetto ne abbia uno proprio. `Lights`
gestisce ora solo la luce; il materiale (`struct Material`) è una proprietà
dell'oggetto e viene inviato allo shader prima di disegnarlo: piedistalli in
marmo, soffitto in intonaco, opere in porcellana, bronzo, giada, terracotta,
oro e argento. Le opere diventano dati (`struct Artwork`: mesh, materiale,
scala, nome) e `Scene::draw` le dispone con un ciclo invece che con chiamate
scritte a mano, primo passo verso il grafo di scena suggerito nella stessa
scheda.

### Tappa10 — Luci multiple: un faretto per ogni opera
Seconda parte dell'estensione "Luci e materiali multipli" della scheda del
Lab 7, che indica che gli shader di illuminazione devono gestire almeno un
numero fisso di luci e cita, tra i tipi possibili, le luci posizionali e
quelle con cutoff. Il nuovo shader `shader_phong_lights.frag` riceve un array
di al massimo 8 luci e ne somma i contributi (diffusa e speculare) in un
ciclo, mentre la componente ambientale è calcolata una sola volta. Ogni luce è
puntiforme oppure un faretto con cutoff, che illumina solo dentro un cono. La
sala ha due luci generali deboli e un faretto sul soffitto puntato su ogni
opera, come nei musei. La posizione di ogni opera è ora un dato
(`Artwork::position`), calcolato una volta all'avvio, da cui dipendono sia il
piedistallo sia il suo faretto.

### Tappa11 — Didascalie
Ogni opera ha ora, nei suoi dati, anche il materiale e una breve descrizione.
Sul lato di ogni piedistallo rivolto verso il corridoio c'è una targa di bronzo
scuro con il nome e il materiale dell'opera, scritti in lettere dorate.
Avvicinandosi a un'opera e guardandola, in basso sullo schermo compare un
pannello semitrasparente con nome, materiale e descrizione; in alto a sinistra
un riquadro (attivabile col tasto H) riporta i comandi. Il testo si basa sul
Lab 1 (editor di testo), che usa `sf::Font` e `sf::Text`, e sul font Tuffy
fornito con quel laboratorio.

### Tappa12 — Modalità ispezione
Quando si guarda un'opera da vicino, il tasto I passa a una camera orbitale
centrata sull'opera, la stessa del Lab 5 (`04_zoomdolly.cc`): trascinando il
mouse cambiano gli angoli φ e θ dell'orbita, con la rotellina (o W/S) si
cambia la distanza (dolly). Uscendo dall'ispezione si torna esattamente al
punto della visita in cui ci si trovava. Il pannello con la descrizione resta
visibile e i comandi a schermo cambiano con la modalità.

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

- **Testo in un contesto OpenGL core.** Nel Lab 1 il testo si disegna con
  `sf::Text` su una `sf::RenderWindow`; la parte di disegno 2D di SFML, però,
  usa funzioni di OpenGL "compatibility" che non esistono nel contesto core
  4.1 usato dal progetto (necessario su macOS per avere OpenGL 4.1).

## Soluzioni tecniche adottate

- **Header del corso nella cartella-risorse + include path esplicito.** Gli
  header del corso (`glad/gl.h` e `include/*.hh` del namespace `fcg`) sono
  stati messi nella cartella-risorse condivisa `risorse/` (in `risorse/glad/`
  e `risorse/include/`), e per ogni tappa si aggiunge
  `target_include_directories(TappaX PRIVATE ${CMAKE_SOURCE_DIR}/risorse)`.
  Così gli `#include "glad/gl.h"` e `#include "include/..."` usati nei
  laboratori restano invariati, senza alcun path assoluto nel codice.
- **Percorsi delle risorse relativi, senza path assoluti.** Dalla Tappa03 il
  programma carica shader e mesh da file: gli shader sono cercati col path
  relativo `risorse/shaders/...` e la cartella delle mesh è passata da riga
  di comando (`./build/Tappa03 build/data/`), quindi i programmi vanno
  lanciati dalla radice del progetto. Nessun path assoluto.

- **Ripetizione della texture con coordinate (s,t) maggiori di 1.** Come
  nella lezione, per ripetere un'immagine su una superficie grande si
  assegnano ai vertici coordinate oltre l'intervallo [0,1] (ad es. una parete
  lunga 22 ha `s` fino a 22/3), lasciando che il texture look-up le riporti
  nel dominio. I valori sono scelti in proporzione alle dimensioni della
  superficie e al rapporto d'aspetto dell'immagine (3:2), così la texture ha
  la stessa densità su pavimento e pareti e le pietre non si deformano.
- **Immagini non "tileable".** La lezione ricorda che con la modalità repeat
  l'immagine deve essere *tileable* (bordi corrispondenti). Le due foto usate
  non lo sono: per evitare giunture nette si è usata la variante
  `GL_MIRRORED_REPEAT` (ogni ripetizione è specchiata rispetto alla
  precedente). In alternativa si possono usare texture già progettate per
  ripetersi ("seamless").

- **Gerarchia di modellazione invece di posizioni assolute.** Fino alla
  Tappa07 ogni oggetto era disegnato con coordinate assolute nel mondo. Dalla
  Tappa08 si usa lo schema del Lab 7 con le matrici `parent_mm`: spostare un
  piedistallo sposta automaticamente anche la sua opera, e le misure della sala
  sono parametri unici da cui dipende tutto il resto (cambiare la dimensione
  della galleria è una modifica di una riga).

- **Componente ambientale dei materiali.** Nello shader la componente
  ambientale è `material.ambient * light.ambient_val`. Impostando
  `material.ambient` uguale al colore diffuso, la parte in ombra di ogni
  oggetto mantiene il suo colore (più scuro) invece di diventare grigia;
  l'intensità complessiva è regolata dalla sola luce ambientale.

- **Faretti con bordo sfumato.** Per ogni faretto si confronta l'angolo tra
  la direzione luce→frammento e l'asse del cono, usando i coseni (calcolati
  una volta dalla CPU invece che per ogni frammento). Un taglio netto
  all'angolo di cutoff darebbe una macchia di luce dal bordo seghettato; con
  `smoothstep` tra un angolo interno (piena intensità) e uno esterno (zero) il
  bordo è sfumato.
- **Numero fisso di luci.** L'array di luci ha dimensione fissa (8) sia nello
  shader sia nel programma, e il numero di luci effettivamente usate è passato
  come uniform: è la soluzione minima indicata nella scheda del Lab 7. Non
  essendoci ombre (non viste a lezione), la luce di un faretto attraversa
  l'opera e arriva anche al muro dietro.

- **Testo come texture mapping.** Di SFML si usa solo `sf::Font`, che
  rasterizza ogni carattere (glifo) in una texture comune e ne restituisce
  la posizione nella texture, le dimensioni e l'avanzamento orizzontale.
  Una riga di testo diventa una mesh con un rettangolo per carattere, con le
  coordinate di texture del suo glifo (in pixel, normalizzate nello shader
  dividendo per le dimensioni della texture: così restano valide anche se SFML
  ingrandisce la texture per far posto a nuovi glifi). Lo shader `shader_text`
  usa il canale alfa del glifo come trasparenza (blending), per avere bordi
  delle lettere sfumati. Sulla texture del font si calcolano le MIP-map, così
  le targhe viste da lontano non sfarfallano. Il testo delle targhe è
  disegnato nella scena, appena davanti alla targa e senza scrivere nello
  z-buffer; i pannelli sono disegnati sopra la scena con una proiezione
  ortografica in pixel della finestra.

- **Una sola camera con due modalità.** Invece di una seconda classe, la
  `Camera` ha uno stato "ispezione": gli stessi angoli φ e θ che nella visita
  orientano lo sguardo diventano gli angoli dell'orbita, e la matrice di vista
  passa da `rx · ry · T(−posizione)` (prima persona) a
  `T(0,0,−d) · rx · ry · T(−centro dell'opera)` (orbitale, come nel Lab 5).
  Gli angoli della visita vengono salvati all'ingresso e ripristinati
  all'uscita; la posizione nella sala non viene mai modificata. Anche la
  posizione dell'occhio passata allo shader (per la speculare) è calcolata
  dagli stessi angoli, quindi i riflessi restano corretti in entrambe le
  modalità.
- **Limiti dell'orbita.** La distanza massima (1,35) è minore della distanza
  tra opera e parete (1,5), così girando attorno all'opera la camera non
  attraversa il muro; θ è limitato tra −5° e 75° per non guardare l'opera da sotto il
  piedistallo né esattamente dalla verticale.

*(altre scelte non banali verranno aggiunte qui durante lo sviluppo — es.
come si adatta la gestione delle luci da "relativa alla camera" a "fissa
per piedistallo", come si gestisce la rotazione/lo spostamento libero della
luce per le opere scelte, ecc.)*

## Codice e risorse esterne utilizzate

- `CMakeLists.txt` (meccanismo di fetch SFML/GLM + download delle mesh del
  corso) e classe `Setup`: adattati dal materiale dei laboratori del corso
  di Grafica (Lab 4–7, in particolare `05_raw_mouse_input.cc`).
- Classi `Camera` (FPV), `GPUMesh` e i callback SFML: adattati dai
  laboratori (Lab 6–7). La camera orbitale della modalità ispezione (Tappa12)
  segue `04_zoomdolly.cc` del Lab 5.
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
- `risorse/shaders/shader_phong_tex.vert/.frag`: sviluppati per questo
  progetto, estendendo `shader_phong.vert/.frag` del corso; tecnica di texture
  mapping (UV-mapping, repeat, MIP-map, filtraggio bilineare) dalla lezione
  "Grafica 3D raster — Texture mapping" del corso (E. Puppo, 2025/26).
- `risorse/shaders/shader_phong_lights.frag` (Tappa10) e
  `risorse/shaders/shader_text.vert/.frag` (Tappa11): sviluppati per questo
  progetto; il primo estende `shader_phong.frag` del corso con più luci e i
  faretti.
- Font `risorse/fonts/tuffy.ttf` (Tuffy, di Thatcher Ulrich, pubblico
  dominio): dal materiale del Lab 1. Il rendering del testo usa la classe
  `sf::Font` di SFML, come nel Lab 1.
- Texture `risorse/textures/stone_wall.jpg` (file originale
  `1856-51_stone-texture-wall-charcoal-color.jpg`) e
  `risorse/textures/wood_floor.jpg` (file originale `nature-texture-photos.jpg`):
  immagini scaricate dal web. **TODO: indicare sito di provenienza e licenza.**

*(sezione da tenere aggiornata a ogni tappa — qualunque risorsa o codice
non sviluppato autonomamente va segnalato qui, pena l'invalidazione del
progetto)*
