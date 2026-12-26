--TEST--
fastnoise_simplex3d() returns the same doubles on every platform
--EXTENSIONS--
fastnoise
--FILE--
<?php
$permutations = [];
for($i = 0; $i < 512; ++$i){
	$permutations[] = (($i & 255) * 167 + 13) & 255;
}
// The hashes were checked against the PHP implementation of PocketMine-MP
foreach([
	[1.5, 2.25, 3.125, 4, 0.25, 0.03125, 16, 128, 16, 4, 8, 4, 0, 0, 0],
	[200.1, 13.7, 99.9, 3, 0.5, 0.0123, 16, 64, 16, 8, 4, 8, -4096, 64, 123456],
] as $args){
	$noise = fastnoise_simplex3d($permutations, ...$args);
	$flat = [];
	array_walk_recursive($noise, function($v) use (&$flat) : void{ $flat[] = (float) $v; });
	echo count($noise), " ", count($noise[0]), " ", count($noise[0][0]), " ", md5(pack("e*", ...$flat)), "\n";
}
$edge = fastnoise_simplex3d($permutations, 1.5, 2.25, 3.125, 4, 0.25, 0.03125, 16, 128, 16, 4, 8, 4, 0, 0, 0);
var_dump($edge[16][0][1] === 0, is_float($edge[0][0][0]));
$zero = fastnoise_simplex3d($permutations, 0, 0, 0, 1, 0.5, 1, 0, 0, 0, 1, 1, 1, 0, 0, 0);
var_dump(count($zero), count($zero[0]), count($zero[0][0]), is_float($zero[0][0][0]));
try{
	fastnoise_simplex3d($permutations, 0, 0, 0, 2, -1.0, 1, 4, 4, 4, 4, 4, 4, 0, 0, 0);
}catch(DivisionByZeroError $e){
	echo get_class($e), ": ", $e->getMessage(), "\n";
}
$badPerm = $permutations;
$badPerm[0] = 256;
foreach([
	[[], 1, 1, 16],
	[$badPerm, 1, 1, 16],
	[$permutations, 0, 1, 16],
	[$permutations, 3, 1, 16],
	[$permutations, 4, 0, 16],
	[$permutations, 4, 65, 16],
	[$permutations, 1, 1, -1],
	[$permutations, 1, 1, 512],
] as [$p, $rate, $octaves, $size]){
	try{
		fastnoise_simplex3d($p, 0, 0, 0, $octaves, 1, 1, $size, $size, $size, $rate, $rate, $rate, 0, 0, 0);
	}catch(ValueError $e){
		echo $e->getMessage(), "\n";
	}
}
?>
--EXPECT--
17 17 129 1e983cc92e63da3e6458f8714c3a8aae
17 17 65 45de793eaf4bedb220dea19ee690c79e
bool(true)
bool(true)
int(1)
int(1)
int(1)
bool(true)
DivisionByZeroError: Division by zero
fastnoise_simplex3d(): Argument #1 ($permutations) must contain 512 integers between 0 and 255
fastnoise_simplex3d(): Argument #1 ($permutations) must contain 512 integers between 0 and 255
fastnoise_simplex3d(): Argument #11 ($xSamplingRate) must be positive and divide the size
fastnoise_simplex3d(): Argument #11 ($xSamplingRate) must be positive and divide the size
fastnoise_simplex3d(): Argument #5 ($octaves) must be between 1 and 64
fastnoise_simplex3d(): Argument #5 ($octaves) must be between 1 and 64
fastnoise_simplex3d(): Argument #8 ($xSize) must be between 0 and 1024
Noise sample grid is too large
