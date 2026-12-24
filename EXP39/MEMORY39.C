/* Experiment 3.9 - Memory Management; ANSI C89 / Open Watcom */
#include <stdio.h>
#define TOTAL_MEMORY 64
#define MAX_BLOCKS 100

typedef struct { int start, size, free, pid; } Block;
Block b[MAX_BLOCKS];
int n = 1, nextPid = 1;

void init(void) { b[0].start=0; b[0].size=TOTAL_MEMORY; b[0].free=1; b[0].pid=0; }

void show(void) {
    int i;
    printf("\nMemory map: %d MB\n", TOTAL_MEMORY);
    printf("----------------------------------\n");
    printf("No. Start Size Status\n");
    for(i=0;i<n;i++) {
        printf("%-4d %-5d %-4d ",i+1,b[i].start,b[i].size);
        if(b[i].free) printf("FREE\n"); else printf("Process P%d\n",b[i].pid);
    }
    printf("----------------------------------\n");
}

int locate(int pid) {
    int i;
    for(i=0;i<n;i++) if(!b[i].free && b[i].pid==pid) return i;
    return -1;
}

void alloc(int size,int method) {
    int i,k=-1,pid;
    if(size<=0 || size>TOTAL_MEMORY) { printf("Invalid size.\n"); return; }
    for(i=0;i<n;i++) if(b[i].free && b[i].size>=size) {
        if(method==1) { k=i; break; }
        if(k==-1 || b[i].size<b[k].size) k=i;
    }
    if(k==-1) { printf("Allocation failed: no suitable free block.\n"); return; }
    if(b[k].size>size) {
        if(n>=MAX_BLOCKS) { printf("Block table full.\n"); return; }
        for(i=n;i>k+1;i--) b[i]=b[i-1];
        b[k+1].start=b[k].start+size;
        b[k+1].size=b[k].size-size;
        b[k+1].free=1; b[k+1].pid=0;
        b[k].size=size; n++;
    }
    pid=nextPid++;
    b[k].free=0; b[k].pid=pid;
    printf("Allocated %d MB to P%d at address %d using %s.\n",
           size,pid,b[k].start,method==1?"First Fit":"Best Fit");
}

void release(int pid) {
    int i,j,prev,next;
    i=locate(pid);
    if(i<0) { printf("P%d not found.\n",pid); return; }
    b[i].free=1; b[i].pid=0;
    prev=(i>0 && b[i-1].free);
    next=(i<n-1 && b[i+1].free);
    if(prev && next) {
        printf("Case 3: Merge with both adjacent free blocks.\n");
        b[i-1].size+=b[i].size+b[i+1].size;
        for(j=i;j<n-2;j++) b[j]=b[j+2];
        n-=2;
    } else if(prev) {
        printf("Case 1: Merge with preceding free block only.\n");
        b[i-1].size+=b[i].size;
        for(j=i;j<n-1;j++) b[j]=b[j+1];
        n--;
    } else if(next) {
        printf("Case 2: Merge with following free block only.\n");
        b[i].size+=b[i+1].size;
        for(j=i+1;j<n-1;j++) b[j]=b[j+1];
        n--;
    } else printf("Case 4: No adjacent free block; create a free block.\n");
    printf("P%d released.\n",pid);
}

int main(void) {
    int c,size,method,pid;
    init();
    printf("EXPERIMENT 3.9 - MEMORY MANAGEMENT\n");
    printf("64 MB | First Fit and Best Fit\n");
    do {
        printf("\n1 Allocate\n2 Release\n3 Display\n4 Exit\nChoice: ");
        if(scanf("%d",&c)!=1) return 0;
        if(c==1) {
            printf("Size in MB: "); scanf("%d",&size);
            printf("Algorithm (1 First Fit, 2 Best Fit): "); scanf("%d",&method);
            if(method==1 || method==2) alloc(size,method);
            else printf("Invalid algorithm.\n");
            show();
        } else if(c==2) {
            printf("Process ID: "); scanf("%d",&pid);
            release(pid); show();
        } else if(c==3) show();
        else if(c!=4) printf("Invalid choice.\n");
    } while(c!=4);
    printf("Program ended.\n");
    return 0;
}
