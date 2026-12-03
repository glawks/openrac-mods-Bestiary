# Veldin Casa/Garage e Space Voyages 0.8

La 0.8 collega il viaggio libero al provider PAL di Veldin Casa. Il codice
separa osservazione della flotta, politica delle rotte e caricamento dell'host.
La build d'ingresso `a891d74d…` completa la prova funzionale e visiva `o7` con
Original e progressione canonica di Casa: quattro viaggi e 31 PNG nativi
verificati nel proprio scenario PAL 16:10.
La precedente `o6`, con Space `6b78af40…`, ha una revisione nativa positiva nel
proprio scenario. `o5` resta una prova storica senza accettazione visiva.
Le prove funzionali, parziali e fallite sono elencate sotto. Nessuna di queste
istruzioni descrive una sostituzione dell'installazione abituale dell'utente.

## Requisiti e identità

I voli normali di campagna mantengono il requisito minimo del bridge scene/audio
**SDK 1.13**. I sorgenti 0.8 si compilano con gli header 1.14, ma verificano
dimensione della tabella, versione e callback prima di usare la parte nuova.
La rotta opzionale Casa richiede **SDK 1.14** e il provider Windows PAL
compatibile già caricato; la sola API osservativa del garage non concede
il diritto d'ingresso. Il supporto alle destinazioni aggiunte non è implicito
nel runtime ufficiale OpenRAC 0.10.0.
L'header osservativo del provider Garage v1, con snapshot da 176 byte, rimane
invariato. La progressione canonica usa una C API propria: v2 da 96 byte oppure
v1 da 80 byte per i provider precedenti. Entrambe sono distinte dall'API
pubblica Space Voyages v1 e non aggiungono comandi di viaggio o scrittura dei
progressi. La candidata del provider con ripresa persistente richiede il
runtime isolato SDK1.15-02; le sue prove native non sono attribuite al vecchio
provider SDK1.14.

| Identità | Programma nativo | Risoluzione |
| --- | --- | --- |
| Veldin finale della campagna | 18 | Lookup di campagna del registro host |
| Veldin Casa/Garage | 18 | Destinazione `ADDED`, manifest ID esatto `veldin-casa` |
| Veldin iniziale/tutorial | 0 | Gestione narrativa originale, esclusa dalle rotte Casa |

Casa e finale non sono due righe intercambiabili del menu. Un handle è opaco
e vale con la propria generazione di registro; non è un numero di livello,
una posizione nel menu o un'autorizzazione ricavata dall'overlay caricato.
La variante interna è `DestinationRoute{native_level, variant}`, con
`Campaign` o `VeldinGarage`. Il provider si identifica come
`noire342.veldin-home`, nella regione e generazione verificate.

## Scelta di Veldin e progressione

Il corpo celeste Veldin rimane uno, nella posizione fissa del catalogo.
Prima della coordinata finale 18, Casa è selezionabile soltanto quando:

- il provider PAL ha fornito uno snapshot `READY` valido;
- versione, mondo, regione, generazione e revisione dello snapshot sono coerenti;
- il nuovo export di campagna ha fornito un checkpoint canonico PAL `READY`
  valido per la generazione corrente, anche se la partenza non è da Casa;
- il registro SDK 1.14 risolve `veldin-casa` come destinazione aggiunta sul
  programma 18, con record e handle validi.

In assenza di questi requisiti non viene creato uno sblocco sostitutivo.
La mod non imposta la coordinata 18 e non entra nel tutorial 0. Dopo il vero
sblocco 18, il marker conduce al finale della campagna. Rimane valida anche
la regola generale di ritorno alla propria origine di campagna: riconoscerla
non assegna la sua coordinata.

