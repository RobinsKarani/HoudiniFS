# HoudiniFS

A file server where uploaded files delete themselves after a set time.

Upload a file with a TTL. When the timer runs out, the server overwrites the file with zeros and removes it from disk.

---

## Requirements

- Linux, macOS, BSD, or WSL
- GCC or Clang
- GNU Make

---

## Build

```bash
make
```

Produces `build/houdinid` (server) and `build/houdini` (client).

---

## Usage

Start the server:
```bash
./build/houdinid
```

Upload a file with a 10-minute expiry:
```bash
./build/houdini upload secret.txt --ttl 10m
```

Download it before it expires:
```bash
./build/houdini download secret.txt -o ./out.txt
```

See all active files and their remaining time:
```bash
./build/houdini list
```

Delete a file immediately:
```bash
./build/houdini burn secret.txt
```

Schedule a local file to delete itself (no server needed):
```bash
./build/houdini local-burn ./notes.txt --in 5m
```

---

## CLI Reference

```
upload <file> [--ttl <dur>] [--burn]   upload with TTL; --burn deletes after first download
download <file> [-o <dest>]            download an active file
list                                   list active files and remaining TTL
expire <file> --in <dur>               change when a file expires
burn <file>                            delete a file immediately
local-burn <file> --in <dur>           delete a local file after a delay
ping                                   check if the server is running

--ttl / --in accept: 30s, 5m, 2h, 1d
--server <ip>   (default: 127.0.0.1)
--port <port>   (default: 9000)
```

---

## Tests

```bash
make test       # run integration tests
make memcheck   # run tests under Valgrind
```
