// Native port of PocketMine-MP's Simplex::getFastNoise3D().
// Do not reorder the floating point operations or enable fast math or FMA contraction: existing worlds rely on
// bit-identical noise to avoid cliffs at chunk borders.
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef _MSC_VER
#pragma fp_contract(off)
#endif

#include <array>
#include <cstdint>
#include <new>
#include <stdexcept>
#include <vector>

extern "C" {
#include "php.h"
#include "ext/standard/info.h"
#include "zend_exceptions.h"
}
#include "php_fastnoise.h"

namespace {

constexpr double GRAD3[12][3] = {
	{1, 1, 0}, {-1, 1, 0}, {1, -1, 0}, {-1, -1, 0},
	{1, 0, 1}, {-1, 0, 1}, {1, 0, -1}, {-1, 0, -1},
	{0, 1, 1}, {0, -1, 1}, {0, 1, -1}, {0, -1, -1}
};
constexpr double F3 = 1.0 / 3.0;
constexpr double G3 = 1.0 / 6.0;

struct Simplex {
	std::array<uint8_t, 512> perm;
	double offsetX, offsetY, offsetZ;
	zend_long octaves;
	double persistence, expansion;

	double corner(double x, double y, double z, int hash) const {
		const double t = 0.6 - x * x - y * y - z * z;
		if (!(t > 0)) {
			return 0.0;
		}
		const double *g = GRAD3[hash % 12];
		return t * t * t * t * (g[0] * x + g[1] * y + g[2] * z);
	}

	double noise(double x, double y, double z) const {
		x += offsetX;
		y += offsetY;
		z += offsetZ;

		const double s = (x + y + z) * F3;
		const zend_long i = zend_dval_to_lval(x + s);
		const zend_long j = zend_dval_to_lval(y + s);
		const zend_long k = zend_dval_to_lval(z + s);
		const double t = (static_cast<double>(i) + static_cast<double>(j) + static_cast<double>(k)) * G3;
		const double x0 = x - (static_cast<double>(i) - t);
		const double y0 = y - (static_cast<double>(j) - t);
		const double z0 = z - (static_cast<double>(k) - t);

		int i1, j1, k1, i2, j2, k2;
		if (x0 >= y0) {
			if (y0 >= z0) {
				i1 = 1; j1 = 0; k1 = 0; i2 = 1; j2 = 1; k2 = 0;
			} else if (x0 >= z0) {
				i1 = 1; j1 = 0; k1 = 0; i2 = 1; j2 = 0; k2 = 1;
			} else {
				i1 = 0; j1 = 0; k1 = 1; i2 = 1; j2 = 0; k2 = 1;
			}
		} else {
			if (y0 < z0) {
				i1 = 0; j1 = 0; k1 = 1; i2 = 0; j2 = 1; k2 = 1;
			} else if (x0 < z0) {
				i1 = 0; j1 = 1; k1 = 0; i2 = 0; j2 = 1; k2 = 1;
			} else {
				i1 = 0; j1 = 1; k1 = 0; i2 = 1; j2 = 1; k2 = 0;
			}
		}

		const int ii = static_cast<int>(i & 255);
		const int jj = static_cast<int>(j & 255);
		const int kk = static_cast<int>(k & 255);

		double n = 0.0;
		n += corner(x0, y0, z0, perm[ii + perm[jj + perm[kk]]]);
		n += corner(x0 - i1 + G3, y0 - j1 + G3, z0 - k1 + G3, perm[ii + i1 + perm[jj + j1 + perm[kk + k1]]]);
		n += corner(x0 - i2 + 2.0 * G3, y0 - j2 + 2.0 * G3, z0 - k2 + 2.0 * G3, perm[ii + i2 + perm[jj + j2 + perm[kk + k2]]]);
		n += corner(x0 - 1.0 + 3.0 * G3, y0 - 1.0 + 3.0 * G3, z0 - 1.0 + 3.0 * G3, perm[ii + 1 + perm[jj + 1 + perm[kk + 1]]]);
		return 32.0 * n;
	}

