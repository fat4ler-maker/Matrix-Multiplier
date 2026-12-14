#include "matrix/matrix_multiplier.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <vector>

namespace
{
	template <typename Operation>
	long long MedianMicroseconds(Operation&& operation, std::size_t repetitions)
	{
		std::vector<long long> samples;
		samples.reserve(repetitions);
		operation();
		for (std::size_t i = 0; i < repetitions; ++i)
		{
			const auto start = std::chrono::steady_clock::now();
			operation();
			const auto end = std::chrono::steady_clock::now();
			samples.push_back(std::chrono::duration_cast<std::chrono::microseconds>(end - start).count());
		}
		std::sort(samples.begin(), samples.end());
		return samples[samples.size() / 2];
	}
}

int main()
{
	constexpr std::size_t size = 100;
	constexpr std::size_t repetitions = 25;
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

	matrix::Matrix scalarResult;
	matrix::Matrix automaticResult;
	const auto scalarTime = MedianMicroseconds([&] {
		scalarResult = matrix::HighPerformanceMultiplier::MultiplyScalar(a, b);
	}, repetitions);
	const auto automaticTime = MedianMicroseconds([&] {
		automaticResult = matrix::HighPerformanceMultiplier::Multiply(a, b);
	}, repetitions);

	std::cout << "Scalar median (100x100, " << repetitions << " repetitions): " << scalarTime << " us\n";
	std::cout << "Auto median (100x100, " << repetitions << " repetitions): " << automaticTime << " us\n";
	std::cout << "Result check: " << (scalarResult == automaticResult ? "identical" : "different") << '\n';
	return scalarResult == automaticResult ? 0 : 1;
}
