# Analyse de migration — Java (PC) → C++ (STM32H747I-DISCO)

Périmètre : **Pong** et **Space Invaders** du TP Java (MVC + Observer). Snake, Race et les circuits ne sont pas portés.
Cible : coeur Cortex-M7 (400 MHz), écran DSI 800×480, SDRAM 32 Mo, joystick 5 directions + bouton Wake-up.

## 0. Ce qui est mesuré, ce qui est estimé, ce qui n'est pas vérifié

| Statut | Éléments |
|---|---|
| **Mesuré** (build ARM, `arm-none-eabi-gcc 13.2.1`, `-O2`, C++17, HAL/BSP ST) | Flash, RAM statique, absence de `malloc`/`new` dans le binaire, 0 avertissement de compilation |
| **Vérifié sur PC** (g++, 12 094 560 assertions, 0 échec, ASAN/UBSan propres) | Parité de la logique avec le Java, parties complètes jouées par un robot, taille du pool de projectiles |
| **Estimé** (calcul, à confirmer avec l'overlay `tick`/`draw`) | Durée d'une frame, charge CPU |
| **Non vérifié** | Exécution sur la carte réelle ; `pio run` complet (paquets PlatformIO indisponibles à la génération) |

Aucun chiffre de performance n'a été mesuré sur le matériel : je n'y avais pas accès. Le firmware affiche en bas
à droite la durée réelle du dernier tick de logique et de la dernière frame pour que vous puissiez le faire en 30 secondes.

---

## 1. Différences d'architecture

| Thème | Java (PC) | C++ (MCU) |
|---|---|---|
| **MVC** | `Game` (modèle), `View` (Swing), `Controller` ; la `View` détecte le type de jeu par `instanceof` | Même découpage. Le modèle ne contient plus aucun code de dessin (`Entity.draw()` supprimé) ; la `View` aiguille sur `Game::type()` (pas de RTTI) |
| **Observer** | `Observable` + `List<Observer>` (`ArrayList`) + interface `Observer.update()` ; la liste est **copiée à chaque notification** (`new ArrayList<>(observers)`) | `Signal<void(const Game&), 2>` : tableau fixe de 2 `Delegate` (pointeur d'objet + pointeur de fonction, 8 octets) dans le jeu lui-même. Aucune interface, aucune allocation |
| **Callbacks** | Interfaces / lambdas | `Delegate::bind<&View::onGameChanged>(&view)` ; `std::function` écartée volontairement (cf. §3) |
| **Factory** | `GameFactory` : `new Pong()` / `new SpaceInvaders()`, ramasse-miettes | `GameHost` : **un bloc statique** dimensionné pour le plus gros jeu ; *placement new* + appel explicite du destructeur |
| **Entités** | Classe `Entity` (image `ImageIcon`, cache `HashMap`, `volatile boolean`, `double centerX()`), hiérarchie `Entity` → `Sprite` → ... | `struct Entity` plate (12 octets sur Cortex-M), pointeur vers un `Sprite` constant en flash, entiers 16/8 bits, pas de virtuel |
| **Projectiles** | `new Bullet(...)` à chaque tir, `ArrayList`, `removeIf` | `Pool<Bullet,16>` : 1 masque 32 bits, acquisition/libération en O(1) (`ctz`) |
| **Ennemis** | `List<Entity>` de 18 objets ; `move()` = 3 parcours + 18 écritures | **Offset de formation + masque de vie 18 bits** : `move()` = 2 additions + `ctz/clz`, `countAlive` = `popcount`, alien le plus bas = `clz` |
| **Boucle de jeu** | `javax.swing.Timer(30)` sur l'EDT ; `repaint()` planifié par Swing | Pas fixe de 30 ms piloté par SysTick, rattrapage borné (4 ticks max), rendu **uniquement si le modèle a changé et qu'un buffer est libre**, `WFI` sinon |
| **Entrées** | `KeyListener` (événements OS + répétition de touche) | Interruptions EXTI (fronts, anti-rebond 20 ms) verrouillées dans un masque atomique + lecture du niveau GPIO à chaque tick |
| **Affichage** | `Graphics2D`, antialiasing, `drawImage(img, x, y, w, h)` qui redimensionne **à chaque frame** | LTDC + 2 framebuffers RGB565 en SDRAM, **DMA2D** pour les aplats et le blend alpha ; sprites redimensionnés **une fois à la compilation** (`tools/gen_assets.py`) |
| **Aléatoire** | `Math.random()` / `Random` (double) | xorshift32 ; `p = 0,03` devient `1966/65536` ; tirage d'un index sans division |
| **Texte d'état** | `" Score: " + score + ...` (nouvelle `String` à chaque notification) | Formatage dans un tampon de pile de 40 octets, littéraux `const char*` en flash |
| **Décompte 3-2-1** | `System.currentTimeMillis()` | Compté en ticks : déterministe, **figé pendant la pause** (en Java, le temps passé en pause comptait : horloge murale) |

### Boucle principale (résumé)

```
SysTick 1 ms ──► tick de logique toutes les 30 ms : Controller::tick → Game::gameLoop → notify() → View.dirty
LTDC VSYNC   ──► HAL_LTDC_ReloadEventCallback : le buffer arrière redevient disponible
rendu si (dirty && canDraw()) : DMA2D remplit/blende dans le buffer arrière, puis flip programmé au prochain VSYNC
sinon : WFI (le CPU dort jusqu'à la prochaine interruption)
```

Le flip passe par `HAL_LTDC_Reload(VERTICAL_BLANKING)` : pas de tearing et le CPU n'attend jamais le balayage.

---

## 2. Avantages de l'implémentation C++

### 2.1 Gestion mémoire (chiffres mesurés sur le binaire ARM)

| Ressource | Valeur |
|---|---|
| Flash totale | **48 772 octets** (4,65 % du banc 1 de 1 Mo) : code 27 748 (HAL + BSP + projet), constantes 20 100 (dont **sprites 18 100** + police 760), vecteurs 664 |
| RAM statique | `.data` 208 + `.bss` 1 064 = **1 272 octets** (dont toute la partie jeu : `GameHost` 336, `Controller` 40, `View` 20) + 8 Ko de pile réservés, sur 128 Ko de DTCM |
| Tas | **0** : `malloc`, `free`, `_sbrk`, `operator new` absents du binaire (`firmware.map`), `_Min_Heap_Size = 0` |
| Framebuffers | 2 × 768 000 octets en SDRAM externe (1,5 Mo sur 32 Mo) |

- **Aucune allocation dans la boucle** : un tir = un bit dans un masque ; un nouveau jeu = reconstruction dans le même bloc. Plus de fragmentation, plus de pause de ramasse-miettes, empreinte connue à l'édition de liens.
- **Défaillance maîtrisée** : pool plein ⇒ `acquire()` renvoie `nullptr`, le tir est ignoré. Sur 200 parties jouées par un robot, le maximum observé est **9 projectiles simultanés** pour un pool de 16.
- `operator delete` est défini en piège (LED rouge) plutôt que d'embarquer `malloc/free` pour un code mort.

### 2.2 Temps réel

- **Travail borné** : toutes les boucles ont une borne statique (18 aliens, 16 projectiles, zones d'écran fixes). Aucune récursion, aucune allocation, aucun appel bloquant dans le tick.
- **Pas fixe** (30 ms, comme le `Timer` Java) avec rattrapage plafonné : si un tick est en retard, on rattrape au plus 4 pas puis on abandonne le retard au lieu de s'emballer.
- **ISR minuscules** : l'ISR EXTI lit deux registres et fait un `fetch_or` atomique (aucune boucle non bornée). Un appui plus court qu'un tick n'est donc jamais perdu.
- **Rendu découplé** de la logique et synchronisé sur le VSYNC ; le CPU ne fait plus de remplissage de pixels (DMA2D), sauf le texte.
- **Énergie** : `WFI` entre deux événements au lieu d'une boucle active.
- **Algorithmes réduits** : déplacement de la formation en O(1) ; test de fin de partie sur le seul alien vivant le plus bas (1 test au lieu de 18, équivalent car `collides(joueur)` implique `bas ≥ y joueur`) ; physique entière (le Java mêlait `double` et `int`).

### 2.3 Estimation du coût d'une frame (à confirmer sur la carte)

Cas le plus chargé (Space Invaders, tous les aliens) : fond du terrain 425 600 o + barre d'état ≈ 68 000 o
+ ~12 800 pixels de sprites (≈ 8 o/pixel : lecture sprite 4 + lecture fond 2 + écriture 2 ≈ 100 000 o) ≈ **0,6 Mo par frame**.
Avec un débit DMA2D→SDRAM réaliste de 100 à 200 Mo/s, cela donne **de l'ordre de 3 à 6 ms** sur les 30 ms d'un tick.
Le balayage LTDC consomme à part ≈ 46 Mo/s à 60 Hz (800×480×2 octets). C'est une estimation par le calcul, pas une mesure.

### 2.4 Qualité

- Le coeur (`include/arcade`, `src/arcade`) est **portable** : il compile et se teste sur PC grâce à deux « joints » résolus à l'édition de liens (`Gfx`, `Platform`), sans fonctions virtuelles ni `#ifdef`.
- Tests de non-régression sur PC : parité des 3,69 millions de positions d'aliens avec une transcription littérale de `Enemies.java`, parité de l'arrondi du rebond de balle avec `Math.round`, 200 parties de Space Invaders et une de Pong jouées par un robot, invariants vérifiés à chaque tick.

---

## 3. Inconvénients et limitations rencontrés (paradigme objet vs contraintes matérielles)

| Sujet | Limitation / compromis |
|---|---|
| **`std::function`** | Non utilisée : elle peut allouer au-delà de son petit tampon interne, lève `bad_function_call` (incompatible `-fno-exceptions`) et a un coût de taille/appel moins prévisible. Le `Delegate` maison est moins général : pas de capture d'état arbitraire, uniquement méthode membre ou fonction libre |
| **Observer** | Capacité fixe (2 abonnés par jeu) ; ajouter un 3ᵉ observateur impose d'augmenter `N`. Interdit de se désabonner pendant une émission (la copie défensive de la liste Java n'existe plus) |
| **Pas de RTTI / d'exceptions** | `instanceof` remplacé par `Game::type()` + `static_cast` : ajouter un jeu oblige à modifier un `switch` dans `View` et `GameHost` (le Java l'obtenait par polymorphisme/instanceof) |
| **Polymorphisme conservé « en gros »** | Les jeux restent virtuels (3 appels par tick) ; seuls les éléments fins (entités, balles, ennemis) sont des structures plates. Aller jusqu'à un `std::variant` aurait supprimé la vtable mais alourdi le code et la lecture sans gain mesurable ici |
| **Pool borné** | Un jeu qui produirait plus de 16 projectiles en même temps en perdrait. La taille (16) est justifiée par la mesure sur PC (max 9), pas par une preuve |
| **Fidélité au Java** | Différences volontaires : décompte figé en pause ; suite pseudo-aléatoire différente (xorshift ≠ `java.util.Random`, donc pas de parties rejouables à l'identique) ; probabilité de tir `1966/65536` au lieu de `0,03` exact ; mouvement par tick quand la touche est maintenue (le Java dépendait de la répétition de touche de l'OS) ; tir automatique toutes les 8 ticks si SEL reste appuyé ; arrêt par `BAS` seulement en pause (évite un arrêt accidentel du joystick) |
| **Rendu** | Terrain rendu en 1:1 (560×380) centré sur 800×480 : les sprites sont petits sur la dalle de 4". Pas d'antialiasing du texte (police bitmap 8×8, ASCII seul, pas d'accents). Le fond reste blanc comme en Java (les sprites sont noirs sur transparent), ce qui est éclatant sur un écran émissif |
| **Pipeline d'assets** | Les sprites sont figés à la taille d'affichage à la compilation : changer une taille impose de relancer `tools/gen_assets.py` (Pillow). ARGB8888 coûte 18 Ko de flash (négligeable ici, mais à reconsidérer avec beaucoup de sprites) |
| **Dépendance BSP/HAL** | Le BSP ST (LCD, SDRAM) est vendorisé tel quel ; il suppose HCLK = 200 MHz (SDRAM à 100 MHz) et un câblage d'alimentation en SMPS : changer l'horloge ou la configuration d'alimentation impose de revoir `Board.cpp` |
| **Un seul coeur** | Le Cortex-M4 n'est ni programmé ni utilisé ; il pourrait prendre le rendu ou les entrées, au prix d'une synchronisation HSEM et d'une mémoire partagée |
| **Rendu complet par frame** | On vide tout le terrain à chaque changement (≈ 0,4 Mo) au lieu de suivre des rectangles sales : plus simple et sans bug de double buffer, mais inutilement coûteux si le jeu devenait plus lent à calculer que cela |
| **Validation** | Matériel non testé (cf. §0). Les points à surveiller en premier : `Gfx_stm32.cpp` (programmation directe du DMA2D), la configuration MPU de la SDRAM (`Board.cpp`) et la configuration d'alimentation SMPS |

## 4. Pistes d'optimisation suivantes

1. Mesurer `tick` / `draw` avec l'overlay ; si besoin, ne redessiner que les rectangles modifiés (2 buffers ⇒ suivre les rectangles des deux dernières frames).
2. Placer les fonctions chaudes (`step`, `blit`, `fillRect`) en ITCM (64 Ko disponibles) si l'I-cache s'avère insuffisant.
3. Chaîner les travaux DMA2D par interruption (le CPU ne scrute plus la fin de chaque job).
4. Réduire les sprites en ARGB4444 ou L8+CLUT si la flash devient une contrainte.
5. Ajouter un chien de garde indépendant (IWDG) sur la boucle principale.
