// hpf_filter.h
// The High Pass Filter itself. Plain C++, shared by the Sequential, OpenMP
// and MPI versions, so all three give exactly the same output.
// The three versions only differ in HOW the rows are split between workers.
#pragma once

#include <vector>
#include <cstdlib>
#include <cstring>
#include <string>

// Compile the filter as native (fast) code even when the project uses /clr.
#ifdef _MANAGED
#pragma managed(push, off)
#endif

// ---------------------------------------------------------------------------
// Kernel
//   k = 3 : the project kernel     0 -1  0
//                                 -1  4 -1
//                                  0 -1  0
//   k = 5, 7, 9 ... (bonus): every weight is -1, the centre is k*k-1
//   (weights still sum to 0). The result is multiplied by 4/(k*k-1) so a
//   bigger kernel does not make the image much brighter/darker than k = 3.
// ---------------------------------------------------------------------------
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

// Turn the filter response into a pixel value.
// 128 = "no change" (flat area) -> mid gray. Edges become light or dark.
// createImage() later clamps the value to 0..255.
inline int toPixel(int sum, double scale)
{
	if (scale == 1.0) return 128 + sum;
	double v = sum * scale;
	return 128 + (int)(v < 0 ? v - 0.5 : v + 0.5);
}

// ---------------------------------------------------------------------------
// Filter ONE output row.
//   src  : pointer to the input row that is at the SAME position as the
//          output row. The r rows above and below it must exist in memory
//          (real rows or halo/replicated rows).
//   out  : the output row (width pixels).
// Left/right border: border replication (nearest pixel in the row).
// Row y only READS rows y-r..y+r and only WRITES its own row, so different
// rows can be computed at the same time by different threads / processes.
// ---------------------------------------------------------------------------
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

// Filter `rows` consecutive rows, one after the other (Sequential and MPI).
// first = the first real row inside a padded buffer (see makePadded).
inline void filterRows(const int* first, int rows, int width, const Kernel& K, int* out)
{
	for (int y = 0; y < rows; y++)
		filterRow(first + (size_t)y * width, width, K, out + (size_t)y * width);
}

// Copy `rows` image rows into a buffer that has r extra rows above and below.
// If topIsBorder / bottomIsBorder, the extra rows are filled by repeating the
// first / last image row (border replication for the top and bottom).
// Returns the buffer; buffer + r*width is the first real row.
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

// Read an int command-line option such as  -k 5  or  -t 8
inline int intArg(int argc, char** argv, const char* name, int def)
{
	for (int i = 1; i + 1 < argc; i++)
		if (std::strcmp(argv[i], name) == 0) return std::atoi(argv[i + 1]);
	return def;
}

// Read the image path: the first argument that is not an option.
inline std::string pathArg(int argc, char** argv, const std::string& def)
{
	for (int i = 1; i < argc; i++)
	{
		if (argv[i][0] == '-') { i++; continue; } // skip option and its value
		return argv[i];
	}
	return def;
}

// Folder that holds the dataset images (the program runs from the project folder).
static const char* const INPUT_DIR = "..//Data//Input//";

// Turn the image argument into a path:
//   camera            -> ..//Data//Input//camera.png
//   camera.png        -> ..//Data//Input//camera.png
//   C:\pics\x.png   -> unchanged (it already has a folder)
// ("all" is handled by the caller: it runs every image in Data/Input.)
inline std::string resolveImage(const std::string& arg)
{
	if (arg.find('/') != std::string::npos || arg.find('\\') != std::string::npos) return arg;
	std::string name = arg;
	if (name.find('.') == std::string::npos) name += ".png";
	return INPUT_DIR + name;
}

// "..//Data//Input//camera.png" -> "camera"  (used to name the output file)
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
