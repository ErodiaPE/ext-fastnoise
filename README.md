# ext-fastnoise

Native 3D simplex noise for the PocketMine-MP world generator.

- `fastnoise_simplex3d()` replaces `Simplex::getFastNoise3D()`. The results are identical to the last bit, so existing worlds keep generating the same terrain.

PocketMine-MP (ErodiaPE fork) uses the extension when it is loaded and falls back to PHP otherwise. Both give the same results.

## Performance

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

## License

LGPL-3.0, like PocketMine-MP, which the algorithms come from.
