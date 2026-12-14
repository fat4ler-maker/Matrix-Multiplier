#include "matrix/matrix_multiplier.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

#if defined(MATRIX_HAS_AVX2_KERNEL)
namespace matrix::detail
{
	bool Avx2Available();
	Matrix MultiplyAvx2Unchecked(const Matrix& a, const Matrix& b);
}
#endif

namespace
{
	void ValidateMatrix(const matrix::Matrix& value, const char* name)
	{
		if (value.empty() || value.front().empty())
		{
			throw std::invalid_argument(std::string(name) + " must not be empty");
		}
		if (value.size() > matrix::kMaxDimension || value.front().size() > matrix::kMaxDimension)
		{
			throw std::invalid_argument(std::string(name) + " dimensions must not exceed 100x100");
		}

		const std::size_t columns = value.front().size();
		for (const auto& row : value)
		{
			if (row.size() != columns)
			{
				throw std::invalid_argument(std::string(name) + " must be rectangular");
			}
			for (const double element : row)
			{
				if (!std::isfinite(element))
				{
					throw std::invalid_argument(std::string(name) + " elements must be finite");
				}
			}
		}
	}

	void ValidateSameDimensions(const matrix::Matrix& a, const matrix::Matrix& b)
	{
		ValidateMatrix(a, "Matrix A");
		ValidateMatrix(b, "Matrix B");
		if (a.size() != b.size() || a.front().size() != b.front().size())
		{
			throw std::invalid_argument("Matrices must have identical dimensions");
		}
	}

	void ValidateMultiplication(const matrix::Matrix& a, const matrix::Matrix& b)
	{
		ValidateMatrix(a, "Matrix A");
		ValidateMatrix(b, "Matrix B");
		if (a.front().size() != b.size())
		{
			throw std::invalid_argument("Number of columns in A must equal number of rows in B");
		}
	}
}

namespace matrix
{
	Matrix HighPerformanceMultiplier::Add(const Matrix& a, const Matrix& b)
	{
		ValidateSameDimensions(a, b);
		Matrix result = a;
		for (std::size_t i = 0; i < a.size(); ++i)
		{
			for (std::size_t j = 0; j < a[i].size(); ++j)
			{
				result[i][j] += b[i][j];
			}
		}
		return result;
	}

	Matrix HighPerformanceMultiplier::Subtract(const Matrix& a, const Matrix& b)
	{
		ValidateSameDimensions(a, b);
		Matrix result = a;
		for (std::size_t i = 0; i < a.size(); ++i)
		{
			for (std::size_t j = 0; j < a[i].size(); ++j)
			{
				result[i][j] -= b[i][j];
			}
		}
		return result;
	}

	Matrix HighPerformanceMultiplier::MultiplyByScalar(const Matrix& value, double scalar)
	{
		ValidateMatrix(value, "Matrix");
		if (!std::isfinite(scalar))
		{
			throw std::invalid_argument("Scalar must be finite");
		}
		Matrix result = value;
		for (auto& row : result)
		{
			for (double& element : row)
			{
				element *= scalar;
			}
		}
		return result;
	}

	Matrix HighPerformanceMultiplier::Multiply(const Matrix& a, const Matrix& b)
	{
		ValidateMultiplication(a, b);
#if defined(MATRIX_HAS_AVX2_KERNEL)
		const bool dimensionsAligned = a.size() % 4 == 0 && a.front().size() % 4 == 0 &&
			b.size() % 4 == 0 && b.front().size() % 4 == 0;
		if (dimensionsAligned && detail::Avx2Available())
		{
			return detail::MultiplyAvx2Unchecked(a, b);
		}
#endif
		return MultiplyScalar(a, b);
	}

	Matrix HighPerformanceMultiplier::MultiplyScalar(const Matrix& a, const Matrix& b)
	{
		ValidateMultiplication(a, b);
		const std::size_t rowsA = a.size();
		const std::size_t colsA = a.front().size();
		const std::size_t colsB = b.front().size();
		Matrix result(rowsA, std::vector<double>(colsB, 0.0));

		for (std::size_t i = 0; i < rowsA; ++i)
		{
			for (std::size_t k = 0; k < colsA; ++k)
			{
				const double aValue = a[i][k];
				for (std::size_t j = 0; j < colsB; ++j)
				{
					result[i][j] += aValue * b[k][j];
				}
			}
		}
		return result;
	}

	Matrix HighPerformanceMultiplier::MultiplySimd(const Matrix& a, const Matrix& b)
	{
		ValidateMultiplication(a, b);
		if (a.size() % 4 != 0 || a.front().size() % 4 != 0 ||
			b.size() % 4 != 0 || b.front().size() % 4 != 0)
		{
			throw std::invalid_argument("SIMD multiplication requires all dimensions to be multiples of four");
		}
#if defined(MATRIX_HAS_AVX2_KERNEL)
		if (detail::Avx2Available())
		{
			return detail::MultiplyAvx2Unchecked(a, b);
		}
#endif
		throw std::runtime_error("AVX2 is not available on this build or processor");
	}

	Matrix HighPerformanceMultiplier::Transpose(const Matrix& value)
	{
		ValidateMatrix(value, "Matrix");
		Matrix result(value.front().size(), std::vector<double>(value.size()));
		for (std::size_t i = 0; i < value.size(); ++i)
		{
			for (std::size_t j = 0; j < value[i].size(); ++j)
			{
				result[j][i] = value[i][j];
			}
		}
		return result;
	}

	double HighPerformanceMultiplier::Trace(const Matrix& value)
	{
		ValidateMatrix(value, "Matrix");
		if (value.size() != value.front().size())
		{
			throw std::invalid_argument("Trace is defined only for square matrices");
		}
		double result = 0.0;
		for (std::size_t i = 0; i < value.size(); ++i)
		{
			result += value[i][i];
		}
		return result;
	}

	double HighPerformanceMultiplier::Determinant(const Matrix& value)
	{
		ValidateMatrix(value, "Matrix");
		if (value.size() != value.front().size())
		{
			throw std::invalid_argument("Determinant is defined only for square matrices");
		}
		const std::size_t size = value.size();
		if (size > kMaxDeterminantDimension)
		{
			throw std::invalid_argument("Determinant is limited to 10x10 matrices");
		}

		Matrix work = value;
		double determinant = 1.0;
		double scale = 0.0;
		for (const auto& row : work)
		{
			for (const double element : row)
			{
				scale = std::max(scale, std::abs(element));
			}
		}
		const double tolerance = std::numeric_limits<double>::epsilon() * size * scale;

		for (std::size_t column = 0; column < size; ++column)
		{
			std::size_t pivot = column;
			for (std::size_t row = column + 1; row < size; ++row)
			{
				if (std::abs(work[row][column]) > std::abs(work[pivot][column]))
				{
					pivot = row;
				}
			}
			if (std::abs(work[pivot][column]) <= tolerance)
			{
				return 0.0;
			}
			if (pivot != column)
			{
				std::swap(work[pivot], work[column]);
				determinant = -determinant;
			}

			const double pivotValue = work[column][column];
			determinant *= pivotValue;
			for (std::size_t row = column + 1; row < size; ++row)
			{
				const double factor = work[row][column] / pivotValue;
				for (std::size_t j = column + 1; j < size; ++j)
				{
					work[row][j] -= factor * work[column][j];
				}
			}
		}
		return determinant;
	}
}
