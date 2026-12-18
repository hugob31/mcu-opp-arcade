/**
 * Space Invaders + Pong — STM32H747I-DISCO (Cortex-M7, C++17, sans tas).
 *
 * Boucle principale = "fixed timestep + render quand il y a quelque chose à voir" :
 *
 *     [SysTick 1 ms] --> tick de jeu toutes les 30 ms (rattrapage borné)
 *                          Controller::tick(entrées EXTI) -> Game::gameLoop() -> notify() -> View::dirty
 *     [LTDC VSYNC]   --> canDraw() : le buffer arrière est libre
 *     rendu seulement si (dirty && canDraw()), sinon WFI (le CPU dort jusqu'à la prochaine interruption)
 */
#include <cstdint>

#include "arcade/Config.hpp"
#include "arcade/Controller.hpp"
#include "arcade/GameHost.hpp"
#include "arcade/StatusLeds.hpp"
#include "arcade/View.hpp"
#include "gfx/Gfx.hpp"
#include "platform/Platform.hpp"

namespace {

// Tout est statique : l'empreinte RAM est connue à l'édition de liens, rien n'est alloué ensuite.
arcade::GameHost gHost;
arcade::View gView;
arcade::Controller gController(gHost, gView);
arcade::StatusLeds gLeds;

}  // namespace

int main() {
  platform::init();

  using Slot = arcade::Game::ChangeSignal::Slot;
  gController.addGameObserver(Slot::bind<&arcade::View::onGameChanged>(&gView));            // Observer 1 : écran
  gController.addGameObserver(Slot::bind<&arcade::StatusLeds::onGameChanged>(&gLeds));      // Observer 2 : LEDs
  gController.setMenuHook(arcade::Delegate<void()>::bind<&arcade::StatusLeds::onMenu>(&gLeds));
  gController.begin();

  const uint32_t cpm = platform::cyclesPerMicro();
  uint32_t nextTick = platform::millis() + arcade::cfg::kTickMs;
  uint32_t tickUs = 0, frameUs = 0;                  // mesures affichées en bas à droite (ARCADE_PROFILE)

  for (;;) {
    const uint32_t now = platform::millis();

    // ---- Logique : pas fixe de 30 ms, au plus kMaxCatchUp ticks de rattrapage ----
    uint8_t steps = 0;
    while (static_cast<int32_t>(now - nextTick) >= 0) {
      const uint32_t t0 = platform::cycles();
      gController.tick(platform::input::poll(), platform::entropy());
      tickUs = (platform::cycles() - t0) / cpm;
      nextTick += arcade::cfg::kTickMs;
      if (++steps >= arcade::cfg::kMaxCatchUp) {     // trop de retard : on abandonne le rattrapage
        nextTick = now + arcade::cfg::kTickMs;
        break;
      }
    }

    // ---- Rendu : une fois par changement, jamais plus vite que l'écran ----
    if (gView.needsRedraw() && gfx::canDraw()) {
      const uint32_t t0 = platform::cycles();
      gView.setProfile(tickUs, frameUs);             // valeurs de la frame précédente
      gfx::beginFrame();
      gView.render();
      gfx::endFrame();
      frameUs = (platform::cycles() - t0) / cpm;
    }

    platform::sleepUntilInterrupt();                  // WFI : réveil au prochain SysTick / EXTI / LTDC
  }
}
