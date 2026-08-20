#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define DONATION_GAP_DAYS 90   /* a donor must wait 3 months between donations */

typedef struct {
    int id, age;
    char name[50], blood_group[5], phone[15], city[30];
    int has_donated_before;      /* 0 = never donated -> always eligible */
    struct tm last_donation;     /* only meaningful if has_donated_before == 1 */
} Donor;

typedef struct LLNode {
    Donor data;
    struct LLNode* next;
} LLNode;

typedef struct BSTNode {
    Donor data;
    struct BSTNode *left, *right;
} BSTNode;

typedef struct Blood_request {
    int req_id, units;
    char patient_name[50], required_bg[5], status[20];
    char requested_by[30];       /* username of the logged-in requester */
} Request;

typedef struct QNode {
    Request req;
    struct QNode* next;
} QNode;

typedef struct {
    QNode *front, *rear;
    int count;
} Queue;

typedef struct SNode {
    Request req;
    struct SNode* next;
} SNode;

typedef struct {
    SNode* top;
    int count;
} Stack;

/* ---------- requester accounts (login/logout) ---------- */
typedef struct ULNode {
    char username[30], password[30];
    struct ULNode* next;
} ULNode;

/* ---------- utilities ---------- */
void clearBuffer(void){
    int c;
    while((c=getchar())!='\n' && c!=EOF);
}

void trimNL(char* s){
    size_t n=strlen(s);
    if(n>0 && s[n-1]=='\n')
        s[n-1]='\0';
}

void readLine(char* buf, int size){
    fgets(buf,size,stdin);
    trimNL(buf);
}

int readInt(int* out){
    if(scanf("%d",out)!=1){
        clearBuffer();
        printf("[!] Invalid input.\n");
        return 0;
    }
    clearBuffer();
    return 1;
}

