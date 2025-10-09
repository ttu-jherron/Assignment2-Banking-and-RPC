#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

# Kill any previous servers
pkill -f bank1_server 2>/dev/null || true
pkill -f bank2_server 2>/dev/null || true
pkill -f vb_server    2>/dev/null || true
sleep 0.2

# Ensure DBs exist and schema is applied by starting banks
./bank1/bank1_server > bank1/bank1.log 2>&1 &
B1_PID=$!
./bank2/bank2_server > bank2/bank2.log 2>&1 &
B2_PID=$!

# Give banks a moment to start
sleep 0.5

# Start middleware
./middleware/vb_server > middleware/vb.log 2>&1 &
VB_PID=$!
sleep 0.5

# Run the test sequence
# We’ll drive the client via stdin
{
  echo "credit A12345 100"
  echo "credit B12345 100"
  echo "transfer A12345 B12345 25"
  echo "transfer B12345 A12345 10"
  echo "transfer B12345 A12345 120"
  echo "quit"
} | ./client/client localhost

# Show DB contents
echo "----- BANK1 -----"
sqlite3 bank1/bank1.db "SELECT account_id, balance FROM accounts ORDER BY account_id;"
echo "----- BANK2 -----"
sqlite3 bank2/bank2.db "SELECT account_id, balance FROM accounts ORDER BY account_id;"

# Clean up servers
kill $VB_PID $B2_PID $B1_PID 2>/dev/null || true
wait $VB_PID 2>/dev/null || true
wait $B2_PID 2>/dev/null || true
wait $B1_PID 2>/dev/null || true
