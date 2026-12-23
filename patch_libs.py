"""Makes the "ESP8266 Weather Station" library survive slow HTTP responses.

The library restarts the whole ESP (ESP.restart()) if reading a response takes longer than 10 s, which happens with a
weak WiFi signal and leads to restart loops at startup. This script runs before every build and changes the library
sources in .pio/libdeps so that a slow response is only abandoned (the data received so far is used) and the limit is
30 s. It also adds the wind gust (windGust) to the current weather data. It is safe to run repeatedly.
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
    # wind gusts: "wind": {"speed": 1.5, "deg": 226, "gust": 4.2}
    if os.path.basename(path) == "OpenWeatherMapCurrent.cpp" and "windGust" not in patched:
        patched = patched.replace(
            'if (currentKey == "deg") {',
            'if (currentKey == "gust") { this->data->windGust = value.toFloat(); } // patched by patch_libs.py\n'
            '  if (currentKey == "deg") {')
    if patched != original:
        with open(path, "w", encoding="utf-8", errors="surrogateescape", newline="") as file:
            file.write(patched)
        print("patch_libs.py: patched " + os.path.basename(path))

header = os.path.join(library_dir, "OpenWeatherMapCurrent.h")
with open(header, "r", encoding="utf-8", errors="surrogateescape", newline="") as file:
    original = file.read()
if "windGust" not in original:
    patched = original.replace("float windDeg;", "float windDeg;\n  float windGust; // patched by patch_libs.py", 1)
    if patched != original:
        with open(header, "w", encoding="utf-8", errors="surrogateescape", newline="") as file:
            file.write(patched)
        print("patch_libs.py: patched OpenWeatherMapCurrent.h")
