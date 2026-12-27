#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
// PocketMine indexes cells as XZY. Preserve first-seen palette order, including unused air
// and the uniform stone layer below the first noisy section.
namespace {
struct Section {
	zend_long palette[4]{};
	unsigned count = 0;
	uint8_t offsets[1024]{}; // two bits per cell during construction
	void put(int index, zend_long state, zend_long air) {
		if (count == 0) palette[count++] = air;
		unsigned i = 0;
		while (i < count && palette[i] != state) ++i;
		// The only possible IDs are air, bedrock, water and stone.
		if (i == count) palette[count++] = state;
		const unsigned shift = (index & 3) * 2;
		uint8_t &byte = offsets[index >> 2];
		byte = static_cast<uint8_t>((byte & ~(3u << shift)) | (i << shift));
	}
	void emit(zval *out, int section) const {
		if (!count) return;
		const unsigned bits = count == 1 ? 0 : (count == 2 ? 1 : 2);
		uint8_t compact[512]{};
		if (bits == 1) {
			for (unsigned i = 0; i < 4096; ++i) {
				compact[i >> 3] |= static_cast<uint8_t>(((offsets[i >> 2] >> ((i & 3) * 2)) & 1) << (i & 7));
			}
		}
		const uint8_t *words = bits == 1 ? compact : offsets;
		zval desc, ids;
		array_init_size(&desc, 3);
		add_next_index_long(&desc, bits);
		add_next_index_stringl(&desc, reinterpret_cast<const char *>(words), 512 * bits);
		array_init_size(&ids, count);
		for (unsigned i = 0; i < count; ++i) add_next_index_long(&ids, palette[i]);
		add_next_index_zval(&desc, &ids);
		add_index_zval(out, section, &desc);
	}
};

HashTable *terrainChild(HashTable *table, unsigned i) {
	auto *v = zend_hash_index_find_deref(table, i);
	return v && Z_TYPE_P(v) == IS_ARRAY ? Z_ARRVAL_P(v) : nullptr;
}
bool terrainNumber(HashTable *table, unsigned i, double &out) {
	auto *v = zend_hash_index_find_deref(table, i);
	if (!v) return false;
	if (Z_TYPE_P(v) == IS_DOUBLE) out = Z_DVAL_P(v);
	else if (Z_TYPE_P(v) == IS_LONG) out = static_cast<double>(Z_LVAL_P(v));
	else return false;
	return std::isfinite(out);
}
}
ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_fastnoise_normal_terrain, 0, 10, IS_ARRAY, 0)
	ZEND_ARG_TYPE_INFO(0, noise, IS_ARRAY, 0)
	ZEND_ARG_TYPE_INFO(0, minima, IS_ARRAY, 0)
	ZEND_ARG_TYPE_INFO(0, maxima, IS_ARRAY, 0)
	ZEND_ARG_TYPE_INFO(0, lower, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, upper, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, waterY, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, air, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, bedrock, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, stone, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, water, IS_LONG, 0)
ZEND_END_ARG_INFO()
PHP_FUNCTION(fastnoise_normal_terrain) {
	HashTable *noise, *minima, *maxima;
	zend_long lower, upper, waterY, air, bedrock, stone, water;
	ZEND_PARSE_PARAMETERS_START(10, 10)
		Z_PARAM_ARRAY_HT(noise)
		Z_PARAM_ARRAY_HT(minima)
		Z_PARAM_ARRAY_HT(maxima)
		Z_PARAM_LONG(lower)
		Z_PARAM_LONG(upper)
		Z_PARAM_LONG(waterY)
		Z_PARAM_LONG(air)
		Z_PARAM_LONG(bedrock)
		Z_PARAM_LONG(stone)
		Z_PARAM_LONG(water)
	ZEND_PARSE_PARAMETERS_END();
	if (lower < 0 || lower > upper || upper > 319 || waterY < 0 || waterY > 319) {
		zend_value_error("Unsupported generator height");
		RETURN_THROWS();
	}
	Section sections[20]{};
	const int first = static_cast<int>(lower / 16);
	for (int i = 0; i < first; ++i) {
		sections[i].palette[0] = stone;
		sections[i].count = 1;
	}
	for (int x = 0; x < 16; ++x) {
		auto *plane = terrainChild(noise, x);
		for (int z = 0; z < 16; ++z) {
			const int c = x * 16 + z;
			auto *column = plane ? terrainChild(plane, z) : nullptr;
			double lo, hi;
			if (!column || !terrainNumber(minima, c, lo) || !terrainNumber(maxima, c, hi)
				|| lo < lower || hi > upper || lo >= hi) {
				zend_value_error("Unsupported column");
				RETURN_THROWS();
			}
			auto put = [&](int y, zend_long state) {
				sections[y >> 4].put((c << 4) + (y & 15), state, air);
			};
			put(0, bedrock);
			for (int y = first * 16; y < lo; ++y) put(y, stone);
			const double half = (hi - lo) / 2.0;
			const double top = (std::max)(hi, static_cast<double>(waterY));
			for (int y = static_cast<int>(std::floor(lo)); y <= top; ++y) {
				double n = -1;
				if (y <= upper) {
					if (!terrainNumber(column, static_cast<unsigned>(y - lower), n)) {
						zend_value_error("Missing sample");
						RETURN_THROWS();
					}
					n -= 1.0 / half * (y - half - lo);
				}
				if (n > 0) put(y, stone);
				else if (y <= waterY) put(y, water);
			}
		}
	}
	array_init_size(return_value, 20);
	for (int i = 0; i < 20; ++i) sections[i].emit(return_value, i);
}
