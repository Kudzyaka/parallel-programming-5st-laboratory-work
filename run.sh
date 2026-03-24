#!/bin/bash

# Скрипт для быстрого запуска программы (принимает количество процессов как аргумент)
# Использование: ./run.sh 4

NUM_PROCS=${1:-4} # По умолчанию 4 процесса, если не передать аргумент

echo "Запуск программы на $NUM_PROCS процессах..."
"/c/Program Files/Microsoft MPI/Bin/mpiexec.exe" -n $NUM_PROCS ./main.exe
