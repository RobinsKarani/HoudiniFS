#!/usr/bin/env bash
set -e

PORT=9123
SERVER_BIN="./build/houdinid"
CLIENT_BIN="./build/houdini"
TMP_DIR="/tmp/houdini_test_$$"

RUN_CLIENT="$CLIENT_BIN"
if [ "$USE_VALGRIND" = "1" ] && command -v valgrind >/dev/null 2>&1; then
    RUN_CLIENT="valgrind --leak-check=full --error-exitcode=1 -q $CLIENT_BIN"
fi

mkdir -p "$TMP_DIR"
rm -f expiry.db temp.db
rm -rf files/
mkdir -p files/

# 1. Start Server on test port
$SERVER_BIN $PORT > "$TMP_DIR/server.log" 2>&1 &
SERVER_PID=$!

cleanup() {
    kill -TERM $SERVER_PID 2>/dev/null || true
    wait $SERVER_PID 2>/dev/null || true
    rm -rf "$TMP_DIR"
}
trap cleanup EXIT

sleep 0.5

# Test 1: Ping
printf "test 1: server ping ... "
$RUN_CLIENT ping --port $PORT >/dev/null
echo "ok"

# Test 2: Autonomous TTL Expiry
printf "test 2: autonomous ttl expiry ... "
echo "secret" > "$TMP_DIR/exp_file.txt"
$RUN_CLIENT upload "$TMP_DIR/exp_file.txt" --ttl 4s --port $PORT >/dev/null
$RUN_CLIENT list --port $PORT | grep "exp_file.txt" >/dev/null
sleep 5.0
if [ -f "files/exp_file.txt" ]; then
    echo "FAILED (file still on disk)"
    exit 1
fi
echo "ok"

# Test 3: Upload and Download Integrity
printf "test 3: upload and download integrity ... "
echo "credentials_data_$(date +%s%N)" > "$TMP_DIR/credentials.txt"
$RUN_CLIENT upload "$TMP_DIR/credentials.txt" --ttl 30s --port $PORT >/dev/null
$RUN_CLIENT download credentials.txt -o "$TMP_DIR/downloaded_creds.txt" --port $PORT >/dev/null
diff "$TMP_DIR/credentials.txt" "$TMP_DIR/downloaded_creds.txt" >/dev/null
echo "ok"

# Test 4: Burn-on-Read Mode
printf "test 4: burn-on-read mode ... "
echo "otp_token_948123" > "$TMP_DIR/otp.txt"
$RUN_CLIENT upload "$TMP_DIR/otp.txt" --ttl 5m --burn --port $PORT >/dev/null
$RUN_CLIENT download otp.txt -o "$TMP_DIR/otp_downloaded.txt" --port $PORT >/dev/null
diff "$TMP_DIR/otp.txt" "$TMP_DIR/otp_downloaded.txt" >/dev/null
sleep 0.2
if $CLIENT_BIN download otp.txt -o "$TMP_DIR/otp_2.txt" --port $PORT 2>/dev/null; then
    echo "FAILED (file not burned after download)"
    exit 1
fi
echo "ok"

# Test 5: Dynamic TTL Rescheduling
printf "test 5: dynamic ttl rescheduling ... "
echo "log_data" > "$TMP_DIR/reschedule.log"
$RUN_CLIENT upload "$TMP_DIR/reschedule.log" --ttl 1h --port $PORT >/dev/null
$RUN_CLIENT expire reschedule.log --in 3s --port $PORT >/dev/null
sleep 4.5
if [ -f "files/reschedule.log" ]; then
    echo "FAILED (file still on disk after reschedule)"
    exit 1
fi
echo "ok"

# Test 6: Instant Burn
printf "test 6: instant burn ... "
echo "leak_document" > "$TMP_DIR/leak.doc"
$RUN_CLIENT upload "$TMP_DIR/leak.doc" --ttl 1d --port $PORT >/dev/null
$RUN_CLIENT burn leak.doc --port $PORT >/dev/null
if [ -f "files/leak.doc" ]; then
    echo "FAILED (file not deleted by burn)"
    exit 1
fi
echo "ok"

# Test 7: Local Self-Destruct
printf "test 7: local self-destruct ... "
echo "local_data" > "$TMP_DIR/local_secret.txt"
$CLIENT_BIN local-burn "$TMP_DIR/local_secret.txt" --in 2s >/dev/null
sleep 3.5
if [ -f "$TMP_DIR/local_secret.txt" ]; then
    echo "FAILED (local file not shredded)"
    exit 1
fi
echo "ok"

echo "all tests passed successfully."
