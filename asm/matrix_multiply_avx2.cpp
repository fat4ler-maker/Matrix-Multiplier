#include "matrix/matrix_multiplier.h"

#include <vector>

#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <cpuid.h>
#include <immintrin.h>
#endif

namespace
{
	bool CpuSupportsAvx2()
	{
#if defined(_MSC_VER)
		int cpuInfo[4] = {};
		__cpuid(cpuInfo, 0);
		if (cpuInfo[0] < 7)
		{
			return false;
		}
		__cpuid(cpuInfo, 1);
		if ((cpuInfo[2] & (1 << 27)) == 0 || (cpuInfo[2] & (1 << 28)) == 0)
		{
			return false;
		}
		const unsigned long long xcrFeatureMask = _xgetbv(0);
		if ((xcrFeatureMask & 0x6) != 0x6)
		{
			return false;
		}
		__cpuidex(cpuInfo, 7, 0);
		return (cpuInfo[1] & (1 << 5)) != 0;
#else
		unsigned int eax;
		unsigned int ebx;
		unsigned int ecx;
		unsigned int edx;
		if (!__get_cpuid(1, &eax, &ebx, &ecx, &edx) ||
			(ecx & (1u << 27)) == 0 || (ecx & (1u << 28)) == 0)
		{
			return false;
		}
		unsigned int xcrLow;
		unsigned int xcrHigh;
		__asm__ volatile("xgetbv" : "=a"(xcrLow), "=d"(xcrHigh) : "c"(0));
		if ((xcrLow & 0x6) != 0x6)
		{
			return false;
		}
		if (!__get_cpuid_count(7, 0, &eax, &ebx, &ecx, &edx))
		{
			return false;
		}
		return (ebx & (1u << 5)) != 0;
#endif
	}
}

#if defined(MATRIX_USE_MASM_KERNEL)
extern "C" void matrix_multiply_row_avx2(const double* bRow, double* resultRow, double aValue, std::size_t columns);
#endif

namespace matrix::detail
{
	bool Avx2Available()
	{
		return CpuSupportsAvx2();
	}

	Matrix MultiplyAvx2Unchecked(const Matrix& a, const Matrix& b)
	{
		const std::size_t rowsA = a.size();
		const std::size_t colsA = a.front().size();
		const std::size_t colsB = b.front().size();
		Matrix result(rowsA, std::vector<double>(colsB, 0.0));

		for (std::size_t i = 0; i < rowsA; ++i)
		{
			for (std::size_t k = 0; k < colsA; ++k)
			{
#if defined(MATRIX_USE_MASM_KERNEL)
				matrix_multiply_row_avx2(b[k].data(), result[i].data(), a[i][k], colsB);
#else
				const __m256d aValues = _mm256_set1_pd(a[i][k]);
				for (std::size_t j = 0; j < colsB; j += 4)
				{
					const __m256d bValues = _mm256_loadu_pd(&b[k][j]);
					const __m256d resultValues = _mm256_loadu_pd(&result[i][j]);
					_mm256_storeu_pd(&result[i][j], _mm256_add_pd(resultValues, _mm256_mul_pd(aValues, bValues)));
				}
#endif
			}
		}
		return result;
	}
}
