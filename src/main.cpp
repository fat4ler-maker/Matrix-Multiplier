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
		if (!(input >> rows >> columns) || rows == 0 || columns == 0 ||
			rows > matrix::kMaxDimension || columns > matrix::kMaxDimension)
		{
			throw std::invalid_argument("Invalid matrix header: dimensions must be between 1 and 100");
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
		const bool isScale = operation == "scale";
		if (argc != (isScale ? 5 : 4))
		{
			throw std::invalid_argument(isScale ? "scale operation requires exactly one scalar argument" :
				"This operation does not accept additional arguments");
		}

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
			std::size_t parsedCharacters = 0;
			const double scalar = std::stod(argv[4], &parsedCharacters);
			if (parsedCharacters != std::string(argv[4]).size())
			{
				throw std::invalid_argument("Scalar must be a single numeric value");
			}
			result = matrix::HighPerformanceMultiplier::MultiplyByScalar(a, scalar);
		}
		else if (operation == "transpose")
		{
			result = matrix::HighPerformanceMultiplier::Transpose(a);
		}
		else if (operation == "trace" || operation == "determinant")
		{
			input >> std::ws;
			if (input.peek() != std::char_traits<char>::eof())
			{
				throw std::invalid_argument("Unexpected data after the matrix");
			}
			const double scalarResult = operation == "trace"
				? matrix::HighPerformanceMultiplier::Trace(a)
				: matrix::HighPerformanceMultiplier::Determinant(a);
			std::cout << scalarResult << '\n';
			std::ofstream output(argv[3]);
			if (!output)
			{
				throw std::runtime_error("Cannot open output file");
			}
			output << scalarResult << '\n';
			if (!output)
			{
				throw std::runtime_error("Failed to write output file");
			}
			return 0;
		}
		else
		{
			throw std::invalid_argument("Unknown operation: " + operation);
		}

		input >> std::ws;
		if (input.peek() != std::char_traits<char>::eof())
		{
			throw std::invalid_argument("Unexpected data after the expected matrices");
		}

		WriteMatrix(result, std::cout);
		std::ofstream output(argv[3]);
		if (!output)
		{
			throw std::runtime_error("Cannot open output file");
		}
		WriteMatrix(result, output);
		if (!output)
		{
			throw std::runtime_error("Failed to write output file");
		}
		return 0;
	}
	catch (const std::exception& error)
	{
		std::cerr << "Error: " << error.what() << '\n';
		return 1;
	}
}
