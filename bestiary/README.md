# Bestiario / Bestiary

> [!WARNING]
> **ANTEPRIMA SPERIMENTALE · NON TESTATA SU TUTTA LA CAMPAGNA**
>
> Sono state fatte prove mirate dei menu su Windows x64, con PAL v2.00 e NTSC-U.
> Bug e crash anomali sono da segnalare. Indica versione della mod e di OpenRAC,
> edizione del disco, pianeta, passaggi per riprodurre il problema e, se possibile,
> allega il log o il rapporto di crash. [Segnala un problema](https://github.com/noire342/openrac-mods/issues/new).

> [!WARNING]
> **EXPERIMENTAL PREVIEW · FULL CAMPAIGN UNTESTED**
>
> Focused menu tests covered Windows x64, PAL v2.00 and NTSC-U. Bug and crash reports
> are welcome. Include the mod and OpenRAC versions, disc edition, planet, steps to
> reproduce, and the log or crash report if available. [Report an issue](https://github.com/noire342/openrac-mods/issues/new).

Apri **Pausa → Bestiario** in Ratchet & Clank per scorrere l'elenco di nemici
e boss. Il ritratto e la scheda si aggiornano nella stessa schermata. Le schede sono
disponibili dalla prima pausa. L'elenco usa il pannello di **Aiuto → Mosse**.
I testi italiani sono riportati alla lettera dalle righe «Testo UI» del rapporto
`deep-research-report.md`. I testi inglesi traducono le stesse righe. Le quattro
schede prive di testo UI nel rapporto hanno il riquadro vuoto. La corrispondenza
con il rapporto è in `CATALOG.md`, incluso nel pacchetto come `README.catalog.md`.
La mod legge i modelli dagli asset che OpenRAC ha
estratto dal tuo disco e conserva i ritratti in una cache locale. Per alcune
creature senza un nome italiano attestato nel gioco, la scheda usa un nome
redazionale.

Open **Pause → Bestiary** in Ratchet & Clank to scroll the list of enemies and
bosses. The full article and portrait update alongside the list. Every
card is available from the first pause. The list uses the native **Help → Moves**
widget. The Italian cards reproduce the report's UI text, and the English cards
translate the same lines. Four entries have blank description panels because the
report supplies no UI text for them. The row-by-row references are in `CATALOG.md`
(`README.catalog.md` in the package). The mod reads models from your own
OpenRAC level extracts and caches portraits locally.

## Prova su Windows / Try it on Windows

La mod richiede la **build sperimentale di OpenRAC** con l'interfaccia mod 1.43
per il menu di pausa. Scarica `openrac-bestiario-0.2.0-prova-windows-x86_64.zip`, estrailo e avvia
`Avvia-PAL.cmd` o `Avvia-NTSC.cmd`. Serve una copia di Ratchet & Clank PAL v2.00
(`SCES_509.16`) o NTSC-U (`SCUS_971.99`) già preparata con il launcher OpenRAC.
La sessione apre Kerwan e salva i dati di prova nella cartella estratta.
[Download dell'anteprima](https://github.com/noire342/openrac-mods/releases/tag/bestiary-v0.2.0).

This preview requires the **experimental OpenRAC build** with the native pause
menu API 1.43. Extract
`openrac-bestiario-0.2.0-prova-windows-x86_64.zip` and run the script matching your
disc. The test starts on Kerwan and keeps test saves in the extracted folder.
The standalone mod ZIP is for installations with the matching API.
[Download the preview](https://github.com/noire342/openrac-mods/releases/tag/bestiary-v0.2.0).

## Traduzioni / Translations

Il pacchetto contiene `plugins/bestiary/locales/en.json` e `it.json`. Per
personalizzare una traduzione e conservarla dopo gli aggiornamenti, copia il
file in `mod-data/bestiary/locales` nella cartella dati del gioco e modifica la
copia. Per aggiungere una lingua, crea un file UTF-8 con un nome come `fr.json`
e imposta **Lingua** su `fr`. Con `auto` il Bestiario usa la lingua del gioco.
Chiudi e riapri il Bestiario per ricaricare il file.

The package contains `plugins/bestiary/locales/en.json` and `it.json`. For
edits that survive updates, copy a file to `mod-data/bestiary/locales` in the
game's data folder and edit that copy. To add a language, create a UTF-8 file
such as `fr.json` and set **Language** to `fr`. The `auto` setting uses the
game's language. Close and reopen Bestiary to load your edits.

    {
      "ui": { "title": "Bestiaire" },
      "entries": {
        "horned-toad": {
          "name": "Crapaud cornu",
          "description": "Un petit crapaud de Veldin."
        }
      }
    }

Lascia invariati gli ID come `horned-toad`. Puoi tradurre anche singoli
campi. Le voci mancanti o con valori non validi ricadono prima sulla
traduzione inclusa, poi sull'inglese. Una `description` vuota lascia il
riquadro vuoto. Usa nomi brevi e descrizioni adatte a un riquadro di gioco.

Keep IDs such as `horned-toad` as written. Translating individual fields
works as well. Missing or invalid values use the packaged locale and then
English. An empty `description` leaves its pane blank. Keep names short and
descriptions brief enough for the native pane.

## Build

Use the SDK from the matching OpenRAC source checkout. The release includes the
port and mod patches with their base revisions and build instructions.

    cmake -S bestiary -B build-bestiary -DOpenRACMod_DIR=<OpenRAC>/sdk/cmake
    cmake --build build-bestiary --config Release
    ctest --test-dir build-bestiary -C Release --output-on-failure

In the full mods tree, enable the same target with BUILD_BESTIARY=ON.
The 1.43 SDK package tools can turn build-bestiary/package/bestiary into
a launcher ZIP. To audit every portrait against a local extract, run
bestiary_test.exe with the levels directory and a scratch cache directory.
