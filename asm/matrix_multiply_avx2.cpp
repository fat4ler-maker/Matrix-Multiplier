#include "matrix/matrix_multiplier.h"

#include <immintrin.h>
#if !defined(_MSC_VER)
#include <cpuid.h>
#endif
#include <vector>

namespace
{
	bool CpuSupportsAvx2()
	{
		int cpuInfo[4] = {};
#if defined(_MSC_VER)
		__cpuid(cpuInfo, 0);
		if (cpuInfo[0] < 7)
		{
			return false;
		}
		__cpuid(cpuInfo, 1);
		if ((cpuInfo[2] & (1 << 27)) == 0)
		{
			return false;
		}
		unsigned long long xcrFeatureMask = _xgetbv(0);
		if ((xcrFeatureMask & 0x6) != 0x6)
		{
			return false;
		}
		__cpuid(cpuInfo, 7);
		return (cpuInfo[1] & (1 << 5)) != 0;
#else
		unsigned int eax;
		unsigned int ebx;
		unsigned int ecx;
		unsigned int edx;
		if (!__get_cpuid(1, &eax, &ebx, &ecx, &edx))
		{
			return false;
		}
		if ((ecx & (1u << 27)) == 0)
		{
			return false;
		}
		if (!__get_cpuid(7, &eax, &ebx, &ecx, &edx))
		{
			return false;
		}
		if ((ebx & (1u << 5)) == 0)
		{
			return false;
		}
		unsigned long long xcrFeatureMask = _xgetbv(0);
		return (xcrFeatureMask & 0x6) == 0x6;
#endif
	}
}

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
				const __m256d aValues = _mm256_set1_pd(a[i][k]);
				for (std::size_t j = 0; j < colsB; j += 4)
				{
					const __m256d bValues = _mm256_loadu_pd(&b[k][j]);
					const __m256d resultValues = _mm256_loadu_pd(&result[i][j]);
					_mm256_storeu_pd(&result[i][j], _mm256_add_pd(resultValues, _mm256_mul_pd(aValues, bValues)));
				}
			}
		}
		return result;
	}
}
