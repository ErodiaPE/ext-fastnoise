# ext-fastnoise

Native 3D simplex noise for the PocketMine-MP world generator.

- `fastnoise_simplex3d()` replaces `Simplex::getFastNoise3D()`. The results are identical to the last bit, so existing worlds keep generating the same terrain.

- Since 0.2.0, `fastnoise_normal_terrain()` packs the built-in Normal generator's base terrain from the sampled noise and 256 column bounds. It returns sections indexed by Y, each containing the bit width, packed XZY words and palette for `PalettedBlockArray::fromData()`. Custom elevations outside its range raise `ValueError` so the server can retry in PHP.

PocketMine-MP (ErodiaPE fork) uses the extension when it is loaded and falls back to PHP otherwise. Both give the same results.

## Performance (simplex only, 0.1.0)

| | PHP | fastnoise |
|---|---|---|
| Noise of one chunk | 0.80 ms | 0.09 ms |

Noise is only a part of world generation: generating a complete chunk takes 4.7 ms with or without this extension, within the measurement noise.

Median of 3 runs on Windows, PHP 8.5.14 without JIT.

## Build

Linux, with the `phpize` of the PHP version that runs the server (thread-safe build):

```
phpize && ./configure && make && make test && make install
```

Then add `extension=fastnoise` to `php.ini`. On Windows, put this folder in `ext/` of the PHP sources and configure with `--enable-fastnoise=shared`.

For a Linux PHP build that already links fastnoise 0.1 statically, build only the additional terrain function using matching ZTS headers. Load this module instead of a second full copy of fastnoise.

```
g++ -O3 -std=c++17 -fno-strict-aliasing -ffp-contract=off -fno-fast-math -fPIC -shared \
  $(php-config --includes) terrain-module.cpp -o fastnoise_terrain.so
php -d extension="$PWD/fastnoise_terrain.so" --ri fastnoise_terrain
```

## License

LGPL-3.0, like PocketMine-MP, which the algorithms come from.
