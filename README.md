# MiniKV

A small key-value store in C++, inspired by Redis. You save a value under a name
and get it back by that name. I am building it step by step to learn how
databases work.

## Run it

```bash
g++ -std=c++17 minikv.cpp -o minikv
./minikv
```

On Windows PowerShell, run `.\minikv` instead.

## Test it

```bash
g++ -std=c++17 tests.cpp -o tests
./tests
```

## Files

| File | What is in it |
|---|---|
| `store.h` | Saves, finds, deletes and expires keys |
| `datafile.h` | Saves changes to disk and loads them at startup |
| `minikv.cpp` | Reads commands and prints answers |
| `tests.cpp` | Checks that storing and saving work |

## Size limit

The store keeps at most 1000 keys. To choose another limit, pass a number:

```bash
./minikv 3
```

## Commands

| Command | What it does |
|---|---|
| `SET Mom 98765` | Saves 98765 under the name Mom |
| `GET Mom` | Prints 98765, or `(nil)` if there is no such name |
| `DEL Mom` | Deletes Mom |
| `COUNT` | Prints how many names are saved |
| `EXPIRE otp 30` | Deletes otp after 30 seconds |
| `TTL otp` | Prints how many seconds otp has left |

## Why a hash map?

Finding a name in a plain array means checking entries one by one, O(n).
A hash map turns the name into a slot number and goes almost straight there,
O(1) on average.

## How expiry works

Each key stores its value and the time it expires. There is no background timer.
When a key is requested, the program compares its expiry time with the current
time and deletes it if it is too late. This is called lazy deletion.

The cost is that an expired key uses memory until someone asks for it or runs
`COUNT`. Running `SET` on a key again clears its expiry.

## How the size limit works

When the store is full, adding a new key removes the least recently used (LRU)
one. `SET` and `GET` count as using a key.

- A doubly linked list keeps the keys in order of use, most recent at the front.
- The hash map remembers where each key is in that list.

Together they find, move and remove a key in O(1) on average. A list alone would
need a search, and a hash map alone does not know the order.

## How saving works

Every change is added as one line to the end of `minikv.db`, like a diary. At
startup the program reads the file and repeats each step. This is called an
append-only log.

- Adding one line is much cheaper than writing the whole file on every change.
- If the program crashes while writing, only the unfinished last line is lost.
- At startup the log is rewritten with only the current keys, so it stays small.
- `GET` is not saved, so the order of use may differ slightly after a restart.

## Known limits

- A value cannot contain spaces yet.
- A power cut can lose the last few changes, because the operating system may not
  have written them to the disk yet.
- Starting with a smaller size limit permanently removes the keys that do not fit.
- Only one copy of the program should use `minikv.db` at a time.

## Plan

- [x] SET, GET, DEL, COUNT
- [x] Keys that expire
- [x] Tests
- [x] Size limit that removes the least recently used key
- [x] Saving to a file
- [ ] Access over a network
- [ ] Docker and speed results
