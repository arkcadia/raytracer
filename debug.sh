#!/usr/bin/bash

cmake -B build/ -DCMAKE_BUILD_TYPE=debug && make -C build/ --no-print-directory
mv build/raytracer .

rm -rf plugins
mkdir plugins
mv build/lib/*.so plugins/
