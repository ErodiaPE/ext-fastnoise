// Optional companion for PHP binaries which already link fastnoise 0.1 statically.
// Do not load it alongside fastnoise 0.2 or newer.
extern "C" {
#include "php.h"
}
#include "php_fastnoise.h"
#include "terrain.h"

static const zend_function_entry functions[] = {
	PHP_FE(fastnoise_normal_terrain, arginfo_fastnoise_normal_terrain)
	PHP_FE_END
};

zend_module_entry fastnoise_terrain_module_entry = {
	STANDARD_MODULE_HEADER,
	"fastnoise_terrain",
	functions,
	nullptr, nullptr, nullptr, nullptr, nullptr,
	PHP_FASTNOISE_VERSION,
	STANDARD_MODULE_PROPERTIES
};

extern "C" {
ZEND_GET_MODULE(fastnoise_terrain)
}
