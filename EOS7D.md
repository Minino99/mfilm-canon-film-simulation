# M-Film per Canon EOS 7D originale · firmware 2.0.3

**Build Instant sperimentale per la 7D originale.** La versione Instant precedente funziona su una 7D.
La galleria e le proporzioni dello schermo vanno ancora verificate sulla fotocamera.
La 7D Mark II è esclusa.
La compilazione ARM e la prova del caricatore in QEMU non verificano l'avvio,
la memoria disponibile, la comunicazione fra i due DIGIC o la scrittura sulla CF.
Sono possibili blocchi, perdita di dati o danni alla fotocamera.

## Instant

Con la 7D in modalità foto, scegli RAW a piena risoluzione o RAW + JPEG e disattiva
la revisione immagini Canon. Apri Home con il cestino, premi INFO e seleziona
**Film mode**. SET passa da Basic a Realistic, poi Instant, Canon e di nuovo Basic.
Usa destra da Instant per passare a Canon, sinistra per tornare a Instant.
In **Print size** scegli Small per la prima prova. MENU torna a Home.
Apri **Choose preset**, scegli la pellicola con le ghiere e premi SET.

Scatta e rilascia il pulsante. Quando la fotocamera è libera, M-Film sviluppa il
CR2 e mostra l'anteprima dalla memoria prima della codifica JPEG. Attendi che
sparisca **Saving JPEG...** e si spenga il LED della scheda prima di spegnere.
L'anteprima resta visibile per circa 1,2 secondi dopo il salvataggio. I JPEG sono in DCIM/INSTANT/100 (il numero segue
la cartella Canon). F00_0001.JPG corrisponde allo scatto 0001. Se il nome è già
presente il prefisso diventa F01, F02 e così via. I file Canon restano separati.

Non c'è un limite di pose. Lo sviluppo richiede tempo e usa la dimensione di stampa
scelta, ridotta se manca memoria. A metà pressione l'elaborazione si interrompe e
può ripartire quando rilasci. Attendi il risultato prima di spegnere. La coda di
12 scatti è in RAM e si perde allo spegnimento. Le foto oltre la capacità della
coda rimangono sulla scheda in formato Canon. Evita la raffica per la prima prova.
Per riprendere il rullino sospeso torna a Basic o Realistic.

## Canon

In **Film mode > Canon** la 7D scatta e riproduce normalmente. M-Film sospende
i preset, il blocco ISO, il conteggio del rullino, gli sviluppi in attesa e
la schermata iniziale. Magic Lantern rimane caricato. Dalla schermata di scatto
premi il cestino, poi INFO per riaprire le impostazioni.
La modalità conserva le impostazioni correnti della fotocamera. Controlla ISO,
bilanciamento del bianco e Stile Foto, che il preset precedente può aver cambiato.
Per solo JPEG scegli L Fine nel menu Canon. Prima di tornare a Instant scegli RAW
a piena risoluzione e disattiva la revisione immagini Canon.

## Galleria Instant

Premi PLAY da Home o dalla schermata di scatto. La galleria si apre sul numero
più alto, in ordine di cartella, scatto e copia. Scorri con la ghiera posteriore
o sposta il joystick a sinistra o destra a 1×. I tasti lente +/− e la ghiera
superiore regolano lo zoom digitale (1×, 2×, 4×) sull'anteprima 720×480,
anche per gli scatti precedenti. A 2× e 4× usa il joystick per spostarti
e SET per tornare a 1×. Per vedere i bordi nascondi la barra con INFO. INFO mostra e nasconde nome
e contatore. PLAY o MENU chiude la galleria, che si chiude anche dopo 60 secondi
di inattività. Ogni nuova anteprima occupa circa 367 KiB in ML/INSTANT.
Sul display interno le anteprime Instant riempiono il pannello 4:3 ritagliando
circa il 5,6% per lato. A 1× SET alterna la vista piena e quella integrale con bande.
Il menu estende lo sfondo ai bordi. I JPEG e i CR2 restano interi.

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
3. Prova uno scatto RAW a piena risoluzione. Verifica il contatore, poi controlla sul
   computer che il CR2 si apra e salvalo prima di provare lo sviluppo in macchina.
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
