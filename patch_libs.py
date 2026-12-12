"""Makes the "ESP8266 Weather Station" library survive slow HTTP responses.

The library restarts the whole ESP (ESP.restart()) if reading a response takes longer than 10 s, which happens with a
weak WiFi signal and leads to restart loops at startup. This script runs before every build and changes the library
sources in .pio/libdeps so that a slow response is only abandoned (the data received so far is used) and the limit is
30 s. It is safe to run repeatedly.
"""
import glob
import os

Import("env")  # noqa: F821 (provided by PlatformIO)

library_dir = os.path.join(env.subst("$PROJECT_LIBDEPS_DIR"), env.subst("$PIOENV"), "ESP8266 Weather Station", "src")  # noqa: F821

for path in glob.glob(os.path.join(library_dir, "*.cpp")):
    with open(path, "r", encoding="utf-8", errors="surrogateescape", newline="") as file:
        original = file.read()
    patched = original.replace("ESP.restart();", "break; // patched by patch_libs.py: no restart on a timeout")
    patched = patched.replace("lostTest = 10000UL;", "lostTest = 30000UL;")
    if patched != original:
        with open(path, "w", encoding="utf-8", errors="surrogateescape", newline="") as file:
            file.write(patched)
        print("patch_libs.py: patched " + os.path.basename(path))
