#include <iostream>
#include <cstdlib>
#include <mpi.h>

using namespace std;

// Функция выделения памяти под вектор
double* alloc_array(int n)
{
	double* a = new double[n];
	return a;
}

// Функция освобождения памяти 
int free_array(double* a, int n)
{
	delete[] a;
	return 0;
}

int mult_mv(int n, double* A, double* x, double* y)
{
	// Определения числа доступных процессов

	// Распределение подзадач 

	// Начальное распределение данных

	// Умножение матрицы на вектор
	for (int k = 0; k < 100; k++)
	{
		for (int i = 0; i < n; i++)
		{
			y[i] = 0;
			for (int j = 0; j < n; j++)
			{
				y[i] += A[i*n + j] * x[j];
			}
		}
		for (int i = 0; i < n; i++)
		{
			x[i] = y[i];
		}
	}

	// Сбор решения

	return 0;
}

int main(int argc, char **argv)
{
	// Иницилизация MPI
	int rank, size;
	MPI_Init(&argc, &argv);
	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
	MPI_Comm_size(MPI_COMM_WORLD, &size);

	// Определение размера задачи и подзадач
	int n = 840;  // размер кратен 2, 3, 4, 5, 6, 7, 8 для упрощения разбиения
	int n1 = n / size;
	//if (rank < n - n1 * size) n1++;  // для некратного размера

	// Выделение памяти 
	double *A = alloc_array(n*n); // матрица как одномерный массив
	double *x = alloc_array(n);
	double *y = alloc_array(n);

	// Заполнение матрицы А и вектора х
	if (rank == 0)
	{
		for (int i = 0; i < n; i++)
		{
			for (int j = 0; j < n; j++)
			{
				A[i*n + j] = (double)rand() / RAND_MAX;
			}
			x[i] = (double)rand() / RAND_MAX;
			y[i] = 0;
		}
	}

	MPI_Barrier(MPI_COMM_WORLD);

	mult_mv(n, A, x, y);

	if (rank == 0) {
		cout << "The Program is RUN on " << size << " CPU" << endl;
		cout << " y[0] = " << y[0] << "!" << endl;
	}
	
	// Проверка корректности результата произведения

	free_array(A, n*n);
	free_array(x, n);
	free_array(y, n);
	MPI_Finalize();
	return 0;
}