La C API canonica, descritta in
[API.md](API.md#progressione-canonica-del-provider-pal), copia soltanto coordinate
e visite del checkpoint canonico validato. Non usa la RAM del mondo aggiunto.
Il loader preferisce `veldin_garage_query_campaign_v2`; interroga la v1 soltanto
se il nuovo export è assente. Errori, dati non validi o `UNREADY` della v2
mantengono Casa indisponibile, senza aggirare il controllo con la v1.
`CampaignProgress` verifica ABI, regione, generazioni, revisione e valori;
`coordinates[19]` contiene 0/1, mentre `visits[19]` conserva i byte nativi.
La fonte e la revisione della cattura possono restare ferme mentre avanza
la generazione del mondo caricato. Un flag temporaneo 18 a Casa non concede
lo sblocco finale. La v2 distingue esplicitamente `LIVE` da `PERSISTED`: una
ripresa persistente conserva `source_generation=0`, una revisione durevole del
profilo e la generazione reale del mondo corrente. Il consumer non inventa
una precedente cattura nel processo appena avviato.

`READY` descrive una flotta verificata; non significa da solo che il mondo
attualmente caricato sia Casa. Per una partenza da Casa servono anche
`ACTIVE`, campagna canonica `READY+ACTIVE` della stessa generazione e l'identità
logica corrente confermata dall'host. La Session legge coordinate e visite
soltanto da questa copia quando l'origine è Casa: **nessun fallback alla RAM**
del template 18. Nei normali mondi di campagna mantiene le letture native.
Slot di attori,
classe visibile e programma 18 non vengono usati come identità persistenti.
Se il provider non è idoneo, cambia generazione o contraddice la nave fisica,
la mod conserva il viaggio nativo invece di inventare uno stato compatibile.
Al primo callback d'imbarco `READY` può essere ancora pending: la Session
attende durante la sequenza e ripete la verifica al vero handoff, prima di
`begin_departure` e del bypass del menu. Origine logica, generazioni, identità
della nave e profilo visuale devono ancora coincidere. Una classe 531 osservata
non viene mai interpretata come proprietà, selezione Green o consenso Original.
Un provider precedente privo del nuovo export conserva i voli ordinari di
campagna; Casa non viene resa disponibile tramite il bypass della mod.

## Navi e responsabilità

Il volo libero conserva le tre navi canoniche e implementa Original nel pack
`flightfx-07-final`. La nave fisicamente imbarcata
deve essere coerente con la selezione verificata del garage:

| Identità stabile | Modello Space | Slot | Attore nel mondo | Controller nativo | Armi |
| --- | --- | --- | --- | --- | --- |
| Original, 0 | `ship_original`, fonte 2047/530 | 3 | 2047 | 531, variante 0 | Assenti |
| Green, 1 | `ship_531` | 0 | 531 | 531, variante 0 | Assenti |
| Red, 2 | `ship_532` | 1 | 532 | 532, variante 1 | Laser della mod |
| Purple, 3 | `ship_533` | 2 | 533 | 533, variante 2 | Laser della mod |

Il modello Original mantiene il proprio rig a 31 joint e non viene identificato
con il controller temporaneo 531. Fuori dallo scope delle chiamate native,
`SharedShip` può puntare all'attore 2047. Il controllo di imbarco accetta tale
attore soltanto dopo una selezione Original `READY` verificata e la validazione
del profilo completo; la classe 2047 da sola non assegna l'identità Original.
La posa cruise riproduce il riferimento seq00
del provider con cupola chiusa e carrello ripiegato. La scala uniforme conserva
le proporzioni e porta il raggio a 1,45, entro gli attuali volumi di collisione
e camera. Due ugelli derivano dagli anelli reali 15/24; il vetro usa la mappatura
SphereUV del renderer nativo. [ASSETS.md](ASSETS.md) descrive fonti e formato.

Il profilo opzionale v2 `original-ship.tsv` deve superare la verifica di scafo,
posa, materiali, bounds, due mount e dei due attori del cockpit. La Session
richiede **`available && cockpit_available`** prima del bypass. Il profilo v1
del pack 06 rimane leggibile come scafo, ma non dichiara un cockpit completo.
I pack precedenti conservano il volo delle tre navi stock; dati presenti ma
malformati vengono rifiutati. Original non viene sostituita da Green.

Original rimane disarmata, senza mirino o suoni laser. Il suo profilo audio
condivide i clip motore/turbo del caccia Gemlik già presenti nel pack 05,
come adattamento dichiarato: nessun nuovo PCM o variazione dei volumi.
Il GLB 2047 contiene lo scafo; il pack 07-final compone separatamente Ratchet 0
e Clank 10. Le matrici arrivano dalla cattura nativa verificata del tick 464,
prima del cleanup, già con scale, basi e modificatori dei sedili applicati.
Il bake applica una sola volta l'inverse bind dei rispettivi GLB. Non viene
sostituita la posa reale con la sola chiave authored 40, che per Ratchet non è
equivalente a causa dello stato effettivo dell'animazione.

Il fit geometrico della canopy traduce entrambi gli attori di +0,055X nelle
unità Space, senza cambiare pose o proporzioni. È un adattamento dichiarato,
non un attachment nativo 530 estratto. I corpi superiori conservano almeno
0,004 unità di margine rispetto ai piani di supporto della cupola. Il pass
chrome di Clank è distinto dal vetro: 445/445 posizioni uniche coincidono con
la sua superficie opaca. La prova GPU congiunta rimane distinta dalla prova
di correttezza del bake.

`GarageProvider` trova il provider già caricato e ne mantiene valida la
libreria durante l'osservazione, senza creare una seconda istanza o avviare
un altro profilo. `GarageBridge` valida copie dello stato; non seleziona
navi, non scrive attori e non monta destinazioni. `DestinationGateway` gestisce
identità registrate, contesto, ticket e token SDK 1.14 senza conoscere Veldin.
`garage_destination_adapter` contiene la policy specifica; `DestinationClient`
è la facciata per il catalogo attuale. La distinzione e i requisiti per nuovi
pianeti sono documentati in [CUSTOM_DESTINATIONS.md](CUSTOM_DESTINATIONS.md).
`CampaignProgress` è un osservatore distinto dalla flotta: il loader risolve
il suo export opzionale dalla medesima DLL trattenuta e invalida entrambi
gli osservatori prima di rilasciarla. La policy di campagna non entra nel gateway.

Il client acquisisce un ticket prima della partenza nativa, catturando
origine, generazione nativa, generazione del registro e nonce diverso da zero.
Durante il volo prepara la meta nello stesso handoff e con lo stesso nonce.
Un avvicinamento annullato rilascia soltanto il token preparato, conservando
la partenza per una nuova scelta. Il commit consuma il token una volta,
dopo la chiusura della scena; l'host seleziona il mount e la continuazione
originale avvia il proprio caricamento. Il client non richiama un loader o
un secondo decollo. Il contratto di rollback preserva l'origine logica,
compreso il Veldin notturno, ed è coperto dai test CPU. La cancellazione
nativa da Casa richiede la propria ricevuta: il solo programma 18 non ne
dimostra l'identità.
Il provider 35 ha superato la propria prova nativa di annullamento e nuovo
imbarco (`qa-native-36-presentation-cancel`); quel percorso non usa la build
Space `a891d74d…` e non certifica la cancellazione della sua scena transitoria.

## API pubblica e compatibilità

L'[API Space Voyages v1](API.md) resta osservativa, con struttura ed eventi
e header invariati. La nuova identità nave è interna e non aggiunge campi
all'API pubblica. I suoi ID nativi 18 non distinguono Casa dal finale: non espone
la variante interna, il manifest ID, un handle host o comandi di viaggio.
Le altre mod non devono interpretare `origin == 18` come prova di `ACTIVE`
del garage, né usare `candidate_unlocked` per assegnare progressi.

Il supporto ordinario SDK 1.13 prosegue senza la rotta Casa; non si accede alla
coda 1.14 di una tabella più corta. NTSC-U conserva i voli di campagna: la
disponibilità Casa attuale è limitata al provider PAL idoneo. Non vengono
modificati formato dei salvataggi, proprietà delle navi o progressione della
campagna per compensare un provider assente.

## Prove e limiti attuali

La candidata di rifinitura supera **41/41 suite CPU**, senza warning della
build, in `work/build-space-voyages-084-polish`; include il consumer canonico
v2. La precedente build d'ingresso supera 40/40. I suoi log e JUnit sono in
`work/build-space-voyages-083-entry/build.log`, `ctest.log` e
`entry-tests.xml`. La precedente build canonica 082 mantiene il proprio
40/40 in `work/build-space-voyages-082-canonical`. Il controllo attore resta
a 39/39 nella
ricevuta `work/space-original-crew-audit-081/final-world-actor-ctest.log`;
anche le ricevute 36/36 e 37/37 conservano i propri moduli e scenari.

Le prove rimangono separate per ciò che osservano:

| Prova | Risultato e limite |
| --- | --- |
| Suite CPU integrate correnti | 41/41; adapter canonici v1/v2 e Session con RAM Casa 18=1, checkpoint 18=0, readiness tardiva e rifiuto dei dati vecchi |
| Adapter canonico separato | 35.001 controlli; array, byte visite, generazioni, revisioni e lifecycle, senza gioco |
| Adapter canonico v2 separato | 49.918 controlli; provenienza persistente/live, revisione durevole, preferenza v2 e lifecycle, senza prova di salvataggio nel gioco |
| Gateway generico | 257 identità custom, comprese più destinazioni sullo stesso template; non è scoperta automatica dei pianeti |
| Importer cockpit e reader | 9 test Python e 2 suite C++; pose, ruoli, bounds e chrome verificati, senza avvio del gioco |
| Cattura nativa Original, tick 464 | Attori cinematici vivi 0/10 e modello 2047 con 31 joint; non è un viaggio Original nello spazio |
| Stock Batalia → spazio → Rilgar | PAL e NTSC-U completati con modulo `b8b54d98…` e pack 06, senza provider Garage |
| Prima prova Purple con Garage | Tre viaggi registrati in `stock-purple-roundtrip-02`, con ritorno logico a `veldin-casa`; sky bianco e progressione finale non osservata |
| Purple con Garage, nuova prova `p4` | Tre scene e arrivi 18 → 2 → 18, ultimo mondo logico `veldin-casa`; sky corretto nelle catture esaminate, exit 0 e 488 input immutati. La coordinata finale 18 non è osservata a fine prova |
| Original e progressione canonica `o5` | Quattro voli con mete 18 → 18 → 2 → 18, cinque Ground, exit 0 e 492 input immutati; consumo canonico e ritorno alla stessa Casa verificati. Resa visiva non accettata |
| Original con provider 35, `o6` | Quattro voli e revisione visiva nativa PASS nel campione esaminato, Space `6b78af40…`/Gate09; non certifica la build d'ingresso successiva |
| Ingresso Original completo, `o7` | Space `a891d74d…`/Gate11, quattro voli in 20.000 frame, exit 0 e 492 input immutati; funzionalità, progressione canonica e revisione di 31 PNG PASS |
| Annullamento provider, native36 | PASS per cancellazione/imbarco/andata/ritorno Original nel proprio scenario; non è il percorso lease di Space `a891d74d…` |
| Annullamento Space, `cl1` | PASS nativo con Gate11: cancellazione della scena2, ritorno alla stessa Casa logica e nuovo imbarco, progressione canonica conservata |
| Pausa/ripresa, `pa1` | PASS nativo con Gate11: overlay pausa, pose e cursori audio fermi, ripresa e tre viaggi |
| Prompt, `pr2`/`pr43` | Leggibile dopo quattro scene e in 4:3 con blend sottrattivo ereditato; campioni e binari propri |
| Tentativo Original `o2` | Il controllo attore/controller rifiuta il volo Original e conserva il viaggio nativo; exit 0 non rende positiva la prova |
| Tentativo Original `o3` | Crash registrato nel companion, exit 3; prova fallita |
| Tentativo `g4` | Timeout del secondo imbarco del helper QA; nessuna prova completa del giro richiesto |
| Diagnostica `ab1` | Variante isolata con early skip Original disattivato; crash 7FFF, exit 3. Non è il codice prodotto né una prova positiva |

I log delle prove native parziali sono in
`work/space-garage-joint-qa-081/runs/stock-purple-roundtrip-02` e
`work/sj/r/o2`, `o3`, `g4`. La nuova prova Purple è in `work/sj/r/p4`,
con modulo `cd86a1b2…`, provider `9bd5bbfd…`, pack `07-final` e budget
di 18.000 frame in 16:9. Le prove precedenti non vengono rinominate con gli
hash della build attuale e i tentativi falliti non sono nascosti.

Un'osservazione successiva (`g5`) vede il flag grezzo 18 temporaneamente a 1
dentro Casa e di nuovo a 0 tornando al pianeta 2 di campagna. Questo non prova
una modifica persistente del salvataggio. La correzione successiva usa lo
snapshot canonico e la prova `o5` ne chiude l'instradamento nello scenario
PAL provato: tutti i cinque Ground mantengono coordinata e visita canonica
18 a 0; i valori RAM locali sono 0, 1, 1, 0, 1. Il secondo volo torna realmente
alla stessa destinazione `ADDED` `veldin-casa`, con nuova generazione di carico,
invece di selezionare il finale di campagna.

La ricevuta è
`work/space-native-joint-verification-081/o5-functional-canonical-pre-animation-fix.json`.
Registra `functional_pass=true`, ma `native_joint_pass=false` e `passed=false`:
il verdetto funzionale non sostituisce la revisione visuale. Il budget è
20.000 frame, con i quattro ingressi via Triangolo, bypass della mappa nativa
e atterraggi originali conclusi. Il primo volo usa Purple; dopo la scelta
Original a Casa i tre successivi mantengono `ship_original` e controller 531.

Il Gate esatto è
`work/space-garage-joint-qa-081/gate-ready-final-06-canonical.json`:

| Componente della prova `o5` | SHA-256 |
| --- | --- |
| Runtime SDK 1.14-02 | `fa0c4eacc9a0a8ee9ecf2619597a2c915334b68e94ea185d6105ce09a1682e5f` |
| Space canonica | `6b78af409181534cbcd642bcc1e2ca428b40bef06c92e9098a39c1fa0b36068e` |
| Provider, test 34 | `e63ee80dd01dbd16e99486defc6ba2a458946786365bb2c732ab0e3704965e8a` |
| Asset Space `07-final`, albero | `5c53002a5be809933a8fb7517bbd4c4d1bd44acf6f882965f9467f261d6cf908` |
| Risorse provider `resources-02`, albero | `d0743b3104f50adfe53ff771e281d6a93a97f5f98acb804bd76066e0053e2f9c` |

Il sorgente riproducibile del provider è
`work/veldin-home-local/garage/sourcebundle-stage-34`; il suo package è
`work/veldin-home-local/garage/build-campaign-resume-api-114/package/veldin_garage_preview`.
Il Gate conserva anche gli altri pin delle fixture e delle risorse. È un
candidato privato, non una consegna finale.

### Provider 35 e nuova presentazione d'ingresso

La revisione di `o6` è ora completata in
`work/space-original-visual-audit-081-o6/native-joint-verification.json`:
`native_joint_pass=true` per Space `6b78af40…`, provider 35 `9fbd05db…` e Gate09.
Il verdetto riguarda i campioni PNG PAL 1280×800 effettivamente esaminati;
non è un video continuo, una certificazione di ogni collisione delle mesh o
di tutte le navi. L'ingresso ai tick 103–242 era ancora tagliato in quei byte.
I limiti sono conservati nella sua `visual-review.json`.

Il confronto diagnostico `ab3` su 16 PNG ha motivato il mantenimento della
salita originale. La modifica prodotto usa `EntryPresentation` nel profilo
nave: Original sceglie `PreserveEntry` per i tick 103–242; le tre stock
rimangono `OmitConsole`. Il termine al tick 464, con esclusione del cruscotto
terminale e del flash successivo, non cambia. Non sono modificate fisica,
progressione, risorse o API.

La nuova DLL è
`a891d74dd9ff066b4630c8b4842efaab7ecad183c6c4396640b9fe88ac574bc8`,
in `work/build-space-voyages-083-entry/package/space_voyages`. Il Gate11 è
`work/space-garage-joint-qa-081/gate-ready-final-11-complete-entry.json`, SHA-256
`8cf5c9e7f37492e76efa1c69508df0d548a3651d5dbbe30dfccfd88205929632`.
Provider 35, runtime `fa0c4eac…` e gli altri pin conservano i propri hash.
La fonte del provider è la copia congelata `presentation35`, non
`sourcebundle-stage-34`.

`work/space-native-joint-verification-081/o7-functional-complete-entry.json`
registra i quattro voli 18 → 18 → 2 → 18 conclusi in 20.000 frame, exit 0,
492 input immutati e progressione canonica verificata. La distinta revisione
visiva di 31 PNG è positiva; il verificatore v5 combina i due esiti in
`work/space-original-visual-audit-081-o7/native-joint-verification.json`, SHA-256
`3f534dbe378d412b9031bba3bef7e1450286c153635571ad4ca732aa312a6dba`.
Il suo `native_joint_pass=true` riguarda questa fixture/Gate e i campioni
PAL 1280×800; non certifica video continuo o tutte le collisioni. La revisione
di `o6` mantiene il proprio binario e la propria ricevuta.

La prova provider36 è
`work/veldin-home-local/garage/qa-native-36-presentation-cancel/diagnostics/presentation-cancel-final-review.json`,
SHA-256 `aef5f0cd31c7a45792b888fac934c986ccc41910f2de53c95f70ed1c2396483b`.
È positiva per il proprio percorso nativo; resta distinta dalla successiva
prova `cl1` della lease Space, con ricevuta
`work/space-final-pal-matrix-083/cl1-native-final.json`. Navi, proporzioni e
mod mantengono i rispettivi scenari nella matrice riportata in VALIDATION.
Nessun ZIP o nuova pubblicazione viene finalizzato da questo bugfix.
Le prove `o5` e `ab1` conservano i rispettivi fallimenti/limiti storici.

Il pacchetto cockpit e la sua provenienza sono verificati in
`work/space-original-crew-audit-081/final-verification.json`. La cattura nativa
è `work/veldin-ship/qa-menu-cockpit-11402-41/cockpit-source.json`; il confronto
indipendente del bake è in
`work/space-original-occupants-qa-081/pack07-native-independent-geometry.json`.
Il modello di campagna e la cattura non sostituiscono la prova visuale del
rendering Original nella scena transitoria.

Le ricevute precedenti di campagna sono
`work/space-destination-native-audit-080/receipt.json` e
`work/space-original-integration-audit-080/integrated-receipt.json`.
NTSC-U conserva i due warning di alias già presenti nella baseline 0.6;
non sono stati omessi dal confronto.

Un confronto PAL separato ha riprodotto il prompt nero con l'equazione di
blend sottrattiva ereditata. Ripristinare `GL_FUNC_ADD` rende leggibili i glifi
nello stesso fotogramma, con identici input e progressi. La ricevuta è
`work/space-prompt-blend-audit-080/receipt.json`. La condizione riprodotta
interessa anche altri elementi trasparenti; lo stato grafico del precedente
episodio dell'utente non era stato catturato, quindi non attribuisce a questa
sola causa ogni segnalazione di messaggio assente.

L'audio del pack privato `flightfx-07-final` è byte identico a `flightfx-05`, con
gain 1 per tutti i 13 ruoli. Original condivide i clip esistenti senza
aggiungere un quattordicesimo ruolo o un cue di respawn.
L'attenuazione musicale 0,4 di 04 è stata rimossa senza modificare PCM, loop,
mesh o effetti. Nella prova indipendente **0.7.0**, DLL
`0ab2410c473b2a0bcba4505a5bce88690771ee859f4454d1cfc61264422bfc56`,
PAL e runtime SDK 1.13, il gioco ha completato il budget di 4.800 frame con pulizia
della scena e nessun errore. Una baseline WASAPI di 3 s era silenziosa; la cattura
successiva di 10 s ha registrato 479.927/480.000 frame non nulli, picco 0,376068 e
RMS 0,079802, senza saturazione, valori non finiti o variazione dell'endpoint
Realtek al 45%. È evidenza dell'uscita digitale, non una prova acustica degli
altoparlanti o della preferenza soggettiva del mix.

La ricevuta è
`work/qa-space-pal-audio070-pal-neutral-device-01/audio-device-verification.json`.
Il completamento del budget è attestato dal log nativo e dalla pulizia;
l'exit code OS del processo gioco non è stato raccolto separatamente.
Questa prova non carica il garage reale e non certifica la 0.8. Le prove 0.6
conservano i loro hash e nomi originali: non vengono rinominate come 0.8.
I precedenti scenari audio e i loro limiti rimangono documentati in
[AUDIO.md](AUDIO.md); [VALIDATION.md](VALIDATION.md) mantiene la distinzione
fra build e percorsi di verifica.
