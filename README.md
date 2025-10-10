# Distributed Banking System

**Course:** Cloud Computing  
**Assignment:** Distributed Banking System  
**Platform:** Debian VM
**Language:** C/C++ with RPC and SQLite3
**Name:** John Herron

---

## Overview

This project implements a small distributed banking system using ONC RPC for communication and SQLite3 for persistent storage. The system consists of a client, a middleware “Virtual Bank,” and two bank servers (Bank1 and Bank2). The middleware receives commands from the client, determines which bank is responsible for an account, and forwards the request using RPC.

Accounts starting with `A` belong to **Bank1**, and accounts starting with `B` belong to **Bank2**.

---

## Project Structure

├── Makefile
├── README.md
├── client/
│ └── main.cpp
├── middleware/
│ ├── virtual_bank.x
│ ├── vb_proc.cpp
│ └── ...
├── bank1/
│ ├── bank1.x
│ ├── bank1_proc.cpp
│ └── bank1.db (created at runtime)
├── bank2/
│ ├── bank2.x
│ ├── bank2_proc.cpp
│ └── bank2.db (created at runtime)


---

## Prerequisites

Make sure these packages are installed on the Debian VM:

```bash
sudo apt update
sudo apt install rpcbind sqlite3 libsqlite3-dev
```

---

## Build

make all

## Run Manually

Start the servers in separate terminals:
./bank1/bank1_server
./bank2/bank2_server
./middleware/vb_server
./client/client localhost

Example session:
VB_ping
credit A12345 100
credit B12345 100
transfer A12345 B12345 25
transfer B12345 A12345 10
transfer B12345 A12345 120
quit

## Automated Test

A make test target is included. It rebuilds the project, resets the databases, starts the servers, runs the test sequence, prints out both databases, and then stops the servers:

make test

Example output:
=== Bank1 ===
A12345|33000

=== Bank2 ===
B12345|19500

make clean       # remove binaries and object files
make reset-db    # remove database files


Error Codes

| Code | Meaning            |
| ---- | ------------------ |
| 1    | Success            |
| 2    | Insufficient funds |
| -1   | RPC / DB error     |


