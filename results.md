# basic, no improvements

unordered_map time: 647448600 ns
ops: 10000000
ns/op: 64.7449
HftHashMap time: 503069300 ns
ops: 10000000
ns/op: 50.3069

# replace string with uint_64

unordered_map time: 382325700 ns
ops: 10000000
ns/op: 38.2326
HftHashMap time: 260434000 ns
ops: 10000000
ns/op: 26.0434

# replace uint_64 with u_int32
Interestingly worse, maybe due to more collisions

unordered_map time: 408610600 ns
ops: 10000000
ns/op: 40.8611
HftHashMap time: 294416800 ns
ops: 10000000
ns/op: 29.4417

# custom hash function with bijection

unordered_map time: 473256700 ns
ops: 10000000
ns/op: 47.3257
HftHashMap time: 345018000 ns
ops: 10000000
ns/op: 34.5018

# custom has with mod 4028
unordered_map time: 529966700 ns
ops: 10000000
ns/op: 52.9967
HftHashMap time: 278107400 ns
ops: 10000000
ns/op: 27.8107

# removing need for actual probing
unordered_map time: 459605800 ns
ops: 10000000
ns/op: 45.9606
HftHashMap time: 251725400 ns
ops: 10000000
ns/op: 25.1725

# with compiler optimzations
unordered_map time: 66704000 ns
ops: 10000000
ns/op: 6.6704
HftHashMap time: 13903400 ns
ops: 10000000
ns/op: 1.39034

# Results
starting: 64.7449 vs 50.3069
speedup: 1.286x

best speed (excluding compiler): 25.1725
speedup: 2.57x

speed up with optimizations: 4.798x

overall speed up: 46x