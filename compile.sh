#!/bin/bash

# Скрипт для быстрой компиляции программы MPI

echo "Компилируем main.cpp..."
/c/msys64/mingw64/bin/g++ main.cpp -o main.exe -I/c/msys64/mingw64/include -L/c/msys64/mingw64/lib -lmsmpi

if [ $? -eq 0 ]; then
    echo "Компиляция прошла успешно! Файл main.exe создан."
    echo "Запуск: '/c/Program Files/Microsoft MPI/Bin/mpiexec.exe' -n 4 ./main.exe"
else
    echo "Произошла ошибка при компиляции."
fi
