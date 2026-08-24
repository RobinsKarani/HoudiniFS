#!/usr/bin/env bash
set -e

PORT=9000
SERVER_BIN="./build/houdinid"
CLIENT_BIN="./build/houdini"

# Cleanup any running instances
pkill -f "$SERVER_BIN" 2>/dev/null || true
sleep 0.2

echo "=== 1. Starting HoudiniFS Server Daemon ==="
$SERVER_BIN $PORT > /tmp/houdini_demo_server.log 2>&1 &
SERVER_PID=$!
sleep 0.5
echo "Server running in background (PID: $SERVER_PID)"
echo ""

echo "=== 2. Creating Test File 'classified_notes.txt' ==="
echo "Project Alpha Access Key: 9841-XYZ-SECRET" > classified_notes.txt
cat classified_notes.txt
echo ""

echo "=== 3. Uploading with 4 Seconds TTL ==="
$CLIENT_BIN upload classified_notes.txt --ttl 4s
echo ""

echo "=== 4. Checking Active Files Table (Immediate) ==="
$CLIENT_BIN list
echo ""

echo "=== 5. Waiting 4.5 Seconds for Autonomous Expiration ==="
for i in 1 2 3 4; do
    printf "  ... t + %ds\n" "$i"
    sleep 1
done
sleep 0.5
echo ""

echo "=== 6. Checking Active Files Table (After 4.5s) ==="
$CLIENT_BIN list
echo ""

echo "=== 7. Attempting to Download Expired File ==="
if ! $CLIENT_BIN download classified_notes.txt -o /tmp/downloaded_notes.txt; then
    echo "Confirmed: Download rejected because the file has expired and vanished."
fi
echo ""

echo "=== 8. Server Background Log ==="
cat /tmp/houdini_demo_server.log
echo ""

# Cleanup
kill -TERM $SERVER_PID 2>/dev/null || true
rm -f classified_notes.txt /tmp/downloaded_notes.txt /tmp/houdini_demo_server.log
echo "=== Demo Completed Successfully ==="
