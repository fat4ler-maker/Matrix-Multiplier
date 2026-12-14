#include "matrix/matrix_multiplier.h"

#include <cmath>
#include <cstddef>
#include <iostream>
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

	void CheckNear(double actual, double expected, const std::string& name)
	{
		Check(std::abs(actual - expected) <= 1e-9 * std::max(1.0, std::abs(expected)), name);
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
	Check(HighPerformanceMultiplier::Multiply({{1.0, 2.0}, {3.0, 4.0}}, {{5.0, 6.0}, {7.0, 8.0}})
		== Matrix{{19.0, 22.0}, {43.0, 50.0}}, "2x2 multiplication");
	Check(HighPerformanceMultiplier::Transpose({{1.0, 2.0, 3.0}, {4.0, 5.0, 6.0}})
		== Matrix{{1.0, 4.0}, {2.0, 5.0}, {3.0, 6.0}}, "transpose");
	CheckNear(HighPerformanceMultiplier::Trace({{1.0, 2.0}, {3.0, 4.0}}), 5.0, "trace");
	CheckNear(HighPerformanceMultiplier::Determinant({{1.0, 2.0}, {3.0, 4.0}}), -2.0, "2x2 determinant");
	CheckNear(HighPerformanceMultiplier::Determinant({{1.0, 2.0, 3.0}, {0.0, 4.0, 5.0}, {1.0, 0.0, 6.0}}), 22.0, "3x3 determinant");
	CheckNear(HighPerformanceMultiplier::Determinant({{1.0, 2.0}, {2.0, 4.0}}), 0.0, "singular determinant");

	bool incompatible = false;
	try
	{
		HighPerformanceMultiplier::Add({{1.0, 2.0}}, {{1.0}, {2.0}});
	}
	catch (const std::invalid_argument&)
	{
		incompatible = true;
	}
	Check(incompatible, "incompatible addition throws invalid_argument");

	Matrix tiny(100, std::vector<double>(100, 1e-300));
	Matrix huge(100, std::vector<double>(100, 1e100));
	const Matrix mixed = HighPerformanceMultiplier::Multiply(tiny, huge);
	Check(mixed.size() == 100 && mixed.front().size() == 100,
		"100x100 mixed-scale multiplication dimensions");

	Matrix squareA(100, std::vector<double>(100, 1.0));
	Matrix squareB(100, std::vector<double>(100, 1.0));
	const Matrix stress = HighPerformanceMultiplier::Multiply(squareA, squareB);
	CheckNear(stress[50][50], 100.0, "100x100 stress multiplication");

	return failures == 0 ? 0 : 1;
}
