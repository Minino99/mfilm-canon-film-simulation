# M-Film Custom · Canon EOS 7D originale 2.0.3

Build sperimentale per la 7D originale. Non usare sulla Mark II.
Prima prova con batteria carica, backup della CF e foto di prova.
Il simulatore non verifica memoria, latenza dell'otturatore o scritture simultanee sulla 7D.

## Solo due modalità

Apri Home con il cestino, premi INFO e cerca **Mode**. SET alterna Custom e Canon.
Il vecchio Instant diventa Custom. Canon resta Canon. Le precedenti modalità a rullino
non sono più selezionabili sulla 7D. I file dei rullini restano sulla scheda.

**Custom** richiede RAW a piena risoluzione e revisione immagini Canon disattivata.
Prova prima Print size Small. MENU torna a Home. In Choose preset scegli con le
ghiere e conferma con SET. Scatta e rilascia. M-Film sviluppa quando la fotocamera
è libera, senza aprire una schermata dopo lo scatto. La messa a fuoco, un nuovo
scatto o il menu Canon possono interrompere il lavoro per liberare memoria.
Il fotogramma interrotto riparte dal CR2. La raffica non è garantita.

**Canon** sospende lo sviluppo, il blocco ISO e i preset. PLAY torna alla riproduzione
Canon. Magic Lantern resta caricato. Controlla ISO, bilanciamento del bianco e Stile
Foto perché la fotocamera conserva i valori precedenti. Per solo JPEG scegli L Fine
nel menu Canon. Ripristina RAW prima di tornare a Custom.

## Coda e galleria

La coda conserva fino a 12 lavori in ML/BGQUEUE, con nome del CR2, preset e formato.
Quando è piena o la scheda non accetta un lavoro, resta il file Canon.
Dopo il riavvio in Custom, i lavori registrati ripartono in ordine. Un errore
lascia il lavoro sulla scheda per il prossimo avvio e permette di elaborare gli altri.
Non rinominare i CR2 in attesa. Attendi che il LED si spenga prima di spegnere
o rimuovere la scheda. Un'interruzione di corrente durante la scrittura può
danneggiare i file. Il JPEG finale è in DCIM/INSTANT e l'anteprima in ML/INSTANT.

Premi PLAY durante lo sviluppo. Vedi la foto in lavorazione, la percentuale
e il numero di foto in attesa. Durante la lettura del RAW compare un'anteprima
monocromatica, poi la foto a colori. SET apre le foto pronte. Se la coda finisce,
si apre la galleria. MENU o PLAY esce. Riapri PLAY per aggiornare la lista.

Usa la ghiera posteriore per scorrere. Lente +/− o ghiera superiore regolano lo
zoom digitale 1×, 2×, 4× sull'anteprima 720×480. Joystick per spostarti e SET
per tornare a 1×. A 1× SET alterna la vista piena, con ritaglio del 5,6% per lato,
e quella integrale. INFO nasconde i dati. I file salvati restano interi.

### Recuperare le anteprime della versione precedente

La vecchia versione conservava una sola anteprima. Per sfogliare tutti i JPEG
Instant già scattati, usa la cartella PC dello ZIP su un computer con Python 3.
Su una copia locale che contiene DCIM/INSTANT, esegui dalla radice dello ZIP estratto
(sostituisci il percorso con quello della copia).

```powershell
py -m pip install Pillow
py .\PC\instant_previews.py "C:\Backup7D"
```

Lo script crea solo le anteprime mancanti in ML/INSTANT e lascia intatti i JPEG.
Quando aggiorni la scheda, unisci ML/INSTANT alla cartella corrispondente
senza sovrascrivere file esistenti. La cartella PC serve solo sul computer.

## Prima della prova

- Controlla modello e versione del firmware nel menu Canon. Se non corrispondono, fermati.
- Questa build presuppone che la 7D avvii già Magic Lantern da CompactFlash.
  Non contiene un installer FIR. Non usare la voce di aggiornamento firmware.
- Conserva intatta la CF funzionante e fai una copia dei dati. Usa soltanto una seconda
  CF avviabile già verificata con Magic Lantern, senza foto da conservare.
- A fotocamera spenta, prepara la seconda CF sul computer. Salva altrove la precedente
  cartella ML e autoexec.bin. Nella radice della CF metti autoexec.bin e la cartella
  ML dello ZIP insieme, senza mescolare moduli o impostazioni di altre versioni.

## Cosa verificare

1. Con batteria carica, controlla avvio, accesso al menu e spegnimento regolare.
   Se l'avvio fallisce, interrompi la prova. A fotocamera spenta torna alla CF originale.
2. In modalità foto verifica MENU, INFO, PLAY, SET, joystick e i colori a schermo.
   Sullo scaffale la ghiera superiore cambia ripiano e quella posteriore cambia pellicola.
3. Prova uno scatto RAW a piena risoluzione. Controlla il progresso con PLAY, poi verifica
   sul computer sia il CR2 sia il JPEG sviluppato.
4. Annota versione, passaggi, stato del LED, ultimo messaggio visibile e file prodotti.
   Non usare questa build per scatti importanti.

## Sorgenti e compilazione

Ramo https://github.com/Minino99/mfilm-canon-film-simulation/tree/codex/eos-7d
Base Magic Lantern ed3e7c0dfacfdeaf3349dee73edf9e3621217462.
Su Ubuntu segui .github/workflows/eos7d.yml ed esegui
`bash ml-dev/build_fork.sh 7D.203`. I file si trovano in ml-dev/out/fork-7D.203/.
La patch usa boot-d45-ch e i parametri della piattaforma 7D.203, legge la memoria
libera con MALLOC_FREE_MEMORY e omette gli invii della correzione vignettatura
al processore master quando la funzione è disabilitata.
