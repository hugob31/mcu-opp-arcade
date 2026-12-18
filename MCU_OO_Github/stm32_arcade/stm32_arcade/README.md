# Space Invaders + Pong — STM32H747I-DISCO (C++17, sans tas)

Portage du TP Java (MVC + Observer) vers un firmware C++ pour le **coeur Cortex-M7** de la carte
STM32H747I-DISCO. Seuls **Pong** et **Space Invaders** sont portés (Snake, Race et les circuits du projet
Java sont hors périmètre). Le détail des choix, des gains mesurés et des limites est dans
[`analyse_migration.md`](analyse_migration.md).

## Compiler et flasher (PlatformIO)

```bash
pio run                 # compile
pio run -t upload       # flashe via le ST-LINK embarqué (USB CN6)
```

`platformio.ini` utilise `framework = stm32cube`, un script d'édition de liens du projet
(`ld/STM32H747XIHx_CM7_FLASH.ld`) et la configuration HAL du projet (`include/stm32h7xx_hal_conf.h`).
Le BSP ST de la carte (LCD DSI/LTDC/DMA2D + SDRAM) est **vendorisé** dans `src/bsp/` (licence BSD-3, fichiers ST
non modifiés) : rien d'autre à installer.

Pour STM32CubeIDE : créer un projet pour la STM32H747I-DISCO (coeur CM7), copier `src/` et `include/`,
utiliser `ld/STM32H747XIHx_CM7_FLASH.ld`, définir `USE_HAL_DRIVER`, `STM32H747xx`, `CORE_CM7`,
`USE_PWR_DIRECT_SMPS_SUPPLY`, activer les modules HAL de `include/stm32h7xx_hal_conf.h` et supprimer le `main.c` généré.

## Commandes

| Entrée | Menu | En jeu | Pause | Partie terminée |
|---|---|---|---|---|
| Joystick GAUCHE / DROITE | — | déplacer (raquette / vaisseau) | — | — |
| Joystick HAUT / BAS | choisir le jeu | — | BAS = arrêt | — |
| Joystick SEL (appui central) | lancer | tirer (Space Invaders, auto-répétition) | — | rejouer |
| Bouton WAKE (B1) | lancer | pause | reprendre | retour menu |
| WAKE maintenu ~1 s | — | retour au menu (depuis n'importe quel état) | | |

LED : verte = en jeu, orange = pause/décompte, rouge = perdu, bleue = gagné.
Codes d'erreur (LED rouge qui clignote en boucle) : 1 = PLL/oscillateur, 2 = arbre d'horloges,
3 = init écran/SDRAM, 4/5/6/7 = HardFault/MemManage/BusFault/UsageFault, 8 = `delete` appelé (ne doit jamais arriver).

En bas à droite de l'écran, `tick` et `draw` donnent les durées réelles (µs) du dernier pas de logique et de la
dernière frame (`-DARCADE_PROFILE=0` pour les masquer).

## Arborescence

```
platformio.ini            config PlatformIO (cube, linker script, drapeaux)
ld/                       script d'édition de liens du M7 (code en flash, données+pile en DTCM, pas de tas)
include/arcade/           coeur PORTABLE : Game, Pong, SpaceInvaders, Enemies, Controller, View,
                          Signal/Delegate (Observer léger), Pool (pool d'objets), Entity, Rng, GameHost
include/gfx, platform/    "joints" matériels : API graphique et API plateforme (2 implémentations chacune)
src/arcade, src/gfx       implémentations portables (modèle, contrôleur, vue, texte bitmap)
src/platform/stm32/       Board (horloges, MPU, caches), Gfx_stm32 (DMA2D + LTDC double buffer),
                          Input_stm32 (GPIO + EXTI), Interrupts, Syscalls
src/bsp/                  BSP ST vendorisé (LCD NT35510/OTM8009A, SDRAM IS42S32800J)
src/assets/Sprites.cpp    sprites ARGB8888 pré-mis à l'échelle (GENERÉ depuis assets/*.png)
src/gfx/Font8x8.cpp       police 8x8 (GENERÉ, domaine public)
tools/gen_assets.py       régénère Sprites.cpp et Font8x8.cpp
host_test/                tests natifs sur PC (g++) + rendu logiciel -> captures PPM
```

## Tests sur PC (sans carte)

```bash
make -C host_test run     # tests + captures d'écran (shot_*.ppm)
make -C host_test asan    # mêmes tests sous AddressSanitizer + UBSan
```

## Ce qui a été vérifié, et ce qui ne l'a pas été

Vérifié : la logique de jeu et le rendu logiciel sous g++ (tests de parité avec le comportement Java, parties
complètes jouées par un robot, ASAN/UBSan propres) ; la compilation et l'édition de liens ARM avec
arm-none-eabi-gcc 13.2.1 (hard-float, `-O2`, C++17, sans exceptions/RTTI) avec le HAL/BSP ST ; la syntaxe de
`platformio.ini` (`pio project config`).

**Non vérifié : l'exécution sur la carte** (pas de matériel disponible) ni un `pio run` complet (les paquets
PlatformIO n'étaient pas téléchargeables dans l'environnement de génération). Premier essai : si l'écran reste noir,
regarder les LED (codes ci-dessus) puis les compteurs `gDma2dErrors` / `gDma2dTimeouts` de `Gfx_stm32.cpp` au débogueur.

## Licences tierces

BSP et composants ST : BSD-3-Clause (`LICENSE.md` dans chaque dossier de `src/bsp/`). Le HAL/CMSIS est fourni
par PlatformIO. Police 8x8 : domaine public (D. Hepper, `tools/font8x8_basic.h`).
