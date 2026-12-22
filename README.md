# MiniKV

A small key-value store in C++, inspired by Redis. You save a value under a name
and get it back by that name. I am building it step by step to learn how
databases work.

## Run it

```bash
g++ minikv.cpp -o minikv
./minikv
```

On Windows PowerShell, run `.\minikv` instead.

## Commands

| Command | What it does |
|---|---|
| `SET Mom 98765` | Saves 98765 under the name Mom |
| `GET Mom` | Prints 98765, or `(nil)` if there is no such name |
| `DEL Mom` | Deletes Mom |
| `COUNT` | Prints how many names are saved |

## Why a hash map?

Finding a name in a plain array means checking entries one by one, O(n).
A hash map turns the name into a slot number and goes almost straight there,
O(1) on average.

## Known limits

- A value cannot contain spaces yet.
- Data is lost when the program closes.

## Plan

- [x] SET, GET, DEL, COUNT
- [ ] Keys that expire
- [ ] Tests
- [ ] Size limit that removes the least recently used key
- [ ] Saving to a file
- [ ] Access over a network
- [ ] Docker and speed results
