# HoudiniFS: Architecture and Technical Specification

HoudiniFS is a lightweight, ephemeral file storage service and CLI written in C (C99 / POSIX). It enforces strict Time-To-Live (TTL) expiration on uploaded files, provides single-use burn-on-read capability, and performs zero-byte disk wiping upon file deletion.

---

## 1. Overview

```mermaid
flowchart LR
    A["Client (houdini)"] -->|TCP Stream: OpCode + Payload| B["Server Daemon (houdinid)"]
    B -->|Persist within TTL| C[("Disk (files/ + expiry.db)")]
    B -->|TTL Expired / Burn Triggered| D["Shred (0x00 overwrite + unlink)"]
```

### Components
1. **Client (`houdini`)**: CLI tool providing subcommands to upload with TTL, retrieve active files, inspect database status, modify TTL, and trigger manual shredding.
2. **Server Daemon (`houdinid`)**: Multi-threaded TCP service that manages active file storage, answers client requests, and persists expiration timestamps.
3. **Reaper**: Dedicated background thread inside the daemon that periodically scans the registry, zero-wipes expired files from disk, and updates the database.

---

## 2. Wire Protocol

All client-server communication occurs over standard TCP sockets (default port: `9000`).

### 2.1 OpCodes
| Value | Symbol | Description |
|---|---|---|
| `0x00` | `OP_PING` | Connectivity probe |
| `0x01` | `OP_UPLOAD` | Upload file payload with specified TTL and flags |
| `0x02` | `OP_DOWNLOAD` | Retrieve stored file content by name |
| `0x03` | `OP_LIST` | Retrieve all active files and remaining TTLs |
| `0x04` | `OP_DELETE` | Trigger immediate server-side shredding and deletion |
| `0x05` | `OP_UPDATE_TTL` | Modify remaining TTL for an active file |

### 2.2 Flags
- `0x00` (`FLAG_NONE`): Standard ephemeral file.
- `0x01` (`FLAG_BURN_ON_READ`): File is shredded immediately after the first successful download.

### 2.3 Frame Structure

#### Request Frame (272 bytes header + optional payload):
```
+---------------+---------------+---------------+--------------------+--------------------+-----------------------+
|  OpCode (1B)  |  Flags (1B)   | TTL Secs (4B) | Filename Len (2B)  | Filename (256B)    | File Size (8B)        |
+---------------+---------------+---------------+--------------------+--------------------+-----------------------+
| Payload Stream (Only for OP_UPLOAD: raw binary stream matching File Size)                                 |
+-----------------------------------------------------------------------------------------------------------+
```

#### Response Frame (13 bytes header + optional body):
```
+---------------+--------------------+----------------------------------------------------------------------+
|  Status (1B)  | Message Len (4B)   | Payload Size (8B)                                                    |
+---------------+--------------------+----------------------------------------------------------------------+
| Optional Message String (Message Len bytes) + Optional Payload Stream (Payload Size bytes)                 |
+-----------------------------------------------------------------------------------------------------------+
```

---

## 3. Server Concurrency & Storage Model

```mermaid
graph TD
    A["Listener (accept)"] -->|Spawn Detached Thread| B["Worker Thread"]
    B -->|Read/Write File| C["files/ Directory"]
    B -->|Synchronized Access| D[("In-Memory Registry (pthread_mutex_t)")]
    E["Reaper Thread (1s loop)"] -->|Synchronized Purge| D
    E -->|Shred & Unlink| C
    D -->|Atomic Write| F["expiry.db"]
```

### 3.1 Registry & Synchronization
- The server maintains an in-memory cache of active records (`filename`, `file_size`, `expiry`, `flags`).
- All access to the registry table is protected by a single `pthread_mutex_t`.
- Read operations (`OP_GET`, `OP_LIST`) execute entirely in memory under mutex without disk I/O.
- Mutation operations write to `temp.db` and atomically replace `expiry.db` using `rename()`.

### 3.2 Secure Shredding
When a file expires or is explicitly burned, the server:
1. Opens the target file in `r+b` mode.
2. Overwrites all byte offsets with `0x00` in 4KB chunks.
3. Invokes `fsync()` to flush dirty disk buffers.
4. Calls `ftruncate(0)` and `unlink()`.

### 3.3 Path Traversal Prevention
Filenames are strictly sanitized before any filesystem interaction:
- Rejects leading periods (`.` / `..`).
- Rejects path separators (`/`, `\`).
- Rejects control characters (`ASCII < 32`).

---

## 4. CLI Subcommands

```
usage: houdini <command> [args] [options]

commands:
  upload <file> [--ttl <dur>] [--burn]   Upload a file with TTL
  download <file> [-o <dest>]            Download an active file
  list                                   List active files and TTLs
  expire <file> --in <dur>               Update file expiration TTL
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
