#!/bin/bash
if [ -v DEBUG ] && [ "$DEBUG" -eq 1 ]; then
  g++ -lreadline -std=c++20 -Wall -Wextra -Wpedantic -ggdb comp.cpp -o comp -fsanitize=address,undefined
else
  g++ -lreadline -std=c++20 -Wall -Wextra -Wpedantic -O3 comp.cpp -o comp
fi
