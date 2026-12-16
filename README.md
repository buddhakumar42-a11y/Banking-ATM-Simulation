# ABC Bank — C-only web application

This version uses **C for every banking operation** and plain **HTML + CSS** for the interface. It contains no JavaScript, no database, and no data-file loading or saving.

## Included operations

- Create account (account numbers start at 1001; maximum 100 accounts)
- Customer login using account number + 4-digit PIN
- Deposit, withdrawal, balance enquiry and fund transfer
- Mini statement (last 10 entries)
- Customer details, display all accounts and search account

The rules follow the supplied C source: minimum age 18, 10-digit phone, 6-digit PIN code, fictional 12-digit Aadhaar value, 4-digit bank PIN, positive deposit/withdrawal/transfer, no self-transfer, and no overdraft.

## Data behaviour

All account records are stored only in C global arrays in the running server's RAM. There is no database, JSON file, CSV file, localStorage, or other persistent storage. Data disappears when the C server process stops/restarts or the hosting service replaces the instance. A normal browser refresh does **not necessarily** erase it while that same server process is still running; it is still temporary RAM-only data.

This is a learning/demo banking project, not a real banking service. Do not enter real Aadhaar numbers, real bank PINs, or real customer information. The demo has no production-grade authentication, TLS configuration, rate limiting, or durable storage.

## Deploy without VS Code

1. Extract the ZIP on your computer.
2. Create a GitHub repository, for example `abc-bank-c-only`.
3. Upload the contents of this folder to the repository root (`server.c`, `ORIGINAL_C_SOURCE.c`, `Dockerfile`, `README.md`).
4. On Render, create **New → Web Service**, connect that GitHub repository, and select **Docker** as the runtime. Render will build the Dockerfile and start the C server. Use the generated `onrender.com` URL to open the site.

The Dockerfile compiles the C server with GCC. The program reads the hosting platform's `PORT` environment variable.

## Run locally (optional)

On Linux/macOS with GCC:

```sh
gcc -std=c11 -O2 -D_GNU_SOURCE server.c -o abc-bank
./abc-bank
```

Open `http://localhost:8080` in a browser. No VS Code is required. On Windows, use a Linux environment such as WSL or deploy with Render's Docker runtime instead.

## Architecture

Browser form submit → HTTP POST → C server parses form → C functions update in-memory `struct Account` array → C server returns HTML. No JavaScript is involved.
