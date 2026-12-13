#!/usr/bin/env bash
set -eu
g++ -std=c++17 -O3 -static -s -shared plugin.cpp -o TekSys.vst3 -lgdi32 -lcomdlg32 -luser32
g++ -std=c++17 -O2 -static smoke.cpp -o smoke.exe -lgdi32 -luser32
g++ -std=c++17 -O3 -static render.cpp -o render.exe
g++ -std=c++17 -O3 -static kicktest.cpp -o kicktest.exe
./kicktest.exe
./smoke.exe
./render.exe
