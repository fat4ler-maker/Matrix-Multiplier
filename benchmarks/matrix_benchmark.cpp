#include "matrix/matrix_multiplier.h"

#include <chrono>
#include <iostream>

int main()
{
	constexpr std::size_t size = 100;
	matrix::Matrix a(size, std::vector<double>(size));
	matrix::Matrix b(size, std::vector<double>(size));
	for (std::size_t i = 0; i < size; ++i)
	{
		for (std::size_t j = 0; j < size; ++j)
		{
			a[i][j] = static_cast<double>((i + j) % 7);
			b[i][j] = static_cast<double>((i * 2 + j) % 11);
		}
	}

	const auto startScalar = std::chrono::steady_clock::now();
	const auto scalarResult = matrix::HighPerformanceMultiplier::MultiplyScalar(a, b);
	const auto endScalar = std::chrono::steady_clock::now();
	const auto startAuto = std::chrono::steady_clock::now();
	const auto autoResult = matrix::HighPerformanceMultiplier::Multiply(a, b);
	const auto endAuto = std::chrono::steady_clock::now();

	const auto scalarTime = std::chrono::duration_cast<std::chrono::microseconds>(endScalar - startScalar).count();
	const auto autoTime = std::chrono::duration_cast<std::chrono::microseconds>(endAuto - startAuto).count();
	std::cout << "Scalar (100x100): " << scalarTime << " us\n";
	std::cout << "Auto (100x100): " << autoTime << " us\n";
	std::cout << "Result check: " << (scalarResult == autoResult ? "identical" : "different") << '\n';
	return scalarResult == autoResult ? 0 : 1;
}
