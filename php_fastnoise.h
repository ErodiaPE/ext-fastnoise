#ifndef PHP_FASTNOISE_H
#define PHP_FASTNOISE_H

extern "C" {
#include "php.h"
}

#define PHP_FASTNOISE_VERSION "0.1.0"

extern zend_module_entry fastnoise_module_entry;
#define phpext_fastnoise_ptr &fastnoise_module_entry

#endif
