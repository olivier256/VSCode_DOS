# CODE — un « VS Code » pour MS-DOS

CODE est un éditeur de sources C pour MS-DOS réel (16 bits), écrit en C pour
**Turbo C 2.0**. Il est tiré d'[ED](https://github.com/olivier256/ED) 5.0.2,
dont il garde le moteur et l'allure d'EDIT (MS-DOS 6.22).

![CODE](docs/CODE_principal.png)

## Fonctions

- **Lignes jamais coupées** : une ligne de texte occupe une seule rangée,
  l'affichage défile de côté.
- **Coloration du C** pour les `.C` et `.H` : mots-clés, directives,
  chaînes, nombres, commentaires (même sur plusieurs lignes).
- **Numéros de ligne**, et `Li, Col` dans la barre d'état.
- **Lignes entières, comme dans VS Code** : Alt+Haut/Bas les déplace,
  Maj+Alt+Haut/Bas les duplique, Maj+Ctrl+K les supprime,
  Tab et Maj+Tab les indentent et les désindentent.
- **Compiler et exécuter** sans quitter l'éditeur : F9 lance `MAKE.BAT`,
  `MAKE` ou `TCC`, Ctrl+F9 exécute. Les messages et les sorties du programme
  s'affichent dans un panneau en bas ; F8 va d'erreur en erreur.
- **Indentation** : Entrée reprend celle de la ligne précédente et, après
  `{`, ajoute l'accolade fermante ; tabulations affichées sur 4 colonnes.
- **Français et anglais** (`locale=FR` ou `locale=EN` dans `CODE.CFG`). Pour
  ajouter une langue, il suffit de traduire un fichier `LOCALE.xx`.
- **Hérité d'ED** : menus et boîtes façon EDIT, Chercher / Remplacer,
  annulation sur plusieurs niveaux, enregistrement vérifié, sauvegarde
  automatique, gros fichiers en EMS.

À venir : un terminal.

## Utilisation

```
CODE [fichier]
CODE /?
```

F1 affiche la liste des raccourcis. Le détail est dans
[LISEZMOI.TXT](LISEZMOI.TXT).

## Compilation

Turbo C 2.0, modèle small, et Turbo Assembler pour `CAP.ASM` :

```
MAKE.BAT
```

Turbo C est supposé dans `C:\TC` ; sinon, changer `TCLIB` dans le `MAKEFILE`.
Dans le `PATH`, `C:\TC` doit venir avant
`C:\TASM\BIN` : chacun a son `MAKE.EXE` et son `TLINK.EXE`.

## Organisation des sources

| Fichier | Rôle |
|---|---|
| `CODE.C` | Boucle principale, commandes, annulation, Chercher/Remplacer |
| `CODE.H` | Déclarations communes, couleurs, codes de touches et de commandes |
| `BUF.C` | Texte en blocs de 16 Ko (EMS ou mémoire conventionnelle) |
| `LAY.C` | Affichage d'une ligne, calcul des colonnes |
| `SYN.C` | Coloration syntaxique du C |
| `SCR.C` | Écriture directe en mémoire vidéo |
| `KBD.C` | Clavier (BIOS), attente HLT, table des raccourcis |
| `MNU.C` | Barre de menus et menus déroulants |
| `DLG.C` | Boîtes de dialogue |
| `FDL.C` | Boîtes Ouvrir et Enregistrer sous |
| `FIO.C` | Chargement, enregistrement vérifié, sauvegarde automatique |
| `PRG.C` | Compiler, exécuter, reconnaître les messages d'erreur |
| `EXEC.C` | Lancement des programmes et récupération de leurs sorties |
| `CAP.ASM` | Copie de ce que le programme affiche (INT 21h) |
| `OUT.C` | Panneau Sortie |
| `LOC.H`, `LOC.C` | Textes de l'interface, choix de la langue |
| `LOC_FR.C` | Textes français intégrés au programme |
| `LOCALE.FR`, `LOCALE.EN` | Fichiers de langue |
| `CFG.C`, `CODE.CFG` | Réglages |
| `KEYS.C` | `KEYS.EXE` : touches reçues par le DOS |
| `TEST.C` | Banc d'essai du moteur (`MAKETEST.BAT`) |

Les sources sont en CRLF et en page de codes 850, comme sous DOS.

## Banc d'essai Linux

[`banc-linux/`](banc-linux/) compile les vrais sources avec gcc, un clavier
scripté et des captures d'écran.

```
cd banc-linux
./build.sh
./edhost DISQUE scenarios/coloration.txt CAPTURES DEMO.C
python3 snap.py CAPTURES/*.bin
```

`DISQUE` est un répertoire qui contient `C/WORK/` (le `C:\WORK` du DOS).
`alea.py` produit des scénarios aléatoires : l'éditeur y vérifie à chaque
affichage son état et celui de la coloration.
