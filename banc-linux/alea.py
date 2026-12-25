"""Scenario aleatoire : python3 alea.py GRAINE NOMBRE > scenario.txt
Avec -DCODE_CHECK (build.sh), CODE verifie son etat et celui de la
coloration a chaque affichage, et s'arrete (code 3) a la moindre erreur."""
import random, sys
random.seed(int(sys.argv[1]))
K = ('UP DOWN LEFT RIGHT HOME END PGUP PGDN CTRL+HOME CTRL+END CTRL+LEFT CTRL+RIGHT CTRL+UP CTRL+DOWN').split()
E = 'ENTER ENTER TAB BKSP DEL CTRL+BKSP CTRL+DEL CTRL+Z CTRL+Y CTRL+X CTRL+C CTRL+V INS F9 CTRL+F9 F6 F6 CTRL+J CTRL+J CTRL+G SHIFT+CTRL+O SHIFT+CTRL+M F12 F12 SF12 SF12 ALT+LEFT F1 F9 F8 F8 SF8 ESC TAB STAB STAB ALT+UP ALT+DOWN SHIFT+ALT+UP SHIFT+ALT+DOWN SHIFT+CTRL+K CTRL+- SHIFT+CTRL+-'.split()
T = ['/*', '*/', '"', "'", '//', '\\', '#include <', 'int ', 'x = 12;', 'a' * 90, '{', '}']
for i in range(int(sys.argv[2])):
    r = random.random()
    if r < .45: print('touche', ' '.join([random.choice(('', '', 'SHIFT+')) + random.choice(K)] * random.randint(1, 4)))
    elif r < .8: print('touche', ' '.join([random.choice(E)] * random.randint(1, 3)))
    elif r < .92: print('texte "%s"' % random.choice(T))
    elif r < .98: print('attendre 12')                  # le clavier se repose
    else: print('touche ALT+V'); print('texte "s"')    # Sticky Scroll
