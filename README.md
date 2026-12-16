# ABC Bank — C-only Banking Web Application

A server-rendered banking demo built with **C (backend) + HTML/CSS (frontend)**. It uses no JavaScript, no database, and no data files.

## Features
- Professional responsive banking dashboard with a fixed desktop sidebar and compact mobile navigation.
- Dashboard overview with live account count and total balance.
- 10 fictional preloaded demo customers (accounts 1001–1010).
- Create new accounts (up to 100 total accounts per running server process).
- Login-protected deposit, withdrawal, balance enquiry, fund transfer, mini statement, and customer details.
- All-account listing and account-number search.
- Input validation, insufficient-funds checks, receiver validation, masked Aadhaar display.
- Mini statement displays the **latest 5 transactions**, newest first, with current available balance in a separate balance panel.

## Demo logins
| Account | PIN | Customer |
|---|---|---|
| 1001 | 1234 | Asha Kumar |
| 1002 | 2345 | Rahul Varma |
| 1003 | 3456 | Priya Reddy |
| 1004 | 4567 | Arjun Rao |
| 1005 | 5678 | Sneha Sharma |
| 1006 | 6789 | Kiran Reddy |
| 1007 | 7890 | Divya Naidu |
| 1008 | 8901 | Manoj Kumar |
| 1009 | 9012 | Lakshmi Devi |
| 1010 | 0123 | Sai Charan |

All names, phone numbers, emails, Aadhaar-like values and balances are fictional test data. Do not use real personal or banking information.

## Run locally (Linux/macOS/WSL)
```sh
gcc -std=c11 -O2 -D_GNU_SOURCE server.c -o abc-bank
PORT=8080 ./abc-bank
```
Open `http://localhost:8080`.

## Deploy on Render
1. Upload the contents of this folder to your GitHub repository (Dockerfile must be at repository root).
2. In Render choose **New → Web Service**, connect the repository, and select **Docker** as the runtime/environment.
3. Keep Dockerfile path as `./Dockerfile` and deploy.
4. Render supplies the `PORT` environment variable; the C server reads it automatically.

## Important storage and security limitations
- Account records and transaction history live only in the C process's RAM.
- Refreshing the page does not clear data while the same server process remains alive.
- Restarting/redeploying the service clears all changes and reloads the 10 demo accounts.
- This is an educational demonstration, **not production banking software**. It has no durable storage, HTTPS/authentication hardening beyond demo PIN checks, concurrency-safe transaction engine, or real payment integration. Never use it for real money or real customer data.

## Source files
- `server.c` — C HTTP server, HTML rendering, validation and banking operations.
- `ORIGINAL_C_SOURCE.c` — user's original console C program preserved as reference.
- `Dockerfile` — compiles and runs the C server on Render.
