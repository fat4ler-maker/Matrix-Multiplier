#include "matrix/matrix_multiplier.h"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
	matrix::Matrix ReadMatrix(std::istream& input)
	{
		std::size_t rows;
		std::size_t columns;
		if (!(input >> rows >> columns) || rows == 0 || columns == 0)
		{
			throw std::invalid_argument("Invalid matrix header: expected positive rows and columns");
		}

		matrix::Matrix result(rows, std::vector<double>(columns));
		for (std::size_t i = 0; i < rows; ++i)
		{
			for (std::size_t j = 0; j < columns; ++j)
				{
					if (!(input >> result[i][j]))
					{
						throw std::invalid_argument("Invalid or missing matrix element");
					}
				}
		}
		return result;
	}

	void WriteMatrix(const matrix::Matrix& value, std::ostream& output)
	{
		output << value.size() << ' ' << value.front().size() << '\n';
		for (const auto& row : value)
		{
			for (std::size_t j = 0; j < row.size(); ++j)
			{
				if (j != 0)
				{
					output << ' ';
				}
				output << row[j];
			}
			output << '\n';
		}
	}

	void PrintUsage()
	{
		std::cerr << "Usage: matrix_cli <add|subtract|scale|multiply|transpose|trace|determinant> "
				  << "<input.txt> <output.txt> [scalar]\n";
	}
}

int main(int argc, char* argv[])
{
	if (argc < 4)
	{
		PrintUsage();
		return 1;
	}

	try
	{
		const std::string operation = argv[1];
		std::ifstream input(argv[2]);
		if (!input)
		{
			throw std::runtime_error("Cannot open input file");
		}

		const matrix::Matrix a = ReadMatrix(input);
		matrix::Matrix result;

		if (operation == "add" || operation == "subtract" || operation == "multiply")
		{
			const matrix::Matrix b = ReadMatrix(input);
			if (operation == "add")
			{
				result = matrix::HighPerformanceMultiplier::Add(a, b);
			}
			else if (operation == "subtract")
			{
				result = matrix::HighPerformanceMultiplier::Subtract(a, b);
			}
			else
			{
				result = matrix::HighPerformanceMultiplier::Multiply(a, b);
			}
		}
		else if (operation == "scale")
		{
			if (argc != 5)
			{
				throw std::invalid_argument("scale operation requires a scalar argument");
			}
			result = matrix::HighPerformanceMultiplier::MultiplyByScalar(a, std::stod(argv[4]));
		}
		else if (operation == "transpose")
		{
			result = matrix::HighPerformanceMultiplier::Transpose(a);
		}
		else if (operation == "trace")
		{
			std::cout << matrix::HighPerformanceMultiplier::Trace(a) << '\n';
			result = matrix::Matrix(1, std::vector<double>(1, matrix::HighPerformanceMultiplier::Trace(a)));
		}
		else if (operation == "determinant")
		{
			const double determinant = matrix::HighPerformanceMultiplier::Determinant(a);
			std::cout << determinant << '\n';
			result = matrix::Matrix(1, std::vector<double>(1, determinant));
		}
		else
		{
			throw std::invalid_argument("Unknown operation: " + operation);
		}

		if (operation != "trace" && operation != "determinant")
		{
			WriteMatrix(result, std::cout);
		}

		std::ofstream output(argv[3]);
		if (!output)
		{
			throw std::runtime_error("Cannot open output file");
		}
		if (operation == "trace" || operation == "determinant")
		{
			WriteMatrix(result, output);
		}
		else
		{
			WriteMatrix(result, output);
		}
		return 0;
	}
	catch (const std::exception& error)
	{
		std::cerr << "Error: " << error.what() << '\n';
		return 1;
	}
}
