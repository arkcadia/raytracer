#!/usr/bin/bash

cmake -B build/ && make -C build/ --no-print-directory

mv build/raytracer .

rm -rf plugins
mkdir plugins
mv build/lib/*.so plugins/
