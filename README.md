# ABC Bank — C-only web application

A structured banking dashboard built with **C backend + plain HTML/CSS frontend**. There is no JavaScript, database, localStorage, JSON/CSV data file, or file-based account loading.

## Preloaded demo data

The C server seeds ten fictional sample customers directly into its in-memory `struct Account accounts[MAX]` array at startup. Their account numbers, demo PINs and opening balances are:

| Account | Customer | Demo PIN | Opening balance |
|---|---|---:|---:|
| 1001 | Asha Kumar | 1234 | Rs. 12,500.00 |
| 1002 | Rahul Varma | 2345 | Rs. 8,400.00 |
| 1003 | Priya Reddy | 3456 | Rs. 15,750.00 |
| 1004 | Arjun Rao | 4567 | Rs. 22,000.00 |
| 1005 | Sneha Sharma | 5678 | Rs. 18,750.00 |
| 1006 | Kiran Reddy | 6789 | Rs. 9,500.00 |
| 1007 | Divya Naidu | 7890 | Rs. 14,300.00 |
| 1008 | Manoj Kumar | 8901 | Rs. 27,600.00 |
| 1009 | Lakshmi Devi | 9012 | Rs. 11,250.00 |
| 1010 | Sai Charan | 0123 | Rs. 16,500.00 |

All names, contact details, addresses and identity numbers are fictional test data. Never use real Aadhaar numbers, real bank PINs or real customer information. The next account created through the website receives account number 1011. The program supports up to 100 accounts total, including these ten sample accounts (so 90 additional accounts can be created).
## Included operations

- Create account (new account numbers begin at 1011; maximum 100 accounts total)
- Customer login using account number + 4-digit PIN
- Deposit, withdrawal, balance enquiry and fund transfer
- Mini statement (last 10 entries)
- Customer details, display all accounts and search account

The rules follow the supplied C source: minimum age 18, 10-digit phone, 6-digit PIN code, fictional 12-digit Aadhaar value, 4-digit bank PIN, positive transactions, no self-transfer and no overdraft.

## New data entered through the website

When a visitor creates an account, deposits, withdraws or transfers money, the C backend updates the same in-memory account array. The dashboard account count, total balance and account table are rendered from those updated C structures. Transaction history is also updated in RAM. No data is appended to a disk file.

## Data behaviour

The ten sample accounts are recreated whenever the C server starts. Accounts and transactions entered through the website remain available while that same server process is running. A browser refresh does not clear them. Restarting/redeploying the server clears newly entered data and recreates only the ten sample accounts. This is intentional RAM-only demo storage.

## Interface

The interface is a responsive banking dashboard, not a plain stack of generic form fields. It includes an overview, account statistics, demo credentials, grouped operation cards, and a customer account table. HTML forms submit normal HTTP POST requests; the C server handles the operations and returns updated HTML. There is no JavaScript.

## Deploy without VS Code

1. Extract the ZIP on your computer.
2. Upload the contents of this folder to the root of a GitHub repository (`server.c`, `ORIGINAL_C_SOURCE.c`, `Dockerfile`, `README.md`).
3. On Render, create **New → Web Service**, connect the repository, and select **Docker** as the runtime.
4. Render builds the Dockerfile, which compiles `server.c` with GCC. The server reads the `PORT` environment variable.

## Run locally (optional)

On Linux/macOS with GCC:

```sh
gcc -std=c11 -O2 -D_GNU_SOURCE server.c -o abc-bank
./abc-bank
```

Open `http://localhost:8080` in a browser. No VS Code is required. On Windows, use WSL or deploy using Render's Docker runtime.

## Architecture

Browser HTML form → HTTP POST → C server parses form → C functions update the in-memory `struct Account` array → C server returns updated HTML.

## Important limitations

This is a learning/demo project, not a real banking service. It has no production-grade authentication, rate limiting, durable storage, or banking security controls. Do not use real financial or identity data.
