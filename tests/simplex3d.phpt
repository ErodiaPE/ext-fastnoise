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
foreach([[[], 1], [$permutations, 0]] as [$p, $rate]){
	try{
		fastnoise_simplex3d($p, 0, 0, 0, 1, 1, 1, 16, 16, 16, $rate, 4, 4, 0, 0, 0);
	}catch(ValueError $e){
		echo $e->getMessage(), "\n";
	}
}
?>
--EXPECT--
17 17 129 1e983cc92e63da3e6458f8714c3a8aae
17 17 65 45de793eaf4bedb220dea19ee690c79e
fastnoise_simplex3d(): Argument #1 ($permutations) must contain 512 integers between 0 and 255
fastnoise_simplex3d(): Argument #11 ($xSamplingRate) must be positive and divide the size
