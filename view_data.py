import h5py

import pandas as pd
import tables as tb
from collections import Counter

# with h5py.File("12302019itch.h5", "r") as f:
#     print(list(f.keys()))

def walk(name, obj):
    print(name, obj)

# with h5py.File("12302019itch.h5", "r") as f:
#     f.visititems(walk)

locate_to_symbol = {}
with tb.open_file("12302019itch.h5") as h5:
    rtbl = h5.root.R.table

    locate_to_symbol = {
        row["stock_locate"]: row["stock"].decode("ascii").strip()
        for row in rtbl.iterrows()
    }

df = pd.DataFrame()    
with tb.open_file("12302019itch.h5") as h5:
    tbl = h5.root.P.table
    df = pd.DataFrame.from_records(tbl.read(start=0, stop=1000))

df["symbol"] = df["stock_locate"].map(locate_to_symbol)

df.to_csv("data.csv", columns =["symbol", "shares", "price"], index=False)

# print(max(df["symbol"], key= lambda x : len(x)))
# print(min(df["symbol"], key= lambda x : len(x)))

symbols = set(df["symbol"])
first_letter = Counter(x[0] for x in symbols)
second_letter = Counter(x[1] for x in symbols if len(x) >= 2)
third_letter = Counter(x[2] for x in symbols if len(x) >= 3)
fourth_letter = Counter(x[3] for x in symbols if len(x) >= 4)

# print(len(symbols))
# print(len(first_letter),len(second_letter), len(third_letter), len(fourth_letter))

first_two = Counter(x[:2] for x in symbols)
# print(len(first_two))
# print(first_two)

first_three = Counter(x[:3] for x in symbols)
# print(len(first_three))
# print(first_three)

def hash(val):
    hash_string = ""
    for char in val:
        b = bin(ord(char))[2:]
        if (len(b) % 8 != 0): b = "0"*(8-(len(b)%8)) + b
        # print(char, b)
        
        hash_string = b + hash_string
    # print(hash_string)
    return (int(hash_string, 2))

# first_two_hash = Counter(hash(x[:2]) for x in symbols)
# print(len(first_two_hash))
# print(first_two_hash)
# print(max(first_two_hash.keys()))

# for i, symbol in enumerate(symbols):
#     # s = f"case {hash(symbol[:3])}: return {i};"
#     s = f"{{ {hash(symbol[:3])}, {i} }},"
#     print(s)
#     # print(f"{symbol} -> {hash(symbol[:3])}")

hashes = Counter(hash(symbol[:3])%4028 for symbol in symbols)
print(len(hashes))