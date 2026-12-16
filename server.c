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
    add("<style>*{box-sizing:border-box}body{margin:0;background:#f2f5fa;color:#18243a;font:15px Arial,sans-serif}.top{background:#10284b;color:white;padding:25px max(calc((100%% - 1100px)/2),22px)}.top h1{margin:0;font-size:28px}.top p{margin:7px 0 0;color:#cbd8eb}.wrap{max-width:1100px;margin:25px auto;padding:0 18px}.notice{background:#e4f6eb;border:1px solid #b9e3c8;padding:13px 16px;border-radius:10px;margin-bottom:18px;color:#155b31}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(285px,1fr));gap:16px}.card{background:white;border:1px solid #e0e6ef;border-radius:14px;padding:19px;box-shadow:0 5px 18px #14294b0b}.card h2{font-size:18px;margin:0 0 14px;color:#16365f}.muted{color:#66758b;font-size:13px;line-height:1.5}label{display:block;font-size:13px;color:#4b5c73;margin:10px 0 5px}input,select{width:100%%;padding:11px;border:1px solid #cbd5e1;border-radius:8px;font:14px Arial;background:#fff}button{margin-top:12px;background:#1759a6;color:#fff;border:0;border-radius:8px;padding:11px 15px;font-weight:bold;cursor:pointer}button:hover{background:#10447f}.btn2{background:#e9f0f9;color:#194b82}.row{display:grid;grid-template-columns:1fr 1fr;gap:10px}.result{white-space:pre-wrap;line-height:1.65;background:#f8fafc;border:1px solid #e3eaf2;padding:14px;border-radius:9px;margin-top:16px}.small{font-size:12px;color:#718096;margin-top:24px;text-align:center}table{border-collapse:collapse;width:100%%}td,th{text-align:left;border-bottom:1px solid #e7edf4;padding:9px;font-size:13px}@media(max-width:500px){.row{grid-template-columns:1fr}}</style></head><body>");
    add("<header class='top'><h1>ABC BANK</h1><p>Banking Management System · Powered by C programming</p></header><main class='wrap'>");
    if(notice && *notice){add("<div class='notice'>");html(notice);add("</div>");}
}
static void end_page(void) {
    add("<p class='small'>Demo project only · C backend · HTML/CSS frontend · No JavaScript · No database or file storage.<br>Data is kept temporarily in server RAM and is lost when the server restarts.</p></main></body></html>");
}
static void field(const char *label,const char *name,const char *type,const char *extra) { add("<label>%s</label><input name='%s' type='%s' %s required>",label,name,type,extra?extra:""); }
static void login_fields(void) { add("<div class='row'>");field("Account number","accNo","number","min='1001'");field("4-digit bank PIN","pin","password","maxlength='4' pattern='[0-9]{4}'");add("</div>"); }
static void render_account(int i) {
    struct Account *a=&accounts[i];
    add("<div class='result'><b>Account created / found</b><br>Name: ");html(a->name);add("<br>Account number: %d<br>Mobile: ",a->accNo);html(a->phone);add("<br>Aadhaar: XXXX-XXXX-%.4s<br>Balance: Rs. %.2f</div>",a->aadhaar+8,a->balance);
}
static void dashboard(const char *notice) {
    start_page(notice);
    add("<div class='grid'>");
    add("<section class='card'><h2>1 · Create new account</h2><form method='post'> <input type='hidden' name='action' value='create'>");
    field("Full name","name","text","maxlength='59'");field("Father's name","father","text","maxlength='59'");
    add("<div class='row'>");field("Age (18+)","age","number","min='18' max='120'");field("Gender","gender","text","maxlength='14'");add("</div>");
    field("10-digit mobile","phone","tel","maxlength='10' pattern='[0-9]{10}'");field("Email","email","email","");field("Address","address","text","maxlength='99'");
    add("<div class='row'>");field("City","city","text","maxlength='39'");field("6-digit PIN code","pinCode","text","maxlength='6' pattern='[0-9]{6}'");add("</div>");
    field("Fictional 12-digit Aadhaar only","aadhaar","text","maxlength='12' pattern='[0-9]{12}'");field("Create 4-digit bank PIN","newPin","password","maxlength='4' pattern='[0-9]{4}'");field("Initial deposit (Rs.)","initial","number","min='0' step='0.01'");
    add("<button>Create account</button></form></section>");
    add("<section class='card'><h2>2 · Deposit money</h2><form method='post'><input type='hidden' name='action' value='deposit'>");login_fields();field("Deposit amount (Rs.)","amount","number","min='0.01' step='0.01'");add("<button>Deposit</button></form></section>");
    add("<section class='card'><h2>3 · Withdraw money</h2><form method='post'><input type='hidden' name='action' value='withdraw'>");login_fields();field("Withdrawal amount (Rs.)","amount","number","min='0.01' step='0.01'");add("<button>Withdraw</button></form></section>");
    add("<section class='card'><h2>4 · Balance enquiry</h2><form method='post'><input type='hidden' name='action' value='balance'>");login_fields();add("<button>Check balance</button></form></section>");
    add("<section class='card'><h2>5 · Fund transfer</h2><form method='post'><input type='hidden' name='action' value='transfer'>");login_fields();field("Receiver account number","receiver","number","min='1001'");field("Transfer amount (Rs.)","amount","number","min='0.01' step='0.01'");add("<button>Transfer funds</button></form></section>");
    add("<section class='card'><h2>6 · Mini statement</h2><form method='post'><input type='hidden' name='action' value='statement'>");login_fields();add("<button>View statement</button></form></section>");
    add("<section class='card'><h2>7 · Customer details</h2><form method='post'><input type='hidden' name='action' value='details'>");login_fields();add("<button>View details</button></form></section>");
    add("<section class='card'><h2>8 · Display all accounts</h2><p class='muted'>Demo/admin view of all accounts created since this server started.</p><form method='post'><input type='hidden' name='action' value='all'><button class='btn2'>Display accounts (%d)</button></form></section>",total);
    add("<section class='card'><h2>9 · Search account</h2><form method='post'><input type='hidden' name='action' value='search'>");field("Account number","searchAcc","number","min='1001'");add("<button>Search</button></form></section>");
    add("</div>"); end_page();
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
        else if(!strcmp(act,"statement")) {size_t n=strlen(note);snprintf(note+n,sizeof(note)-n,"Mini statement for %s (A/C %d): ",accounts[i].name,accounts[i].accNo);for(int k=0;k<accounts[i].count;k++){n=strlen(note);snprintf(note+n,sizeof(note)-n,"%s%s",k?" | ":"",accounts[i].history[k]);}n=strlen(note);snprintf(note+n,sizeof(note)-n," | Balance Rs. %.2f",accounts[i].balance);}
        else if(!strcmp(act,"details")) snprintf(note,sizeof(note),"Customer: %s | Father's name: %s | Age: %d | Gender: %s | Mobile: %s | Email: %s | City: %s | PIN code: %s | Aadhaar: XXXX-XXXX-%.4s | Account: %d",accounts[i].name,accounts[i].father,accounts[i].age,accounts[i].gender,accounts[i].phone,accounts[i].email,accounts[i].city,accounts[i].pinCode,accounts[i].aadhaar+8,accounts[i].accNo);
        else snprintf(note,sizeof(note),"Unknown operation.");
    }
    if(!strcmp(act,"all")) {
        action_page(note); add("<section class='card' style='margin-top:16px'><h2>All bank accounts</h2>");
        if(total==0)add("No customer accounts found.");else{add("<table><tr><th>Account</th><th>Name</th><th>Mobile</th><th>Balance</th></tr>");for(int k=0;k<total;k++){add("<tr><td>%d</td><td>",accounts[k].accNo);html(accounts[k].name);add("</td><td>");html(accounts[k].phone);add("</td><td>Rs. %.2f</td></tr>",accounts[k].balance);}add("</table>");}add("</section>");
    } else if(!strcmp(act,"search")) { action_page(note); int i=findAccount(number("searchAcc",-1));if(i>=0){add("<section class='card' style='margin-top:16px'><h2>Account details</h2>");render_account(i);add("</section>");}}
    else action_page(note);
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
int main(void) {
    const char *p=getenv("PORT");int port=p?atoi(p):8080;if(port<1||port>65535)port=8080;
    int s=socket(AF_INET,SOCK_STREAM,0);if(s<0){perror("socket");return 1;}int yes=1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));
    struct sockaddr_in a;memset(&a,0,sizeof(a));a.sin_family=AF_INET;a.sin_addr.s_addr=INADDR_ANY;a.sin_port=htons((unsigned short)port);
    if(bind(s,(struct sockaddr*)&a,sizeof(a))<0||listen(s,32)<0){perror("bind/listen");close(s);return 1;}
    printf("ABC Bank C server listening on port %d\n",port);fflush(stdout);
    for(;;){int c=accept(s,NULL,NULL);if(c<0)continue;handle_client(c);}close(s);return 0;
}
