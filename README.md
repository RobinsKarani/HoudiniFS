# HoudiniFS

Ephemeral, self-destructing file storage service and CLI written in C (POSIX / Linux & Unix-like systems).

Files uploaded to HoudiniFS are assigned a Time-To-Live (TTL) or single-use burn-on-read flag. When a file expires or is retrieved in burn-on-read mode, the server overwrites the file bytes with zeros (`0x00`) and deletes it from disk.

---

## Requirements

- Linux, macOS, BSD, or WSL (POSIX-compliant OS)
- GCC or Clang
- POSIX Threads (`pthread`)
- GNU Make

---

## Build

```bash
make clean && make all
```

This generates:
- `build/houdinid`: Server daemon (and `build/server` symlink)
- `build/houdini`: Client CLI (and `build/client` symlink)

---

## Quick Start

### 1. Start the Server Daemon

```bash
./build/houdinid
# Or run on a custom port:
./build/houdinid 9000
```

### 2. Use the Client CLI

```bash
# Upload a file with 15 minutes TTL
./build/houdini upload notes.txt --ttl 15m

# Upload in burn-on-read mode (deleted after 1 download)
./build/houdini upload secret.env --ttl 1h --burn

# List active files and remaining countdowns
./build/houdini list

# Download an active file
./build/houdini download notes.txt -o ./retrieved.txt

# Reschedule expiration time
./build/houdini expire notes.txt --in 30s

# Manually burn/shred a file immediately
./build/houdini burn notes.txt

# Schedule a local file to self-destruct (detached background worker)
./build/houdini local-burn ./scratch.log --in 10m
```

---

## CLI Reference

```
usage: houdini <command> [args] [options]

commands:
  upload <file> [--ttl <dur>] [--burn]   Upload file with TTL
  download <file> [-o <dest>]            Download an active file
  list                                   List active files and TTLs
  expire <file> --in <dur>               Update expiration countdown
  burn <file>                            Delete a file immediately
  local-burn <file> --in <dur>           Schedule local file deletion
  ping                                   Check server connectivity

options:
  --ttl, -t <dur>   Time-to-live (e.g. 30s, 5m, 2h, 1d)
  --in, -i <dur>    Expiration delay (e.g. 10s, 1m, 3h)
  --burn, -b        Burn-on-read (delete after single download)
  --server, -s <ip> Server IP (default: 127.0.0.1)
  --port, -p <port> Server port (default: 9000)
```

---

## Testing

```bash
# Run integration tests
make test

# Run tests under Valgrind memory check
make memcheck
```

---

## License

MIT License
