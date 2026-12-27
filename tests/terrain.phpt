--TEST--
Normal generator XZY section packing and input checks
--SKIPIF--
<?php if (!function_exists('fastnoise_normal_terrain')) die('skip fastnoise terrain not loaded'); ?>
--FILE--
<?php
$noise = array_fill(0, 16, array_fill(0, 16, array_fill(0, 17, -100.0)));
$min = array_fill(0, 256, 18.5);
$max = array_fill(0, 256, 32);
$noise[2][1][4] = 100.0;
$sections = fastnoise_normal_terrain($noise, $min, $max, 16, 32, 21, 0, 1, 2, 3);
foreach($sections as $y => [$bits, $words, $palette]){
	echo $y, ' ', $bits, ' ', strlen($words), ' ', implode(',', $palette), "\n";
	for($x = 0; $x < 16; ++$x){
		for($z = 0; $z < 16; ++$z){
			for($i = 0; $i < 16; ++$i){
				$bit = (($x << 8) | ($z << 4) | $i) * $bits;
				$state = $palette[(ord($words[$bit >> 3]) >> ($bit & 7)) & ((1 << $bits) - 1)];
				$h = $y * 16 + $i;
				$expected = match(true){
					$h === 0 => 1,
					$h <= 17, $h === 20 && $x === 2 && $z === 1 => 2,
					$h <= 21 => 3,
					default => 0
				};
				if($state !== $expected) throw new Exception("Mismatch at $x $h $z");
			}
		}
	}
}
foreach([[$noise, $min, $max, 16, 320], [[], $min, $max, 16, 32], [$noise, [], $max, 16, 32],
	[$noise, $min, [NAN] + $max, 16, 32], [$noise, $max, $min, 16, 32], [[[[]]], $min, $max, 16, 32]] as $args){
	try{
		fastnoise_normal_terrain(...[...$args, 21, 0, 1, 2, 3]);
		throw new Exception("Expected invalid data to be rejected");
	}catch(ValueError $e){
		echo "rejected\n";
	}
}
?>
--EXPECT--
0 1 512 2,1
1 2 1024 0,2,3
rejected
rejected
rejected
rejected
rejected
rejected
