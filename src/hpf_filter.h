// hpf_filter.h

#pragma once

#include <vector>
#include <cstdlib>
#include <cstring>
#include <string>


#ifdef _MANAGED
#pragma managed(push, off)
#endif


struct Kernel
{
	int k;                  // size (odd)
	int r;                  // radius = k/2
	double scale;           // 1.0 for k = 3
	std::vector<int> w;     // k*k weights, row by row
};

inline Kernel buildKernel(int k)
{
	if (k < 3) k = 3;
	if (k % 2 == 0) k++;    // kernel size must be odd
	Kernel K;
	K.k = k;
	K.r = k / 2;
	K.w.assign(k * k, 0);
	if (k == 3)
	{
		int base[9] = { 0, -1, 0,
		               -1,  4, -1,
		                0, -1, 0 };
		for (int i = 0; i < 9; i++) K.w[i] = base[i];
		K.scale = 1.0;
	}
	else
	{
		for (int i = 0; i < k * k; i++) K.w[i] = -1;
		K.w[K.r * k + K.r] = k * k - 1;
		K.scale = 4.0 / (k * k - 1);
	}
	return K;
}


inline int toPixel(int sum, double scale)
{
	if (scale == 1.0) return 128 + sum;
	double v = sum * scale;
	return 128 + (int)(v < 0 ? v - 0.5 : v + 0.5);
}


inline void filterRow(const int* src, int width, const Kernel& K, int* out)
{
	const int k = K.k, r = K.r;
	const int* w = K.w.data();
	for (int x = 0; x < width; x++)
	{
		int sum = 0;
		if (x >= r && x < width - r)
		{
			// inside: no border checks needed
			for (int i = 0; i < k; i++)
			{
				const int* row = src + (i - r) * width + (x - r);
				const int* kw = w + i * k;
				for (int j = 0; j < k; j++) sum += kw[j] * row[j];
			}
		}
		else
		{
			// left/right border: clamp the column (border replication)
			for (int i = 0; i < k; i++)
			{
				const int* row = src + (i - r) * width;
				for (int j = 0; j < k; j++)
				{
					int xx = x - r + j;
					if (xx < 0) xx = 0;
					if (xx >= width) xx = width - 1;
					sum += w[i * k + j] * row[xx];
				}
			}
		}
		out[x] = toPixel(sum, K.scale);
	}
}


inline void filterRows(const int* first, int rows, int width, const Kernel& K, int* out)
{
	for (int y = 0; y < rows; y++)
		filterRow(first + (size_t)y * width, width, K, out + (size_t)y * width);
}


inline std::vector<int> makePadded(const int* rowsData, int rows, int width, int r,
                                   bool topIsBorder, bool bottomIsBorder)
{
	std::vector<int> buf((size_t)(rows + 2 * r) * width, 0);
	if (rows > 0)
		std::memcpy(buf.data() + (size_t)r * width, rowsData, sizeof(int) * (size_t)rows * width);
	if (rows > 0)
	{
		for (int i = 0; i < r; i++)
		{
			if (topIsBorder)
				std::memcpy(buf.data() + (size_t)i * width, rowsData, sizeof(int) * width);
			if (bottomIsBorder)
				std::memcpy(buf.data() + (size_t)(r + rows + i) * width,
				            rowsData + (size_t)(rows - 1) * width, sizeof(int) * width);
		}
	}
	return buf;
}


inline int intArg(int argc, char** argv, const char* name, int def)
{
	for (int i = 1; i + 1 < argc; i++)
		if (std::strcmp(argv[i], name) == 0) return std::atoi(argv[i + 1]);
	return def;
}


inline std::string pathArg(int argc, char** argv, const std::string& def)
{
	for (int i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-') { i++; continue; } // skip option and its value
		return argv[i];
	}
	return def;
}


static const char* const INPUT_DIR = "..//Data//Input//";


inline std::string resolveImage(const std::string& arg)
{
	if (arg.find('/') != std::string::npos || arg.find('\\') != std::string::npos) return arg;
	std::string name = arg;
	if (name.find('.') == std::string::npos) name += ".png";
	return INPUT_DIR + name;
}


inline std::string imageName(const std::string& path)
{
	size_t s = path.find_last_of("/\\");
	std::string n = (s == std::string::npos) ? path : path.substr(s + 1);
	size_t d = n.find_last_of('.');
	return d == std::string::npos ? n : n.substr(0, d);
}

inline bool isAll(const std::string& arg)
{
	return arg == "all" || arg == "ALL" || arg == "All";
}

#ifdef _MANAGED
#pragma managed(pop)
#endif