int streqi(const char* a, const char* b){
    while(*a && *b){
        if(tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++; b++;
    }
    return *a == *b;
}

/* ---------- date / donation-eligibility helpers ---------- */
struct tm getNowTm(void){
    time_t t = time(NULL);
    return *localtime(&t);
}

int readDate(struct tm* out){
    char buf[16];
    printf("Enter date donated (YYYY-MM-DD): ");
    readLine(buf, sizeof(buf));
    int y, m, d;
    if(sscanf(buf, "%d-%d-%d", &y, &m, &d) != 3){
        printf("[!] Invalid date format, expected YYYY-MM-DD.\n");
        return 0;
    }
    memset(out, 0, sizeof(struct tm));
    out->tm_year = y - 1900;
    out->tm_mon  = m - 1;
    out->tm_mday = d;
    out->tm_hour = 12; /* noon avoids DST boundary glitches in mktime */
    if(mktime(out) == -1){
        printf("[!] Invalid date.\n");
        return 0;
    }
    return 1;
}

/* days since last donation; -1 means "never donated" (i.e. no restriction) */
int daysSinceDonation(Donor d){
    if(!d.has_donated_before)
        return -1;
    time_t now = time(NULL);
    struct tm last = d.last_donation;
    time_t lastTime = mktime(&last);
    double diff = difftime(now, lastTime) / 86400.0;
    return (int)diff;
}

/* a donor is available only if they've never donated, or 90+ days have passed */
int isDonorAvailable(Donor d){
    int days = daysSinceDonation(d);
    if(days < 0)
        return 1;
    return days >= DONATION_GAP_DAYS;
}

/* ---------- linked list ---------- */
void insertLL(LLNode** head, Donor d){
    LLNode* n = malloc(sizeof(LLNode));
    if(n == NULL)
        return;
    n->data = d;
    n->next = NULL;
    if(*head == NULL){
        *head = n;
        return;
    }
    LLNode* t = *head;
    while(t->next)
        t = t->next;
    t->next = n;
}

LLNode* searchLLByID(LLNode* head, int id){
    for(LLNode* t=head; t; t=t->next)
        if(t->data.id==id)
            return t;
    return NULL;
}

int deleteLL(LLNode** head, int id){
    LLNode *t=*head, *prev=NULL;
    while(t && t->data.id!=id){
        prev=t;
        t=t->next;
    }
    if(!t)
        return 0;
    if(prev)
        prev->next=t->next;
    else
        *head=t->next;
    free(t);
    return 1;
}

void freeLL(LLNode* head){
    LLNode* t;
    while(head){
        t=head;
        head=head->next;
        free(t);
    }
}

void printDonorHeader(void){
    printf("\n%-6s %-20s %-6s %-4s %-15s %-12s %-14s\n","ID","Name","Blood","Age","Phone","City","Status");
    printf("-------------------------------------------------------------------------------\n");
}

void printDonorRow(Donor d){
    char status[20];
    if(isDonorAvailable(d)){
        strcpy(status, "Available");
    } else {
        int remaining = DONATION_GAP_DAYS - daysSinceDonation(d);
        snprintf(status, sizeof(status), "Wait %dd", remaining);
    }
    printf("%-6d %-20s %-6s %-4d %-15s %-12s %-14s\n", d.id, d.name, d.blood_group,
        d.age, d.phone, d.city, status);
}

/* filterBG = NULL to show all donors, or a blood group string to filter */
void displayDonors(LLNode* head, const char* filterBG){
    if(!head){
        printf("\n[!] No donor records available.\n");
        return;
    }
    printDonorHeader();
    int count=0;
    for(LLNode* t=head; t; t=t->next){
        if(!filterBG || streqi(t->data.blood_group, filterBG)){
            printDonorRow(t->data);
            count++;
        }
    }
    if(filterBG && count==0)
        printf("No donors found for blood group: %s\n", filterBG);
}

/* ---------- binary search tree ---------- */
BSTNode* insertBST(BSTNode* root, Donor d){
    if(!root){
        BSTNode* n=malloc(sizeof(BSTNode));
        n->data=d;
        n->left=n->right=NULL;
        return n;
    }
    if(d.id < root->data.id)
        root->left = insertBST(root->left, d);
    else if(d.id > root->data.id)
        root->right = insertBST(root->right, d);
    return root;
}

BSTNode* searchBST(BSTNode* root, int id){
    if(!root || root->data.id==id)
        return root;
    if(root->data.id < id)
        return searchBST(root->right,id);
    return searchBST(root->left,id);
}

BSTNode* findMinBST(BSTNode* root){
    while(root && root->left)
        root=root->left;
    return root;
}

BSTNode* deleteBST(BSTNode* root, int id){
    if(!root)
        return root;
    if(id < root->data.id)
        root->left = deleteBST(root->left, id);
    else if(id > root->data.id)
        root->right = deleteBST(root->right, id);
    else {
        if(!root->left){
            BSTNode* r=root->right;
            free(root);
            return r;
        }
        if(!root->right){
            BSTNode* l=root->left;
            free(root);
            return l;
        }
        BSTNode* m = findMinBST(root->right);
        root->data = m->data;
        root->right = deleteBST(root->right, m->data.id);
    }
    return root;
}

void freeBST(BSTNode* root){
    if(!root)
        return;
    freeBST(root->left);
    freeBST(root->right);
    free(root);
}

/* ---------- queue (FIFO: pending requests) ---------- */
void initQueue(Queue* q){
    q->front=q->rear=NULL;
    q->count=0;
}

int isQueueEmpty(Queue* q){
    return q->front==NULL;
}

void enqueue(Queue* q, Request r){
    QNode* n=malloc(sizeof(QNode));
    n->req=r;
    n->next=NULL;
    if(!q->rear)
        q->front=q->rear=n;
    else {
        q->rear->next=n;
        q->rear=n;
    }
    q->count++;
}

Request dequeue(Queue* q){
    Request empty={0,0,"","","",""};
    if(isQueueEmpty(q))
        return empty;
    QNode* t=q->front;
    Request r=t->req;
    q->front=t->next;
    if(!q->front)
        q->rear=NULL;
    free(t);
    q->count--;
    return r;
}

void freeQueue(Queue* q){
    while(!isQueueEmpty(q))
        dequeue(q);
}

/* ---------- stack (LIFO: processed history) ---------- */
void initStack(Stack* s){
    s->top=NULL;
    s->count=0;
}

int isStackEmpty(Stack* s){
    return s->top==NULL;
}

void push(Stack* s, Request r){
    SNode* n=malloc(sizeof(SNode));
    n->req=r;
    n->next=s->top;
    s->top=n;
    s->count++;
}

Request pop(Stack* s){
    Request empty={0,0,"","","",""};
    if(isStackEmpty(s))
        return empty;
    SNode* t=s->top;
    Request r=t->req;
    s->top=t->next;
    free(t);
    s->count--;
    return r;
}

void freeStack(Stack* s){
    while(!isStackEmpty(s))
        pop(s);
}

void printReqHeader(void){
    printf("\n%-8s %-22s %-8s %-6s %-12s %-14s\n","Req ID","Patient","Group","Units","Status","Requested By");
    printf("-------------------------------------------------------------------------------\n");
}

void printReqRow(Request r){
    printf("%-8d %-22s %-8s %-6d %-12s %-14s\n", r.req_id, r.patient_name, r.required_bg, r.units, r.status, r.requested_by);
}

void displayQueue(Queue* q){
    if(isQueueEmpty(q)){
        printf("\n[!] Request queue is empty.\n");
        return;
    }
    printReqHeader();
    for(QNode* t=q->front; t; t=t->next)
        printReqRow(t->req);
}

void displayStack(Stack* s){
    if(isStackEmpty(s)){
        printf("\n[!] History log is empty.\n");
        return;
    }
    printReqHeader();
    for(SNode* t=s->top; t; t=t->next)
        printReqRow(t->req);
}

/* ---------- requester accounts ---------- */
ULNode* findUser(ULNode* head, const char* uname){
    for(ULNode* t=head; t; t=t->next)
        if(streqi(t->username, uname))
            return t;
    return NULL;
}

void registerUser(ULNode** head){
    char uname[30], pass[30];
    printf("\n--- REQUESTER SIGN UP ---\nChoose a username: ");
    readLine(uname, sizeof(uname));
    if(findUser(*head, uname)){
        printf("[!] Username already taken.\n");
        return;
    }
    printf("Choose a password: ");
    readLine(pass, sizeof(pass));
    ULNode* n = malloc(sizeof(ULNode));
    strcpy(n->username, uname);
    strcpy(n->password, pass);
    n->next = *head;
    *head = n;
    printf("[+] Account created. You can now log in.\n");
}

/* returns 1 and fills sessionUser on success */
int loginUser(ULNode* head, char* sessionUser){
    if(sessionUser[0] != '\0'){
        printf("[!] Already logged in as '%s'. Log out first.\n", sessionUser);
        return 0;
    }
    char uname[30], pass[30];
    printf("\n--- LOGIN ---\nUsername: ");
    readLine(uname, sizeof(uname));
    printf("Password: ");
    readLine(pass, sizeof(pass));
    ULNode* u = findUser(head, uname);
    if(!u || strcmp(u->password, pass) != 0){
        printf("[!] Invalid username or password.\n");
        return 0;
    }
    strcpy(sessionUser, u->username);
    printf("[+] Welcome, %s.\n", sessionUser);
    return 1;
}

void logoutUser(char* sessionUser){
    if(sessionUser[0] == '\0'){
        printf("[!] No user is currently logged in.\n");
        return;
    }
    printf("[+] '%s' logged out.\n", sessionUser);
    sessionUser[0] = '\0';
}

void freeUsers(ULNode* head){
    ULNode* t;
    while(head){
        t=head;
        head=head->next;
        free(t);
    }
}

/* ---------- core operations ---------- */
void populateSampleData(LLNode** head, BSTNode** root, Queue* q){
    Donor donors[5];
    memset(donors, 0, sizeof(donors));

    strcpy(donors[0].name,"Aaron Warner");  strcpy(donors[0].blood_group,"A+");  strcpy(donors[0].phone,"555-0192"); strcpy(donors[0].city,"New York");
    donors[0].id=101; donors[0].age=29; donors[0].has_donated_before=0;

    strcpy(donors[1].name,"Stella Alonso"); strcpy(donors[1].blood_group,"O-");  strcpy(donors[1].phone,"555-0143"); strcpy(donors[1].city,"Boston");
    donors[1].id=102; donors[1].age=34; donors[1].has_donated_before=1;
    donors[1].last_donation.tm_year=2026-1900; donors[1].last_donation.tm_mon=6; donors[1].last_donation.tm_mday=1; donors[1].last_donation.tm_hour=12;

    strcpy(donors[2].name,"Tristan Caine"); strcpy(donors[2].blood_group,"B+");  strcpy(donors[2].phone,"555-0188"); strcpy(donors[2].city,"Chicago");
    donors[2].id=103; donors[2].age=22; donors[2].has_donated_before=0;

    strcpy(donors[3].name,"Rhys Larson");   strcpy(donors[3].blood_group,"AB+"); strcpy(donors[3].phone,"555-0167"); strcpy(donors[3].city,"New York");
    donors[3].id=104; donors[3].age=27; donors[3].has_donated_before=1;
    donors[3].last_donation.tm_year=2026-1900; donors[3].last_donation.tm_mon=7; donors[3].last_donation.tm_mday=20; donors[3].last_donation.tm_hour=12;

    strcpy(donors[4].name,"Jules Ambrose"); strcpy(donors[4].blood_group,"O+");  strcpy(donors[4].phone,"555-0121"); strcpy(donors[4].city,"Chicago");
    donors[4].id=105; donors[4].age=40; donors[4].has_donated_before=0;

    for(int i=0;i<5;i++){ insertLL(head, donors[i]); *root = insertBST(*root, donors[i]); }

    enqueue(q, (Request){501,2,"Christian Harper","O-","Pending","system"});
    enqueue(q, (Request){502,1,"Morana Vitalio","A+","Pending","system"});
    enqueue(q, (Request){503,1,"Grace Hopper","B+","Pending","system"});
}

void registerDonor(LLNode** head, BSTNode** root){
    Donor d;
    memset(&d, 0, sizeof(d));
    printf("\n--- REGISTER NEW DONOR ---\nEnter Donor ID: ");
    if(!readInt(&d.id))
        return;
    if(searchLLByID(*head, d.id)){
        printf("[!] Donor ID %d already exists!\n", d.id);
        return;
    }
    printf("Enter Name: "); readLine(d.name,sizeof(d.name));
    printf("Enter Blood Group: "); readLine(d.blood_group,sizeof(d.blood_group));
    printf("Enter Age: "); if(!readInt(&d.age)) return;
    printf("Enter Phone: "); readLine(d.phone,sizeof(d.phone));
    printf("Enter City: "); readLine(d.city,sizeof(d.city));

    printf("Has this donor donated before? (1-Yes / 0-No): ");
    int prior;
    if(!readInt(&prior)) return;
    if(prior){
        d.has_donated_before = 1;
        while(!readDate(&d.last_donation)); /* re-prompt until a valid date is given */
    } else {
        d.has_donated_before = 0;
    }

    insertLL(head, d);
    *root = insertBST(*root, d);
    printf("\n[+] Donor '%s' (ID %d) registered.\n", d.name, d.id);
}

void searchDonorByBST(BSTNode* root){
    int id;
    printf("\nEnter Donor ID: ");
    if(!readInt(&id))
        return;
    BSTNode* res = searchBST(root, id);
    if(!res){
        printf("[!] Donor ID %d not found.\n", id);
        return;
    }
    printf("\n--- DONOR FOUND (BST) ---\n");
    printDonorHeader();
    printDonorRow(res->data);
}

void updateDonor(LLNode* head, BSTNode* root){
    int id;
    printf("\nEnter Donor ID to Update: ");
    if(!readInt(&id))
        return;
    LLNode* node = searchLLByID(head, id);
    if(!node){
        printf("[!] Donor ID %d not found.\n", id);
        return;
    }
    printf("1.Phone 2.City 3.Record a new donation (resets 3-month timer) 4.Cancel\nChoice: ");
    int c;
    if(!readInt(&c))
        return;
    if(c==1){
        printf("New Phone: ");
        readLine(node->data.phone,sizeof(node->data.phone));
    }
    else if(c==2){
        printf("New City: ");
        readLine(node->data.city,sizeof(node->data.city));
    }
    else if(c==3){
        node->data.has_donated_before = 1;
        node->data.last_donation = getNowTm();
        printf("[+] Donation recorded today. Donor becomes eligible again in %d days.\n", DONATION_GAP_DAYS);
    }
    else {
        printf("Update cancelled.\n");
        return;
    }
    BSTNode* b = searchBST(root, id);
    if(b)
        b->data = node->data;
    printf("[+] Record updated.\n");
}

void deleteDonorRecord(LLNode** head, BSTNode** root){
    int id;
    printf("\nEnter Donor ID to Delete: ");
    if(!readInt(&id))
        return;
    if(deleteLL(head, id)){
        *root = deleteBST(*root, id);
        printf("[+] Donor %d removed.\n", id);
    }
    else
        printf("[!] Donor ID %d not found.\n", id);
}

void createEmergencyRequest(Queue* q, int* counter, const char* sessionUser){
    if(sessionUser[0] == '\0'){
        printf("\n[!] You must be logged in to submit a request. Please log in or sign up first.\n");
        return;
    }
    Request r;
    memset(&r, 0, sizeof(r));
    r.req_id = (*counter)++;
    printf("\n--- NEW EMERGENCY REQUEST (ID #%d) ---\n", r.req_id);
    printf("Patient Name: ");
    readLine(r.patient_name,sizeof(r.patient_name));
    printf("Required Blood Group: ");
    readLine(r.required_bg,sizeof(r.required_bg));
    printf("Units Needed: ");
    if(!readInt(&r.units))
        return;
    strcpy(r.status,"Pending");
    strcpy(r.requested_by, sessionUser);
    enqueue(q, r);
    printf("[+] Request queued under '%s'.\n", sessionUser);
}

void processEmergencyRequest(Queue* q, Stack* s, LLNode* head, BSTNode** root){
    if(isQueueEmpty(q)){
        printf("\n[!] No pending requests.\n");
        return;
    }
    Request req = q->front->req;
    printf("\nProcessing Req #%d | Patient: %s | Group: %s | Units: %d | By: %s\n",
        req.req_id, req.patient_name, req.required_bg, req.units, req.requested_by);

    LLNode* match = NULL;
    for(LLNode* t=head; t; t=t->next)
        if(streqi(t->data.blood_group, req.required_bg) && isDonorAvailable(t->data)){
            match=t; break;
        }

    if(match){
        printf("[MATCH] Donor %d (%s), Phone %s, City %s\n",
            match->data.id, match->data.name, match->data.phone, match->data.city);
        match->data.has_donated_before = 1;
        match->data.last_donation = getNowTm();
        BSTNode* b = searchBST(*root, match->data.id);
        if(b){
            b->data.has_donated_before = 1;
            b->data.last_donation = match->data.last_donation;
        }
        Request done = dequeue(q);
        strcpy(done.status,"Fulfilled");
        push(s, done);
        printf("[+] Request #%d fulfilled. Donor %d now on a %d-day cooldown.\n",
            done.req_id, match->data.id, DONATION_GAP_DAYS);
    }
    else {
        printf("[!] No available donor for group %s.\n1.Cancel 2.Leave Pending\nChoice: ", req.required_bg);
        int opt;
        if(readInt(&opt) && opt==1){
            Request cancelled = dequeue(q); strcpy(cancelled.status,"Cancelled");
            push(s, cancelled);
            printf("[-] Request #%d cancelled.\n", cancelled.req_id);
        }
        else printf("[*] Request #%d remains pending.\n", req.req_id);
    }
}

/* ---------- main ---------- */
int main(void){
    LLNode* donorList = NULL;
    BSTNode* bstRoot = NULL;
    Queue requestQueue;
    Stack historyStack;
    ULNode* users = NULL;
    char sessionUser[30] = "";

    initQueue(&requestQueue);
    initStack(&historyStack);
    int req_counter = 504;
    char search_bg[5];

    populateSampleData(&donorList, &bstRoot, &requestQueue);

    int choice;
    while(1){
        printf("\n==== EMERGENCY BLOOD DONOR MATCHING SYSTEM ====\n");
        printf("Status: %s\n", sessionUser[0] ? sessionUser : "Not logged in");
        printf("1.Register Donor   2.Search by ID(BST)   3.Search by Group\n");
        printf("4.Display All      5.Update Donor        6.Delete Donor\n");
        printf("7.New Request      8.View Queue          9.Process Request\n");
        printf("10.View History    11.Sign Up (Requester) 12.Login\n");
        printf("13.Logout          14.Exit\nChoice: ");
        if(!readInt(&choice))
            continue;

        switch(choice){
            case 1: registerDonor(&donorList, &bstRoot); break;
            case 2: searchDonorByBST(bstRoot); break;
            case 3: printf("Blood Group: "); readLine(search_bg,sizeof(search_bg));
                    displayDonors(donorList, search_bg); break;
            case 4: displayDonors(donorList, NULL); break;
            case 5: updateDonor(donorList, bstRoot); break;
            case 6: deleteDonorRecord(&donorList, &bstRoot); break;
            case 7: createEmergencyRequest(&requestQueue, &req_counter, sessionUser); break;
            case 8: displayQueue(&requestQueue); break;
            case 9: processEmergencyRequest(&requestQueue, &historyStack, donorList, &bstRoot); break;
            case 10: displayStack(&historyStack); break;
            case 11: registerUser(&users); break;
            case 12: loginUser(users, sessionUser); break;
            case 13: logoutUser(sessionUser); break;
            case 14:
                freeLL(donorList); freeBST(bstRoot); freeQueue(&requestQueue);
                freeStack(&historyStack); freeUsers(users);
                printf("\nMemory freed. Goodbye!\n");
                return 0;
            default: printf("[!] Invalid choice (1-14).\n");
        }
    }
}
