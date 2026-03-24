#include <cmath>
#include <cstdlib>
#include <iostream>
#include <mpi.h>

using namespace std;

// Функция выделения памяти под массив
double *alloc_array(int n) {
  double *a = new double[n];
  return a;
}

// Функция освобождения памяти
void free_array(double *a) { delete[] a; }

// Последовательная версия функция умножения матрицы на вектор 100 раз
void mult_mv_seq(int n, double *A, double *x, double *y) {
  for (int k = 0; k < 100; k++) {
    for (int i = 0; i < n; i++) {
      y[i] = 0;
      for (int j = 0; j < n; j++) {
        y[i] += A[i * n + j] * x[j];
      }
    }
    // Вектор y переписывается в x
    for (int i = 0; i < n; i++) {
      x[i] = y[i];
    }
  }
}

// Параллельная версия функции умножения матрицы на вектор (с использованием
// MPI)
void mult_mv_mpi(int n, int rank, int size, double *A_global, double *x,
                 double *y_global) {
  int n1 = n / size;

  // Выделение памяти под локальные части
  double *A_local = alloc_array(n1 * n);
  double *y_local = alloc_array(n1);

  // Нулевой процесс распределяет части матрицы A всем процессам
  MPI_Scatter(A_global, n1 * n, MPI_DOUBLE, A_local, n1 * n, MPI_DOUBLE, 0,
              MPI_COMM_WORLD);

  for (int k = 0; k < 100; k++) {
    // Каждый процесс умножает свою часть матрицы на общий вектор x
    for (int i = 0; i < n1; i++) {
      y_local[i] = 0;
      for (int j = 0; j < n; j++) {
        y_local[i] += A_local[i * n + j] * x[j];
      }
    }

    // Собирает результаты y_local в общий вектор x для следующей итерации
    // каждый процесс обновляет свою копию вектора x новым значением y
    MPI_Allgather(y_local, n1, MPI_DOUBLE, x, n1, MPI_DOUBLE, MPI_COMM_WORLD);
  }

  // Сбор результирующего вектора на нулевом процессе
  MPI_Gather(y_local, n1, MPI_DOUBLE, y_global, n1, MPI_DOUBLE, 0,
             MPI_COMM_WORLD);

  free_array(A_local);
  free_array(y_local);
}

int main(int argc, char **argv) {
  int rank, size;

  MPI_Init(&argc, &argv);
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  int n =
      840; // размер задачи, кратен 2, 3, 4, 5, 6, 7, 8 для упрощения разбиения

  if (n % size != 0) {
    if (rank == 0) {
      cout << "Error: The number of processes (" << size
           << ") must divide matrix size (" << n << ") evenly." << endl;
    }
    MPI_Finalize();
    return 1;
  }

  double *A = nullptr;
  double *x_seq = nullptr;
  double *x_mpi = nullptr;
  double *y_seq = nullptr;
  double *y_mpi = nullptr;

  // Нулевой процесс выделяет память под полные массивы и инициализирует их
  if (rank == 0) {
    A = alloc_array(n * n);
    x_seq = alloc_array(n);
    x_mpi = alloc_array(n);
    y_seq = alloc_array(n);
    y_mpi = alloc_array(n);

    for (int i = 0; i < n; i++) {
      for (int j = 0; j < n; j++) {
        A[i * n + j] = (double)rand() / RAND_MAX;
      }
      double val = (double)rand() / RAND_MAX;
      x_seq[i] = val;
      x_mpi[i] = val; // Идентичные наборы данных для проверки корректности
      y_seq[i] = 0;
      y_mpi[i] = 0;
    }

    cout << "The Program is RUN on " << size << " CPU(s)" << endl;
    cout << "Matrix size: " << n << "x" << n << endl;
  }

  // Замер времени последовательной версии (выполняем только на rank 0)
  double t1_seq = 0, t2_seq = 0;
  if (rank == 0) {
    t1_seq = MPI_Wtime();
    mult_mv_seq(n, A, x_seq, y_seq);
    t2_seq = MPI_Wtime();
  }

  // Синхронизация перед началом параллельной версии
  MPI_Barrier(MPI_COMM_WORLD);

  // Рассылка начального вектора x_mpi всем процессам (т.к. функция обновляет
  // вектор x_mpi in-place) Изначально значения есть только у rank=0. Поэтому
  // сначала рассылаем изначальный вектор всем.
  if (rank != 0) {
    x_mpi = alloc_array(n);
  }
  MPI_Bcast(x_mpi, n, MPI_DOUBLE, 0, MPI_COMM_WORLD);

  double t1_mpi = MPI_Wtime();

  // Параллельное вычисление 100 умножений матрицы на вектор
  mult_mv_mpi(n, rank, size, A, x_mpi, y_mpi);

  MPI_Barrier(MPI_COMM_WORLD);
  double t2_mpi = MPI_Wtime();

  if (rank == 0) {
    double time_seq = t2_seq - t1_seq;
    double time_mpi = t2_mpi - t1_mpi;

    cout << "------------------------------------------" << endl;
    cout << "Sequential Time : " << time_seq << " seconds" << endl;
    cout << "Parallel Time   : " << time_mpi << " seconds" << endl;
    // Чтобы избежать деления на ноль если время слишком маленькое
    if (time_mpi > 0) {
      cout << "Speedup         : " << time_seq / time_mpi << endl;
      cout << "Efficiency      : " << (time_seq / time_mpi) / size << endl;
    }
    cout << "------------------------------------------" << endl;

    // Проверка корректности: сравниваем векторы y_seq и y_mpi
    double max_diff = 0.0;
    for (int i = 0; i < n; i++) {
      double diff = abs(y_seq[i] - y_mpi[i]);
      if (diff > max_diff) {
        max_diff = diff;
      }
    }

    if (max_diff < 1e-4) {
      cout << "Result is CORRECT!  (Max difference: " << max_diff << ")"
           << endl;
    } else {
      cout << "Result is INCORRECT! (Max difference: " << max_diff << ")"
           << endl;
    }

    free_array(A);
    free_array(x_seq);
    free_array(y_seq);
    free_array(y_mpi);
  }

  free_array(x_mpi);

  MPI_Finalize();
  return 0;
}
