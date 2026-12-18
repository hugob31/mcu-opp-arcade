"""
Drapeaux réservés au C++ (évite les avertissements "valide pour C++ mais pas pour C" sur le HAL/BSP en C).
Exécuté par PlatformIO après le script de la plateforme (post:).
"""
Import("env")

CXX_ONLY = [
    "-std=gnu++17",
    "-fno-exceptions",            # pas de tables d'exceptions, pas de throw
    "-fno-rtti",                  # pas de typeid/dynamic_cast : on aiguille avec Game::type()
    "-fno-threadsafe-statics",    # pas de verrou/garde sur les statiques locales (mono-fil)
    "-fno-use-cxa-atexit",        # pas d'enregistrement de destructeurs globaux
]

def patch(e):
    flags = [f for f in e.get("CXXFLAGS", []) if not str(f).startswith("-std=")]
    e.Replace(CXXFLAGS=flags)
    e.Append(CXXFLAGS=CXX_ONLY)

patch(env)                        # bibliothèques / framework
env.Append(LINKFLAGS=["-mfpu=fpv5-d16", "-mfloat-abi=hard"])

try:
    Import("projenv")
    patch(projenv)                # sources du projet (src/)
except Exception:
    pass