	// Noise::noise3D() with $normalized = true
	double sample(double x, double y, double z) const {
		double result = 0, amp = 1, freq = 1, max = 0;
		x *= expansion;
		y *= expansion;
		z *= expansion;
		for (zend_long i = 0; i < octaves; ++i) {
			result += noise(x * freq, y * freq, z * freq) * amp;
			max += amp;
			freq *= 2;
			amp *= persistence;
		}
		if (max == 0.0) {
			throw std::domain_error("Division by zero");
		}
		return result / max;
	}
};

} // namespace

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_fastnoise_simplex3d, 0, 16, IS_ARRAY, 0)
	ZEND_ARG_TYPE_INFO(0, permutations, IS_ARRAY, 0)
	ZEND_ARG_TYPE_INFO(0, offsetX, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, offsetY, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, offsetZ, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, octaves, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, persistence, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, expansion, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, xSize, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, ySize, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, zSize, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, xSamplingRate, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, ySamplingRate, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, zSamplingRate, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, x, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, y, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, z, IS_LONG, 0)
ZEND_END_ARG_INFO()

PHP_FUNCTION(fastnoise_simplex3d) {
	HashTable *permutations;
	Simplex simplex;
	zend_long size[3], rate[3], x, y, z;
	ZEND_PARSE_PARAMETERS_START(16, 16)
		Z_PARAM_ARRAY_HT(permutations)
		Z_PARAM_DOUBLE(simplex.offsetX)
		Z_PARAM_DOUBLE(simplex.offsetY)
		Z_PARAM_DOUBLE(simplex.offsetZ)
		Z_PARAM_LONG(simplex.octaves)
		Z_PARAM_DOUBLE(simplex.persistence)
		Z_PARAM_DOUBLE(simplex.expansion)
		Z_PARAM_LONG(size[0])
		Z_PARAM_LONG(size[1])
		Z_PARAM_LONG(size[2])
		Z_PARAM_LONG(rate[0])
		Z_PARAM_LONG(rate[1])
		Z_PARAM_LONG(rate[2])
		Z_PARAM_LONG(x)
		Z_PARAM_LONG(y)
		Z_PARAM_LONG(z)
	ZEND_PARSE_PARAMETERS_END();

	for (int i = 0; i < 512; ++i) {
		zval *value = zend_hash_index_find_deref(permutations, i);
		if (value == nullptr || Z_TYPE_P(value) != IS_LONG || Z_LVAL_P(value) < 0 || Z_LVAL_P(value) > 255) {
			zend_argument_value_error(1, "must contain 512 integers between 0 and 255");
			RETURN_THROWS();
		}
		simplex.perm[i] = static_cast<uint8_t>(Z_LVAL_P(value));
	}
	if (simplex.octaves < 1 || simplex.octaves > 64) {
		zend_argument_value_error(5, "must be between 1 and 64");
		RETURN_THROWS();
	}
	for (int axis = 0; axis < 3; ++axis) {
		if (size[axis] < 0 || size[axis] > 1024) {
			zend_argument_value_error(8 + axis, "must be between 0 and 1024");
			RETURN_THROWS();
		}
		if (rate[axis] < 1 || size[axis] % rate[axis] != 0) {
			zend_argument_value_error(11 + axis, "must be positive and divide the size");
			RETURN_THROWS();
		}
	}

	const zend_long xSize = size[0], ySize = size[1], zSize = size[2];
	const zend_long xRate = rate[0], yRate = rate[1], zRate = rate[2];
	const zend_long xCorners = xSize / xRate + 1, yCorners = ySize / yRate + 1, zCorners = zSize / zRate + 1;
	const uint64_t totalCorners = static_cast<uint64_t>(xCorners) * static_cast<uint64_t>(yCorners) * static_cast<uint64_t>(zCorners);
	if (totalCorners > 16777216ULL) {
		zend_value_error("Noise sample grid is too large");
		RETURN_THROWS();
	}
	std::vector<double> samples;
	try {
		samples.resize(static_cast<size_t>(totalCorners));
		const auto at = [&](zend_long cx, zend_long cz, zend_long cy) -> double & {
			return samples[static_cast<size_t>((cx * zCorners + cz) * yCorners + cy)];
		};
		for (zend_long cx = 0; cx < xCorners; ++cx) {
			for (zend_long cz = 0; cz < zCorners; ++cz) {
				for (zend_long cy = 0; cy < yCorners; ++cy) {
					at(cx, cz, cy) = simplex.sample(
						static_cast<double>(x) + static_cast<double>(cx * xRate),
						static_cast<double>(y) + static_cast<double>(cy * yRate),
						static_cast<double>(z) + static_cast<double>(cz * zRate)
					);
				}
			}
		}
	} catch (const std::domain_error &e) {
		zend_throw_exception(zend_ce_division_by_zero_error, e.what(), 0);
		RETURN_THROWS();
	} catch (const std::bad_alloc &) {
		zend_throw_error(nullptr, "Out of memory");
		RETURN_THROWS();
	}
	const auto at = [&](zend_long cx, zend_long cz, zend_long cy) -> double {
		return samples[static_cast<size_t>((cx * zCorners + cz) * yCorners + cy)];
	};

	const double xStep = 1.0 / static_cast<double>(xRate);
	const double yStep = 1.0 / static_cast<double>(yRate);
	const double zStep = 1.0 / static_cast<double>(zRate);

	array_init_size(return_value, static_cast<uint32_t>(xSize + 1));
	for (zend_long xx = 0; xx <= xSize; ++xx) {
		zval plane;
		array_init_size(&plane, static_cast<uint32_t>(zSize + 1));
		const zend_long cx = xx / xRate, xIn = xx % xRate;
		const double dx2 = static_cast<double>(xIn) * xStep, dx1 = 1 - dx2;
		for (zend_long zz = 0; zz <= zSize; ++zz) {
			zval column;
			array_init_size(&column, static_cast<uint32_t>(ySize + 1));
			zend_hash_real_init_packed(Z_ARRVAL(column));
			const zend_long cz = zz / zRate, zIn = zz % zRate;
			const double dz2 = static_cast<double>(zIn) * zStep, dz1 = 1 - dz2;
			const bool sampledColumn = xIn == 0 && zIn == 0;
			const bool lerpedColumn = xx < xSize && zz < zSize;
			zend_long lerpedCell = -1;
			double z0 = 0, z1 = 0;
			ZEND_HASH_FILL_PACKED(Z_ARRVAL(column)) {
				for (zend_long yy = 0; yy <= ySize; ++yy) {
					const zend_long cy = yy / yRate, yIn = yy % yRate;
					if (sampledColumn && yIn == 0) {
						ZEND_HASH_FILL_SET_DOUBLE(at(cx, cz, cy));
					} else if (lerpedColumn && yy < ySize) {
						if (cy != lerpedCell) {
							lerpedCell = cy;
							const double x00 = (at(cx, cz, cy) * dx1) + (at(cx + 1, cz, cy) * dx2);
							const double x01 = (at(cx, cz, cy + 1) * dx1) + (at(cx + 1, cz, cy + 1) * dx2);
							const double x10 = (at(cx, cz + 1, cy) * dx1) + (at(cx + 1, cz + 1, cy) * dx2);
							const double x11 = (at(cx, cz + 1, cy + 1) * dx1) + (at(cx + 1, cz + 1, cy + 1) * dx2);
							z0 = x00 * dz1 + x10 * dz2;
							z1 = x01 * dz1 + x11 * dz2;
						}
						const double dy2 = static_cast<double>(yIn) * yStep, dy1 = 1 - dy2;
						ZEND_HASH_FILL_SET_DOUBLE(dy1 * z0 + dy2 * z1);
					} else {
						// The PHP version leaves the outer edges that are not sampled at integer 0.
						ZEND_HASH_FILL_SET_LONG(0);
					}
					ZEND_HASH_FILL_NEXT();
				}
			} ZEND_HASH_FILL_END();
			add_next_index_zval(&plane, &column);
		}
		add_next_index_zval(return_value, &plane);
	}
}

#include "terrain.h"

static const zend_function_entry fastnoise_functions[] = {
	PHP_FE(fastnoise_simplex3d, arginfo_fastnoise_simplex3d)
	PHP_FE(fastnoise_normal_terrain, arginfo_fastnoise_normal_terrain)
	PHP_FE_END
};

PHP_MINFO_FUNCTION(fastnoise) {
	php_info_print_table_start();
	php_info_print_table_row(2, "fastnoise support", "enabled");
	php_info_print_table_row(2, "Version", PHP_FASTNOISE_VERSION);
	php_info_print_table_end();
}

zend_module_entry fastnoise_module_entry = {
	STANDARD_MODULE_HEADER,
	"fastnoise",
	fastnoise_functions,
	nullptr, nullptr, nullptr, nullptr,
	PHP_MINFO(fastnoise),
	PHP_FASTNOISE_VERSION,
	STANDARD_MODULE_PROPERTIES
};

#ifdef COMPILE_DL_FASTNOISE
extern "C" {
ZEND_GET_MODULE(fastnoise)
}
#endif
