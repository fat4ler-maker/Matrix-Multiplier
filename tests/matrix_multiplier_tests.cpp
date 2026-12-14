#include "matrix/matrix_multiplier.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
	std::size_t failures = 0;

	void Check(bool condition, const std::string& name)
	{
		if (condition)
		{
			std::cout << "PASS " << name << '\n';
		}
		else
		{
			std::cerr << "FAIL " << name << '\n';
			++failures;
		}
	}

	void CheckNear(double actual, double expected, const std::string& name, double relativeTolerance = 1e-10)
	{
		const double difference = std::abs(actual - expected);
		const double tolerance = relativeTolerance * std::abs(expected);
		Check(difference <= tolerance || actual == expected, name);
	}

	template <typename Exception, typename Function>
	void CheckThrows(Function&& function, const std::string& name)
	{
		bool threwExpected = false;
		try
		{
			function();
		}
		catch (const Exception&)
		{
			threwExpected = true;
		}
		catch (...)
		{
		}
		Check(threwExpected, name);
	}

	bool MatricesNear(const matrix::Matrix& a, const matrix::Matrix& b)
	{
		if (a.size() != b.size())
		{
			return false;
		}
		for (std::size_t i = 0; i < a.size(); ++i)
		{
			if (a[i].size() != b[i].size())
			{
				return false;
			}
			for (std::size_t j = 0; j < a[i].size(); ++j)
			{
				const double expected = b[i][j];
				if (std::abs(a[i][j] - expected) > 1e-12 * std::abs(expected) && a[i][j] != expected)
				{
					return false;
				}
			}
		}
		return true;
	}
}

int main()
{
	using matrix::Matrix;
	using matrix::HighPerformanceMultiplier;

	Check(HighPerformanceMultiplier::Add({{1.0, 2.0}, {3.0, -4.0}}, {{5.0, 0.0}, {-2.0, 4.0}})
		== Matrix{{6.0, 2.0}, {1.0, 0.0}}, "addition with negatives and zero");
	Check(HighPerformanceMultiplier::Subtract({{5.0, 2.0}, {3.0, 4.0}}, {{2.0, 2.0}, {1.0, 4.0}})
		== Matrix{{3.0, 0.0}, {2.0, 0.0}}, "subtraction");
	Check(HighPerformanceMultiplier::MultiplyByScalar({{1.0, -2.0}}, 0.0)
		== Matrix{{0.0, 0.0}}, "scalar multiplication by zero");
	Check(HighPerformanceMultiplier::MultiplyByScalar({{1.0, -2.0}}, -2.5)
		== Matrix{{-2.5, 5.0}}, "scalar multiplication by negative fraction");
	Check(HighPerformanceMultiplier::Multiply({{1.0, 2.0}, {3.0, 4.0}}, {{5.0, 6.0}, {7.0, 8.0}})
		== Matrix{{19.0, 22.0}, {43.0, 50.0}}, "2x2 multiplication");
	Check(HighPerformanceMultiplier::Transpose({{1.0, 2.0, 3.0}, {4.0, 5.0, 6.0}})
		== Matrix{{1.0, 4.0}, {2.0, 5.0}, {3.0, 6.0}}, "transpose");
	CheckNear(HighPerformanceMultiplier::Trace({{1.0, 2.0}, {3.0, 4.0}}), 5.0, "trace");
	CheckNear(HighPerformanceMultiplier::Determinant({{1.0, 2.0}, {3.0, 4.0}}), -2.0, "2x2 determinant");
	CheckNear(HighPerformanceMultiplier::Determinant({{1.0, 2.0, 3.0}, {0.0, 4.0, 5.0}, {1.0, 0.0, 6.0}}), 22.0, "3x3 determinant");
	CheckNear(HighPerformanceMultiplier::Determinant({{0.0, 1.0}, {1.0, 0.0}}), -1.0, "determinant with row pivot and sign change");
	CheckNear(HighPerformanceMultiplier::Determinant({{1.0, 2.0}, {2.0, 4.0}}), 0.0, "singular determinant");
	CheckNear(HighPerformanceMultiplier::Determinant({{7.5}}), 7.5, "1x1 determinant");

	CheckThrows<std::invalid_argument>([] { HighPerformanceMultiplier::Add({{1.0, 2.0}}, {{1.0}, {2.0}}); },
		"incompatible addition throws invalid_argument");
	CheckThrows<std::invalid_argument>([] { HighPerformanceMultiplier::Multiply({{1.0, 2.0}}, {{1.0, 2.0}}); },
		"incompatible multiplication throws invalid_argument");
	CheckThrows<std::invalid_argument>([] { HighPerformanceMultiplier::Add({}, {}); },
		"empty matrix rejected");
	CheckThrows<std::invalid_argument>([] { HighPerformanceMultiplier::Transpose({{1.0}, {2.0, 3.0}}); },
		"non-rectangular matrix rejected");
	CheckThrows<std::invalid_argument>([] { HighPerformanceMultiplier::MultiplyByScalar({{std::numeric_limits<double>::infinity()}}, 2.0); },
		"non-finite matrix element rejected");
	CheckThrows<std::invalid_argument>([] { HighPerformanceMultiplier::Determinant(Matrix(11, std::vector<double>(11, 1.0))); },
		"determinant above supported size rejected");

	Matrix tiny(100, std::vector<double>(100, 1e-300));
	Matrix huge(100, std::vector<double>(100, 1e100));
	const Matrix mixed = HighPerformanceMultiplier::Multiply(tiny, huge);
	Check(mixed.size() == 100 && mixed.front().size() == 100,
		"100x100 mixed-scale multiplication dimensions");
	CheckNear(mixed[0][0], 1e-198, "100x100 very small and large values preserve numeric result");

	Matrix squareA(100, std::vector<double>(100, 1.0));
	Matrix squareB(100, std::vector<double>(100, 1.0));
	const Matrix stress = HighPerformanceMultiplier::Multiply(squareA, squareB);
	CheckNear(stress[50][50], 100.0, "100x100 stress multiplication result");
	Check(std::all_of(stress.begin(), stress.end(), [](const auto& row) {
		return std::all_of(row.begin(), row.end(), [](double value) { return value == 100.0; });
	}), "all 100x100 stress multiplication cells are correct");

	Matrix alignedA(4, std::vector<double>(4));
	Matrix alignedB(4, std::vector<double>(4));
	for (std::size_t i = 0; i < 4; ++i)
	{
		for (std::size_t j = 0; j < 4; ++j)
		{
			alignedA[i][j] = static_cast<double>(i + j + 1);
			alignedB[i][j] = static_cast<double>(static_cast<int>((i * 3 + j) % 7) - 2);
		}
	}
	const Matrix expectedSimd = HighPerformanceMultiplier::MultiplyScalar(alignedA, alignedB);
	try
	{
		Check(MatricesNear(HighPerformanceMultiplier::MultiplySimd(alignedA, alignedB), expectedSimd),
			"AVX2 implementation matches scalar reference");
	}
	catch (const std::runtime_error&)
	{
		std::cout << "SKIP AVX2 implementation unavailable on this build or processor\n";
	}
	CheckThrows<std::invalid_argument>([] { HighPerformanceMultiplier::MultiplySimd({{1.0}}, {{1.0}}); },
		"SIMD rejects dimensions not divisible by four");

	return failures == 0 ? 0 : 1;
}
