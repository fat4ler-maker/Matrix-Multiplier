#pragma once

#include <cstddef>
#include <vector>

namespace matrix
{
	using Matrix = std::vector<std::vector<double>>;
	inline constexpr std::size_t kMaxDimension = 100;
	inline constexpr std::size_t kMaxDeterminantDimension = 10;

	class HighPerformanceMultiplier
	{
	public:
		/** Add two matrices of identical dimensions. */
		static Matrix Add(const Matrix& a, const Matrix& b);

		/** Subtract b from a; both matrices must have identical dimensions. */
		static Matrix Subtract(const Matrix& a, const Matrix& b);

		/** Multiply every element by scalar. */
		static Matrix MultiplyByScalar(const Matrix& value, double scalar);

		/** Multiply matrices, dispatching to AVX2 for supported 4-aligned dimensions. */
		static Matrix Multiply(const Matrix& a, const Matrix& b);

		/** Portable cache-friendly reference implementation. */
		static Matrix MultiplyScalar(const Matrix& a, const Matrix& b);

		/** AVX2 implementation; dimensions must be multiples of four and CPU must support AVX2. */
		static Matrix MultiplySimd(const Matrix& a, const Matrix& b);

		/** Return the transpose of a matrix. */
		static Matrix Transpose(const Matrix& value);

		/** Return the sum of the main diagonal of a square matrix. */
		static double Trace(const Matrix& value);

		/** Return the determinant using Gaussian elimination with partial pivoting. */
		static double Determinant(const Matrix& value);
	};
}
