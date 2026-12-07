# Audio Diagnostica

Analizzatore audio che mostra **dove** sono i problemi tecnici di mix e master in un brano, una canzone o una colonna sonora, confrontando le misure con il genere musicale scelto.

Esiste in due forme, installate dallo stesso installer:

- **App per Windows**: carichi un file audio (WAV, FLAC, MP3, OGG, M4A) e vedi i problemi sulla linea del tempo.
- **Plugin VST3** per FL Studio e gli altri DAW: cattura l'audio che lo attraversa durante la riproduzione e lo analizza, indicando la posizione nel brano.

L'audio non lascia mai il computer: tutta l'analisi avviene in locale.

## Cosa controlla

| Area | Controlli |
|---|---|
| Livello | clipping, picco reale (stima 4×), loudness integrato in LUFS (ITU-R BS.1770) |
| Dinamica | master troppo compresso, sezioni schiacciate, sbalzi di volume tra le sezioni (LRA) |
| Timbro | sette bande di frequenza rispetto al genere, risonanze strette, banda limitata da file compressi |
| Stereo | canali in controfase, bassi non centrati, sbilanciamento sinistra/destra |
| Tecnici | buchi di segnale, finale troncato, silenzi lunghi, DC offset |

Generi di riferimento: Pop, Rock, Metal, Argent Metal, Elettronica/Dance, Hip-hop/Trap, R&B/Soul, Acustica/Folk, Jazz, Classica/Orchestrale, Colonna sonora, Ambient/Lo-fi.

Il profilo **Argent Metal** (lo stile creato da Mick Gordon per *Doom*) è ricavato dalle misure di sette brani di riferimento: *Rip & Tear*, *BFG Division*, *Cyberdemon*, *Hellwalker*, *Harbinger* e *Demonic Corruption* di Mick Gordon, e *Rebirth* di Andromida. Poiché il genere alterna sezioni piene e sezioni spoglie, il controllo del timbro sulle singole sezioni è più tollerante che negli altri generi.

I file FLAC con copertina o tag fuori norma (per esempio quelli scritti da alcuni programmi per DJ) vengono letti comunque: l'app ignora i metadati e analizza solo l'audio.

Gli intervalli per genere sono **convenzioni indicative**, non regole: un valore fuori intervallo è un punto da ascoltare, non un errore certo. Lo strumento trova problemi tecnici misurabili e non giudica composizione, arrangiamento o esecuzione.

## Installazione

Scarica `AudioDiagnostica-Setup.exe` dall'[ultima release](https://github.com/WaxStefanoMusic/Audio.Diagnostica/releases/latest) ed eseguilo.

- L'app va in `Programmi\Audio Diagnostica`.
- Il plugin va in `Programmi\Common Files\VST3\Audio Diagnostica.vst3`.
- Serve Windows 10 o 11 a 64 bit con Microsoft Edge WebView2 Runtime (già incluso in Windows 11).

L'installer non è firmato digitalmente: Windows SmartScreen può mostrare un avviso al primo avvio.

## Uso in FL Studio

1. In FL Studio apri *Options → Manage plugins* e premi *Find installed plugins*: compare **Audio Diagnostica** (WaxStefano Music) tra gli effetti.
2. Metti il plugin nell'**ultimo slot del canale Master**.
3. Premi **Avvia cattura** e fai partire il brano dall'inizio, in modalità *Song*.
4. Ferma la riproduzione: l'analisi parte da sola.

I tempi mostrati sono la posizione nel brano: porta lì il cursore di FL Studio per ascoltare il punto. Se durante la cattura il DAW fa un loop o un salto, i tempi vengono contati dall'inizio della cattura. Il plugin non modifica l'audio e cattura fino a 15 minuti.

## Interfaccia

La finestra dell'app e quella del plugin si ridimensionano liberamente. L'interfaccia si riorganizza quando lo spazio è poco e si ingrandisce in proporzione quando la finestra è grande, a qualunque risoluzione e scala DPI. La dimensione della finestra del plugin viene salvata nel progetto.

## Aggiornamenti automatici

A ogni aggiornamento del ramo `main`, GitHub Actions compila app e plugin, crea l'installer e pubblica una nuova release con versione `major.minor.<numero build>`.

- L'**app** controlla l'ultima release a ogni avvio; se è più recente scarica l'installer, lo avvia in modalità silenziosa (Windows chiede la conferma di amministratore) e riparte aggiornata.
- Il **plugin** segnala che esiste una versione nuova; a installarla è l'app, a DAW chiuso.

L'installer viene accettato solo se arriva dalle release di questa repository e se dimensione e impronta SHA-256 coincidono con quelle pubblicate da GitHub.

Per cambiare il numero di versione principale modifica il file `VERSION` (per esempio `1.1.0`).

## Compilazione

Requisiti: Windows, Visual Studio con il carico di lavoro *Sviluppo di applicazioni desktop con C++*, e Inno Setup 6 per l'installer.

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Installer
```

Lo script scarica l'SDK WebView2 da NuGet, JUCE 8.0.4 da GitHub, compila e produce `build\installer\AudioDiagnostica-Setup.exe`.

## Struttura

| Percorso | Contenuto |
|---|---|
| `ui/index.html` | Interfaccia e motore di analisi: una sola pagina, usata dall'app, dal plugin e dal browser |
| `src/WebUI.*` | La pagina dentro una WebView2, collegata al codice nativo |
| `src/Updater.*` | Controllo e download degli aggiornamenti |
| `src/app/` | App per Windows |
| `src/plugin/` | Plugin VST3 e cattura dell'audio |
| `installer/` | Script Inno Setup e icona |
| `scripts/` | Script di compilazione |
| `.github/workflows/` | Build e release automatiche |

## Licenza

[GNU AGPL v3](LICENSE). Il progetto usa [JUCE](https://juce.com), disponibile con licenza AGPLv3 o commerciale.
