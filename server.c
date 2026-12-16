/* ABC Bank - C-only web server. No JavaScript, database, or file-based data storage.
   Account data exists only in this running process's RAM. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX 100
#define HISTORY 10
#define REQ_SIZE 30000
#define PAGE_SIZE 180000

struct Account {
    int accNo; char name[60], father[60]; int age; char gender[15];
    char phone[11], email[70], address[100], city[40], pinCode[7];
    char aadhaar[13], pin[5]; double balance;
    char history[HISTORY][100]; int count;
};
static struct Account accounts[MAX];
static int total = 0, nextAcc = 1001;
static char page[PAGE_SIZE];
static size_t used;
static char form[REQ_SIZE];

static void add(const char *fmt, ...) {
    if (used >= PAGE_SIZE - 2048) return;
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf(page + used, PAGE_SIZE - used, fmt, ap);
    va_end(ap);
    if (n > 0) used += (size_t)n < PAGE_SIZE - used ? (size_t)n : PAGE_SIZE - used - 1;
}
static void html(const char *s) {
    for (; *s; s++) {
        switch (*s) { case '&': add("&amp;"); break; case '<': add("&lt;"); break;
        case '>': add("&gt;"); break; case '"': add("&quot;"); break;
        case '\'': add("&#39;"); break; default: add("%c", *s); }
    }
}
static void url_decode(char *s) {
    char *p=s, *q=s;
    while (*p) {
        if (*p=='+') { *q++=' '; p++; }
        else if (*p=='%' && isxdigit((unsigned char)p[1]) && isxdigit((unsigned char)p[2])) {
            char h[3]={p[1],p[2],0}; *q++=(char)strtol(h,NULL,16); p+=3;
        } else *q++=*p++;
    }
    *q=0;
}
static void getv(const char *key, char *out, size_t cap) {
    out[0]=0; char copy[REQ_SIZE]; snprintf(copy,sizeof(copy),"%s",form);
    char *save=NULL;
    for (char *part=strtok_r(copy,"&",&save); part; part=strtok_r(NULL,"&",&save)) {
        char *eq=strchr(part,'='); if (!eq) continue; *eq++=0;
        url_decode(part); url_decode(eq);
        if (!strcmp(part,key)) { snprintf(out,cap,"%s",eq); return; }
    }
}
static int number(const char *key, int fallback) { char v[80]; getv(key,v,sizeof(v)); if(!*v)return fallback; char *e; long n=strtol(v,&e,10); return (*e||n<0||n>2147483647L)?fallback:(int)n; }
static double amount(const char *key) { char v[80]; getv(key,v,sizeof(v)); if(!*v)return -1; char *e; double x=strtod(v,&e); return (*e||x<0)?-1:x; }
static int digits(const char *s,int n) { if((int)strlen(s)!=n)return 0; for(int i=0;s[i];i++)if(!isdigit((unsigned char)s[i]))return 0; return 1; }
static int findAccount(int accNo) { for(int i=0;i<total;i++)if(accounts[i].accNo==accNo)return i; return -1; }
static void record(int i,const char *msg) {
    if(accounts[i].count==HISTORY){for(int j=1;j<HISTORY;j++)strcpy(accounts[i].history[j-1],accounts[i].history[j]);accounts[i].count--;}
    snprintf(accounts[i].history[accounts[i].count++],100,"%s",msg);
}
static int login_form(int *idx) {
    int acc=number("accNo",-1); char pin[80]; getv("pin",pin,sizeof(pin));
    *idx=findAccount(acc); return *idx>=0 && strcmp(pin,accounts[*idx].pin)==0;
}
static void start_page(const char *notice) {
    used=0;
    add("<!doctype html><html lang='en'><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>ABC Bank | C Banking System</title>");
    add("<style>");
    add("*{box-sizing:border-box}body{margin:0;background:#f4f7fb;color:#17243a;font:15px Inter,Arial,sans-serif}.top{background:linear-gradient(120deg,#10284b,#174d7d);color:white;padding:25px max(calc((100%% - 1180px)/2),22px);display:flex;align-items:center;justify-content:space-between;gap:20px}.brand{display:flex;align-items:center;gap:13px}.logo{width:45px;height:45px;border-radius:13px;background:#ffffff20;display:grid;place-items:center;font-size:23px}.top h1{margin:0;font-size:25px;letter-spacing:1px}.top p{margin:5px 0 0;color:#cbd8eb;font-size:13px}.tag{border:1px solid #ffffff55;border-radius:30px;padding:8px 13px;font-size:12px;color:#e5f1ff}.wrap{max-width:1180px;margin:26px auto;padding:0 20px}.welcome{display:flex;justify-content:space-between;align-items:end;gap:18px;margin-bottom:20px}.welcome h2{font-size:25px;margin:0 0 6px}.muted{color:#718096;font-size:13px;line-height:1.55}.nav{display:flex;flex-wrap:wrap;gap:8px;margin:18px 0 22px}.nav a{background:#e8eef7;color:#24476f;text-decoration:none;padding:9px 13px;border-radius:8px;font-size:13px;font-weight:700}.notice{background:#e8f6ee;border:1px solid #b9e3c8;padding:13px 16px;border-radius:10px;margin-bottom:18px;color:#155b31;line-height:1.5}.stats{display:grid;grid-template-columns:repeat(3,1fr);gap:14px;margin:18px 0 24px}.stat{background:white;border:1px solid #e2e8f0;border-radius:13px;padding:17px}.stat small{color:#718096;font-size:12px}.stat strong{display:block;font-size:23px;margin-top:7px;color:#173d68}.section-title{display:flex;justify-content:space-between;align-items:center;margin:28px 0 13px}.section-title h2{font-size:19px;margin:0}.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px}.card{background:white;border:1px solid #e0e6ef;border-radius:14px;padding:19px;box-shadow:0 5px 18px #14294b08;min-width:0}.card h2{font-size:17px;margin:0 0 7px;color:#16365f}.card .desc{font-size:12px;color:#718096;margin:0 0 13px;line-height:1.5}.num{display:inline-grid;place-items:center;width:27px;height:27px;border-radius:8px;background:#eaf1fb;color:#1d5b9b;font-size:12px;margin-right:7px}label{display:block;font-size:12px;color:#4b5c73;margin:10px 0 5px;font-weight:600}input,select{width:100%%;padding:11px 12px;border:1px solid #cbd5e1;border-radius:8px;font:14px Arial;background:#fff;color:#17243a}input:focus{outline:2px solid #b7d4f4;border-color:#4c8ac5}button{margin-top:14px;background:#1759a6;color:#fff;border:0;border-radius:8px;padding:11px 16px;font-weight:bold;cursor:pointer}button:hover{background:#10447f}.btn2{background:#e9f0f9;color:#194b82}.row{display:grid;grid-template-columns:1fr 1fr;gap:10px}.result{white-space:pre-wrap;line-height:1.65;background:#f8fafc;border:1px solid #e3eaf2;padding:14px;border-radius:9px;margin-top:16px}.table-wrap{overflow-x:auto;background:white;border:1px solid #e0e6ef;border-radius:13px}table{border-collapse:collapse;width:100%%}td,th{text-align:left;border-bottom:1px solid #e7edf4;padding:12px;font-size:13px;white-space:nowrap}th{background:#f8fafc;color:#52647b;font-size:11px;text-transform:uppercase;letter-spacing:.5px}.balance{font-weight:700;color:#13734a}.pill{display:inline-block;background:#e7f6ed;color:#167044;padding:4px 8px;border-radius:20px;font-size:11px}.demo{background:#fff9e9;border:1px solid #f3dfaa;color:#75551a;padding:14px 16px;border-radius:11px;font-size:13px;line-height:1.7}.small{font-size:12px;color:#718096;margin:25px 0;text-align:center;line-height:1.7}.anchor{scroll-margin-top:20px}@media(max-width:720px){.grid{grid-template-columns:1fr}.stats{grid-template-columns:1fr}.welcome{display:block}.tag{display:none}.top{padding:20px}.row{grid-template-columns:1fr}}");
    add("body{background:#f5f7fb;color:#17243a}.top{height:78px;padding:14px 30px;position:sticky;top:0;z-index:5;background:#fff;color:#17243a;border-bottom:1px solid #e7ebf2;box-shadow:0 2px 12px #1b2b4308}.top p{color:#8190a5}.top h1{font-size:20px;color:#17243a}.logo{background:#e7efff;color:#2459a6}.tag{color:#26734d;border-color:#cce9d7;background:#effaf3}.wrap{max-width:none;margin:0;padding:28px 34px 40px 284px}.nav{position:fixed;z-index:6;left:0;top:78px;bottom:0;width:244px;margin:0;padding:25px 16px;background:#14243b;display:flex;flex-direction:column;flex-wrap:nowrap;gap:7px}.nav:before{content:'WORKSPACE';color:#8090a8;font-size:10px;font-weight:800;letter-spacing:1.5px;padding:7px 12px 12px}.nav a{background:transparent;color:#c4d0e1;padding:12px 14px;border-radius:9px;font-size:13px}.nav a:hover,.nav a:focus{background:#263c5c;color:#fff}.welcome{padding:7px 0 18px}.welcome h2{font-size:28px;letter-spacing:-.5px}.stats{grid-template-columns:repeat(3,minmax(0,1fr));gap:18px;margin:14px 0 22px}.stat{padding:22px;border-radius:16px;box-shadow:0 5px 22px #17243a08}.stat strong{font-size:27px}.grid{gap:18px}.card{border-radius:16px;padding:22px;box-shadow:0 5px 22px #17243a08}.card h2{font-size:17px}.section-title{margin-top:32px}.demo{border-radius:15px;background:#fff;border-color:#e5eaf2;color:#52647b}.notice{border-radius:12px}.table-wrap{box-shadow:0 5px 22px #17243a08}button{border-radius:9px;padding:12px 17px}.small{text-align:left;border-top:1px solid #e4e9f0;padding-top:18px}@media(max-width:850px){.wrap{padding:24px 18px 35px 18px}.nav{position:relative;top:auto;bottom:auto;width:auto;height:auto;flex-direction:row;overflow-x:auto;margin:0 0 20px;padding:10px;background:#14243b;border-radius:12px}.nav:before{display:none}.nav a{white-space:nowrap}.top{position:relative}.stats{grid-template-columns:1fr 1fr}}@media(max-width:520px){.stats{grid-template-columns:1fr}.top{padding:14px 18px}.wrap{padding:18px 13px}}</style></head><body>");
    add("<header class='top'><div class='brand'><div class='logo'>▦</div><div><h1>ABC BANK</h1><p>Banking Management System · Powered by C programming</p></div></div><span class='tag'>C BACKEND · HTML + CSS</span></header><main class='wrap'>");
    if(notice && *notice){add("<div class='notice'>✓ ");html(notice);add("</div>");}
}
static void end_page(void) {
    add("<p class='small'>ABC BANK · Educational demo project<br>C backend · HTML/CSS interface · No JavaScript · No database or data files.<br>Account data is held temporarily in server RAM. Restarting the server clears all demo and newly created data.</p></main></body></html>");
}
static void field(const char *label,const char *name,const char *type,const char *extra) { add("<label>%s</label><input name='%s' type='%s' %s required>",label,name,type,extra?extra:""); }
static void login_fields(void) { add("<div class='row'>");field("Account number","accNo","number","min='1001'");field("4-digit bank PIN","pin","password","maxlength='4' pattern='[0-9]{4}'");add("</div>"); }
static void render_account(int i) {
    struct Account *a=&accounts[i];
    add("<div class='result'><b>Account details</b><br>Name: ");html(a->name);add("<br>Account number: %d<br>Mobile: ",a->accNo);html(a->phone);add("<br>Aadhaar: XXXX-XXXX-%.4s<br>Balance: Rs. %.2f</div>",a->aadhaar+8,a->balance);
}
static void dashboard(const char *notice) {
    start_page(notice);
    add("<div class='welcome'><div><h2>Welcome to your banking dashboard</h2><div class='muted'>Manage demo customer accounts and transactions from one place.</div></div><span class='pill'>SYSTEM ONLINE</span></div>");
    add("<nav class='nav'><a href='#overview'>Overview</a><a href='#accounts'>Accounts</a><a href='#create'>Create account</a><a href='#transactions'>Transactions</a><a href='#lookup'>Search</a></nav>");
    double totalBalance=0;for(int i=0;i<total;i++)totalBalance+=accounts[i].balance;
    add("<section id='overview' class='stats'><div class='stat'><small>TOTAL ACCOUNTS</small><strong>%d / %d</strong></div><div class='stat'><small>TOTAL DEMO BALANCE</small><strong>Rs. %.2f</strong></div><div class='stat'><small>ACCOUNT RANGE</small><strong>1001 – %d</strong></div></section>",total,MAX,totalBalance,nextAcc-1);
    add("<div class='demo'><b>10 fictional sample accounts are preloaded for testing</b><br>Use the account number and demo PIN below to test login, deposit, withdrawal, balance enquiry, transfers and statements. You can also create up to %d additional accounts while the server is running.<div style='overflow-x:auto;margin-top:10px'><table><tr><th>Account</th><th>Customer</th><th>Demo PIN</th><th>Opening balance</th></tr>", MAX-total);
    for(int d=0;d<total;d++){add("<tr><td>%d</td><td>",accounts[d].accNo);html(accounts[d].name);add("</td><td><b>%s</b></td><td>Rs. %.2f</td></tr>",accounts[d].pin,accounts[d].balance);}
    add("</table></div><br>New accounts created through the form are added to the same live C account list.</div>");
    add("<div class='section-title anchor' id='transactions'><h2>Banking operations</h2><span class='muted'>All actions run in C</span></div><div class='grid'>");
    add("<section class='card anchor' id='create'><h2><span class='num'>01</span>Create new account</h2><p class='desc'>Register a customer. A new account number is assigned automatically.</p><form method='post'><input type='hidden' name='action' value='create'>");
    field("Full name","name","text","maxlength='59'");field("Father's name","father","text","maxlength='59'");
    add("<div class='row'>");field("Age (18+) ","age","number","min='18' max='120'");field("Gender","gender","text","maxlength='14'");add("</div>");
    field("10-digit mobile","phone","tel","maxlength='10' pattern='[0-9]{10}'");field("Email address","email","email","");field("Full address","address","text","maxlength='99'");
    add("<div class='row'>");field("City","city","text","maxlength='39'");field("6-digit PIN code","pinCode","text","maxlength='6' pattern='[0-9]{6}'");add("</div>");
    field("Fictional 12-digit Aadhaar only","aadhaar","text","maxlength='12' pattern='[0-9]{12}'");field("Create 4-digit bank PIN","newPin","password","maxlength='4' pattern='[0-9]{4}'");field("Initial deposit (Rs.)","initial","number","min='0' step='0.01'");add("<button>Create customer account</button></form></section>");
    add("<section class='card'><h2><span class='num'>02</span>Deposit money</h2><p class='desc'>Add funds to an existing customer account.</p><form method='post'><input type='hidden' name='action' value='deposit'>");login_fields();field("Deposit amount (Rs.)","amount","number","min='0.01' step='0.01'");add("<button>Confirm deposit</button></form></section>");
    add("<section class='card'><h2><span class='num'>03</span>Withdraw money</h2><p class='desc'>Withdraw funds after account authentication.</p><form method='post'><input type='hidden' name='action' value='withdraw'>");login_fields();field("Withdrawal amount (Rs.)","amount","number","min='0.01' step='0.01'");add("<button>Confirm withdrawal</button></form></section>");
    add("<section class='card'><h2><span class='num'>04</span>Balance enquiry</h2><p class='desc'>View the current available balance.</p><form method='post'><input type='hidden' name='action' value='balance'>");login_fields();add("<button>Check balance</button></form></section>");
    add("<section class='card'><h2><span class='num'>05</span>Fund transfer</h2><p class='desc'>Transfer money to another valid ABC Bank demo account.</p><form method='post'><input type='hidden' name='action' value='transfer'>");login_fields();field("Receiver account number","receiver","number","min='1001'");field("Transfer amount (Rs.)","amount","number","min='0.01' step='0.01'");add("<button>Transfer funds</button></form></section>");
    add("<section class='card'><h2><span class='num'>06</span>Mini statement</h2><p class='desc'>View the last 10 account transactions.</p><form method='post'><input type='hidden' name='action' value='statement'>");login_fields();add("<button>View mini statement</button></form></section>");
    add("<section class='card'><h2><span class='num'>07</span>Customer details</h2><p class='desc'>View the registered customer profile.</p><form method='post'><input type='hidden' name='action' value='details'>");login_fields();add("<button>View customer details</button></form></section>");
    add("<section class='card'><h2><span class='num'>08</span>All customer accounts</h2><p class='desc'>View every sample account and every account created during this server session.</p><form method='post'><input type='hidden' name='action' value='all'><button class='btn2'>Refresh account list (%d)</button></form></section>",total);
    add("<section class='card anchor' id='lookup'><h2><span class='num'>09</span>Search account</h2><p class='desc'>Find a customer using their account number.</p><form method='post'><input type='hidden' name='action' value='search'>");field("Account number","searchAcc","number","min='1001'");add("<button>Search account</button></form></section>");
    add("</div>");
    add("<div class='section-title anchor' id='accounts'><h2>Customer account overview</h2><span class='muted'>Live in-memory records</span></div><div class='table-wrap'><table><tr><th>Account no.</th><th>Customer</th><th>Mobile</th><th>City</th><th>Available balance</th></tr>");
    for(int k=0;k<total;k++){add("<tr><td><b>%d</b></td><td>",accounts[k].accNo);html(accounts[k].name);add("</td><td>");html(accounts[k].phone);add("</td><td>");html(accounts[k].city);add("</td><td class='balance'>Rs. %.2f</td></tr>",accounts[k].balance);}add("</table></div>");
    end_page();
}
static void action_page(const char *notice) { dashboard(notice); }
static void process_action(void) {
    char act[40];getv("action",act,sizeof(act)); char note[512]="";
    if(!strcmp(act,"create")) {
        if(total>=MAX) snprintf(note,sizeof(note),"Bank account capacity reached (maximum %d).",MAX);
        else {
            struct Account a={0}; getv("name",a.name,sizeof(a.name));getv("father",a.father,sizeof(a.father));
            a.age=number("age",0);getv("gender",a.gender,sizeof(a.gender));getv("phone",a.phone,sizeof(a.phone));getv("email",a.email,sizeof(a.email));getv("address",a.address,sizeof(a.address));getv("city",a.city,sizeof(a.city));getv("pinCode",a.pinCode,sizeof(a.pinCode));getv("aadhaar",a.aadhaar,sizeof(a.aadhaar));getv("newPin",a.pin,sizeof(a.pin));a.balance=amount("initial");
            if(!*a.name||!*a.father||a.age<18||!digits(a.phone,10)||!digits(a.pinCode,6)||!digits(a.aadhaar,12)||!digits(a.pin,4)||a.balance<0) snprintf(note,sizeof(note),"Invalid registration details. Check age, phone, PIN code, fictional Aadhaar, bank PIN and initial deposit.");
            else {a.accNo=nextAcc++;accounts[total]=a;record(total,"Account successfully created");total++;snprintf(note,sizeof(note),"Account created successfully. Account number: %d. Please save this number.",a.accNo);}
        }
    } else if(!strcmp(act,"all")) {
        snprintf(note,sizeof(note),"All accounts currently in memory: %d",total);
    } else if(!strcmp(act,"search")) {
        int i=findAccount(number("searchAcc",-1)); if(i<0)snprintf(note,sizeof(note),"Account not found.");else snprintf(note,sizeof(note),"Account found: %d — %s — Rs. %.2f",accounts[i].accNo,accounts[i].name,accounts[i].balance);
    } else {
        int i=-1;
        if(!login_form(&i)) snprintf(note,sizeof(note),"Login failed. Check the account number and 4-digit PIN.");
        else if(!strcmp(act,"deposit")) {
            double x=amount("amount"); if(x<=0)snprintf(note,sizeof(note),"Deposit amount must be greater than zero.");else{accounts[i].balance+=x;char m[100];snprintf(m,sizeof(m),"Deposited Rs. %.2f",x);record(i,m);snprintf(note,sizeof(note),"DEPOSIT SUCCESSFUL. Deposited Rs. %.2f. Available balance: Rs. %.2f",x,accounts[i].balance);}
        } else if(!strcmp(act,"withdraw")) {
            double x=amount("amount");if(x<=0||x>accounts[i].balance)snprintf(note,sizeof(note),"Invalid amount or insufficient balance.");else{accounts[i].balance-=x;char m[100];snprintf(m,sizeof(m),"Withdrawn Rs. %.2f",x);record(i,m);snprintf(note,sizeof(note),"WITHDRAWAL SUCCESSFUL. Withdrawn Rs. %.2f. Remaining balance: Rs. %.2f",x,accounts[i].balance);}
        } else if(!strcmp(act,"transfer")) {
            int receiver=number("receiver",-1),j=findAccount(receiver);double x=amount("amount");if(j<0||j==i)snprintf(note,sizeof(note),"Invalid receiver account.");else if(x<=0||x>accounts[i].balance)snprintf(note,sizeof(note),"Invalid amount or insufficient balance.");else{accounts[i].balance-=x;accounts[j].balance+=x;char m[100];snprintf(m,sizeof(m),"Transferred Rs. %.2f to %d",x,receiver);record(i,m);snprintf(m,sizeof(m),"Received Rs. %.2f from %d",x,accounts[i].accNo);record(j,m);snprintf(note,sizeof(note),"TRANSFER SUCCESSFUL. Rs. %.2f sent to account %d. Your balance: Rs. %.2f",x,receiver,accounts[i].balance);}
        } else if(!strcmp(act,"balance")) snprintf(note,sizeof(note),"Balance enquiry — %s | Account %d | Rs. %.2f",accounts[i].name,accounts[i].accNo,accounts[i].balance);
        else if(!strcmp(act,"statement")) snprintf(note,sizeof(note),"Mini statement loaded for %s (A/C %d). Showing the latest 5 transactions and current available balance.",accounts[i].name,accounts[i].accNo);
        else if(!strcmp(act,"details")) snprintf(note,sizeof(note),"Customer: %s | Father's name: %s | Age: %d | Gender: %s | Mobile: %s | Email: %s | City: %s | PIN code: %s | Aadhaar: XXXX-XXXX-%.4s | Account: %d",accounts[i].name,accounts[i].father,accounts[i].age,accounts[i].gender,accounts[i].phone,accounts[i].email,accounts[i].city,accounts[i].pinCode,accounts[i].aadhaar+8,accounts[i].accNo);
        else snprintf(note,sizeof(note),"Unknown operation.");
    }
    if(!strcmp(act,"all")) {
        action_page(note); add("<section class='card' style='margin-top:16px'><h2>All bank accounts</h2>");
        if(total==0)add("No customer accounts found.");else{add("<table><tr><th>Account</th><th>Name</th><th>Mobile</th><th>Balance</th></tr>");for(int k=0;k<total;k++){add("<tr><td>%d</td><td>",accounts[k].accNo);html(accounts[k].name);add("</td><td>");html(accounts[k].phone);add("</td><td>Rs. %.2f</td></tr>",accounts[k].balance);}add("</table>");}add("</section>");
    } else if(!strcmp(act,"search")) { action_page(note); int i=findAccount(number("searchAcc",-1));if(i>=0){add("<section class='card' style='margin-top:16px'><h2>Account details</h2>");render_account(i);add("</section>");}}
    else {
        action_page(note);
        if(!strcmp(act,"statement")) {
            int si=-1; if(login_form(&si) && si>=0) {
                int start=accounts[si].count>5?accounts[si].count-5:0;
                add("<section class='card' style='margin-top:18px'><div class='section-title'><h2>Mini statement · Latest 5 transactions</h2><span class='pill'>A/C %d</span></div><div class='table-wrap'><table><tr><th>#</th><th>Transaction details</th><th>Status</th></tr>",accounts[si].accNo);
                if(accounts[si].count==0) add("<tr><td colspan='3'>No transactions recorded yet.</td></tr>");
                for(int t=accounts[si].count-1,row=1;t>=start;t--,row++){add("<tr><td>%d</td><td>",row);html(accounts[si].history[t]);add("</td><td><span class='pill'>Recorded</span></td></tr>");}
                add("</table></div><div class='stats' style='grid-template-columns:1fr;margin-bottom:0'><div class='stat'><small>CURRENT AVAILABLE BALANCE</small><strong>Rs. %.2f</strong></div></div></section>",accounts[si].balance);
            }
        }
    }
}
static void send_response(int fd) {
    char header[256];int n=snprintf(header,sizeof(header),"HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: %zu\r\nConnection: close\r\nX-Content-Type-Options: nosniff\r\n\r\n",used);
    send(fd,header,(size_t)n,0);send(fd,page,used,0);
}
static void handle_client(int fd) {
    char req[REQ_SIZE];size_t got=0;int content_len=0;
    while(got<sizeof(req)-1){ssize_t n=recv(fd,req+got,sizeof(req)-1-got,0);if(n<=0)break;got+=(size_t)n;req[got]=0;if(strstr(req,"\r\n\r\n")){char *cl=strcasestr(req,"Content-Length:");if(cl)content_len=atoi(cl+15);char *body=strstr(req,"\r\n\r\n");size_t head=(size_t)(body+4-req);if(got>=head+(size_t)content_len)break;}}
    req[got]=0;char *body=strstr(req,"\r\n\r\n");form[0]=0;
    if(body && !strncmp(req,"POST ",5)){body+=4;snprintf(form,sizeof(form),"%.*s",(int)(got-(size_t)(body-req)),body);process_action();}
    else dashboard("Welcome! Create an account to begin. Demo accounts are held in RAM only.");
    send_response(fd);close(fd);
}
static void seed_one(int slot, int accNo, const char *name, const char *father,
                     int age, const char *gender, const char *phone,
                     const char *email, const char *address, const char *city,
                     const char *pinCode, const char *aadhaar, const char *pin,
                     double balance) {
    struct Account *a = &accounts[slot];
    memset(a, 0, sizeof(*a));
    a->accNo = accNo;
    snprintf(a->name, sizeof(a->name), "%s", name);
    snprintf(a->father, sizeof(a->father), "%s", father);
    a->age = age;
    snprintf(a->gender, sizeof(a->gender), "%s", gender);
    snprintf(a->phone, sizeof(a->phone), "%s", phone);
    snprintf(a->email, sizeof(a->email), "%s", email);
    snprintf(a->address, sizeof(a->address), "%s", address);
    snprintf(a->city, sizeof(a->city), "%s", city);
    snprintf(a->pinCode, sizeof(a->pinCode), "%s", pinCode);
    snprintf(a->aadhaar, sizeof(a->aadhaar), "%s", aadhaar);
    snprintf(a->pin, sizeof(a->pin), "%s", pin);
    a->balance = balance;
    record(slot, "Demo account loaded");
}

static void seed_demo_accounts(void) {
    seed_one(0,1001,"Asha Kumar","Ramesh Kumar",24,"Female","9876501001","asha.demo@example.com","12 Green Park Road","Guntur","522001","111122223333","1234",12500.00);
    seed_one(1,1002,"Rahul Varma","Suresh Varma",27,"Male","9876501002","rahul.demo@example.com","45 Lake View Street","Vijayawada","520010","222233334444","2345",8400.00);
    seed_one(2,1003,"Priya Reddy","Mohan Reddy",22,"Female","9876501003","priya.demo@example.com","8 Sunrise Colony","Tenali","522201","333344445555","3456",15750.00);
    seed_one(3,1004,"Arjun Rao","Krishna Rao",29,"Male","9876501004","arjun.demo@example.com","21 River View Road","Nellore","524001","444455556666","4567",22000.00);
    seed_one(4,1005,"Sneha Sharma","Vijay Sharma",25,"Female","9876501005","sneha.demo@example.com","17 Lake Road","Ongole","523001","555566667777","5678",18750.00);
    seed_one(5,1006,"Kiran Reddy","Srinivas Reddy",31,"Male","9876501006","kiran.demo@example.com","9 Temple Street","Rajahmundry","533101","666677778888","6789",9500.00);
    seed_one(6,1007,"Divya Naidu","Ramesh Naidu",23,"Female","9876501007","divya.demo@example.com","32 Garden Avenue","Kakinada","533001","777788889999","7890",14300.00);
    seed_one(7,1008,"Manoj Kumar","Siva Kumar",34,"Male","9876501008","manoj.demo@example.com","6 Market Road","Eluru","534001","888899990000","8901",27600.00);
    seed_one(8,1009,"Lakshmi Devi","Ravi Shankar",28,"Female","9876501009","lakshmi.demo@example.com","14 Hill Street","Chittoor","517001","999900001111","9012",11250.00);
    seed_one(9,1010,"Sai Charan","Prasad Rao",26,"Male","9876501010","sai.demo@example.com","5 College Road","Anantapur","515001","123443211234","0123",16500.00);
    total = 10;
    nextAcc = 1011;
}

int main(void) {
    seed_demo_accounts();
    const char *p=getenv("PORT");int port=p?atoi(p):8080;if(port<1||port>65535)port=8080;
    int s=socket(AF_INET,SOCK_STREAM,0);if(s<0){perror("socket");return 1;}int yes=1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));
    struct sockaddr_in a;memset(&a,0,sizeof(a));a.sin_family=AF_INET;a.sin_addr.s_addr=INADDR_ANY;a.sin_port=htons((unsigned short)port);
    if(bind(s,(struct sockaddr*)&a,sizeof(a))<0||listen(s,32)<0){perror("bind/listen");close(s);return 1;}
    printf("ABC Bank C server listening on port %d\n",port);fflush(stdout);
    for(;;){int c=accept(s,NULL,NULL);if(c<0)continue;handle_client(c);}close(s);return 0;
}
