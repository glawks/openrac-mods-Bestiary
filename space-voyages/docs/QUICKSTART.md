# Quick start / Guida rapida

Space Voyages **0.9.0-preview.1**, Windows x64.

## English

**Use a separate compatible OpenRAC profile.** This preview requires the private
Space Voyages scene/audio bridge: an unmodified official client, including
SDK 1.42, cannot run it. Follow [the pinned client guide](OFFICIAL_SDK.md).
Keep the prior executable, mod, configuration and saves together for rollback.
The mod supplies no client or game files.

The preview manifest enables **PAL v2.00** (`SCES_509.16`, SCES-50916).
**NTSC-U v1.00** (`SCUS_971.99`, SCUS-97199) has extraction and source binding
support; it is not enabled by this PAL preview or certified by host tests.
PAL v1 and Japanese revisions are outside this release's profiles.

1. Import your supported owned disc through OpenRAC's normal game setup.
2. In that game's **Mods → Add a mod**, install the complete
   `space-voyages-0.9.0-preview.1-windows-x86_64.zip`. Enable the mod and the
   game's Mods switch. Keep the whole package, not just its DLL.
3. Leave **Scene assets folder / Cartella risorse** (`assets_directory`) empty.
   Launch the compatible client from this profile. First-run local preparation
   may take several minutes; the packaged extractor requires no Python install.
4. Load your campaign and board an acquired ship. Cross confirms departure;
   Triangle disembarks. Eligible trips enter freeflight after takeoff;
   mandatory story trips retain native travel.

The helper reads your ISO/native exports without rewriting them. Completed
regional resources are reused from the host's per-mod data folder under
`scene-assets/native-assets-v1-pal` (or a new retry folder). Read progress/errors
in `scene-assets/prepare-pal.log`. The NTSC preparation profile uses `ntsc`
suffixes. On older clients keep the normal profile `--data` argument: it is the
fallback when the public game-data-directory service is unavailable. Keep the
source game data separate from generated output and keep the cache private.

If the scene bridge/hooks are missing, use the matching patched client.
If the extractor is missing, reinstall the complete archive. If preparation
fails, check the regional log and disc/data-directory selection; do not rename
another disc revision. Clear an obsolete `assets_directory` override for
automatic setup. The launcher reports disabled/rejected mods; failed loading
leaves native travel in place.

## Italiano

**Usa un profilo OpenRAC compatibile e separato.** Serve il bridge privato
scena/audio di Space Voyages: il client ufficiale senza patch, anche con
SDK 1.42, non può eseguire il volo. Segui [la guida del client](OFFICIAL_SDK.md).
Conserva insieme client, mod, configurazione e salvataggi precedenti per tornare
indietro. La mod non distribuisce il client o file del gioco.

Questa preview abilita **PAL v2.00** (`SCES_509.16`, SCES-50916).
**NTSC-U v1.00** (`SCUS_971.99`, SCUS-97199) dispone di estrazione e adattatore
sorgente, ma non è abilitato dalla preview PAL né certificato dai test host.
PAL v1 e versioni giapponesi non rientrano nei profili di questa release.

1. Importa il disco supportato di tua proprietà con la normale preparazione
   del gioco in OpenRAC.
2. In **Mods → Add a mod** installa tutto il pacchetto
   `space-voyages-0.9.0-preview.1-windows-x86_64.zip`. Attiva la mod e
   l'interruttore Mods del gioco. Non copiare soltanto la DLL.
3. Lascia vuota **Scene assets folder / Cartella risorse** (`assets_directory`).
   Avvia il client compatibile dallo stesso profilo. La prima preparazione
   locale può richiedere diversi minuti; non serve installare Python.
4. Carica la campagna e sali su una nave ottenuta. Croce conferma la partenza,
   Triangolo fa scendere. Dopo un decollo idoneo inizia il volo libero;
   le partenze narrative obbligatorie restano originali.

L'estrattore legge ISO/livelli senza riscriverli. La cache completata viene
riutilizzata dalla cartella dati della mod sotto
`scene-assets/native-assets-v1-pal`, o da una nuova cartella di tentativo.
Il log è `scene-assets/prepare-pal.log`; la preparazione NTSC usa `ntsc`.
Sui client precedenti conserva il normale argomento `--data` del profilo,
usato quando manca il servizio pubblico per trovare i dati. Mantieni separati
dati sorgente e output generato; la cache derivata dal gioco rimane privata.

Se mancano bridge/hook usa il client con la patch corretta. Se manca
l'estrattore reinstalla tutto il pacchetto. Per errori di preparazione leggi il
log e controlla disco/cartella dati, senza rinominare altre revisioni. Svuota
un vecchio `assets_directory` per la modalità automatica. Il launcher indica
perché una mod non viene caricata; in caso di rifiuto resta il viaggio nativo.

## Package layout / Struttura del pacchetto

The complete folder is installed in the selected game's data directory.
La cartella completa viene installata nei dati del gioco del profilo scelto:

```text
<game-data>/plugins/space-voyages/
  openrac-mod.json
  lib/windows-x86_64/space_voyages.dll
  tools/windows-x86_64/space-voyages-assets.exe
```

Keep this layout for manual installation. The launcher's `plugins.json` owns
order, enable state and settings. Mantieni questa struttura anche per
l'installazione manuale; `plugins.json` conserva ordine, attivazione e opzioni.

## Controls / Comandi

| Button / Tasto | Action / Azione |
| --- | --- |
| Left stick / D-pad — stick / croce direzionale | Steer; pull back to climb / Pilota; tira indietro per salire |
| Cross / Croce | Boost / Turbo |
| Square / Quadrato, L1 | Laser on Qwark's Shuttle / Blarg Fighter — Navetta di Qwark / Caccia Blarg |
| Triangle / Triangolo | Land at an unlocked prompt / Atterra al prompt della meta sbloccata |
| Select | Original map; set/clear waypoint / Mappa originale; imposta/togli rotta |
| Start | Ship/pause menu; Up/Down + Cross selects, Triangle/Start resumes / Menu navi; Su/Giù + Croce sceglie, Triangolo/Start riprende |

## Extra ships / Navi aggiuntive

The default cache contains three canonical ships. Garage/Original needs its own
provider and validated resources. Build/install [the scout example](../examples/ship-provider)
as a second mod and choose **Authored Scout / Esploratore** while Green is owned.
Its authored hull/two hardpoints render in flight; native landing keeps Green.

La cache iniziale comprende tre navi canoniche. Garage/Original richiede
provider e risorse proprie. Compila/installa [l'esempio scout](../examples/ship-provider)
come seconda mod e scegli **Esploratore / Authored Scout** quando Green è
disponibile. Il modello e i due propulsori appaiono in volo; l'atterraggio resta
quello di Green. [SHIP_PROVIDERS.md](SHIP_PROVIDERS.md) descrive API e limiti.
