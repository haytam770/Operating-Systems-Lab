
#include <stdio.h>

#define PAGE_COUNT 10
#define FRAME_COUNT 4

int framePage[FRAME_COUNT] = {0, 1, 2, 3};
int refBit[FRAME_COUNT] = {1, 0, 1, 0};
int modBit[FRAME_COUNT] = {0, 0, 1, 1};
int hand = 0;

void display_frames(void)
{
    int i, classNo;

    printf("\nFrame   Page   A   M   Class\n");

    for (i = 0; i < FRAME_COUNT; i++) {
        if (refBit[i] == 0 && modBit[i] == 0)
            classNo = 1;
        else if (refBit[i] == 0 && modBit[i] == 1)
            classNo = 2;
        else if (refBit[i] == 1 && modBit[i] == 0)
            classNo = 3;
        else
            classNo = 4;

        printf("%-7d %-6d %-3d %-3d %d\n",
               i, framePage[i], refBit[i], modBit[i], classNo);
    }

    printf("Clock pointer: Frame %d\n", hand);
}

int find_page(int page)
{
    int i;

    for (i = 0; i < FRAME_COUNT; i++) {
        if (framePage[i] == page)
            return i;
    }

    return -1;
}

int choose_victim(void)
{
    int i, idx, start;

    start = hand;

    /* First pass: Class 1 (A=0, M=0). */
    for (i = 0; i < FRAME_COUNT; i++) {
        idx = (start + i) % FRAME_COUNT;

        if (refBit[idx] == 0 && modBit[idx] == 0) {
            hand = (idx + 1) % FRAME_COUNT;
            return idx;
        }
    }

    /* Second pass: Class 2 (A=0, M=1). */
    for (i = 0; i < FRAME_COUNT; i++) {
        idx = (start + i) % FRAME_COUNT;

        if (refBit[idx] == 0 && modBit[idx] == 1) {
            hand = (idx + 1) % FRAME_COUNT;
            return idx;
        }

        refBit[idx] = 0;
    }

    /* Repeat the search after resetting reference bits. */
    hand = start;

    for (i = 0; i < FRAME_COUNT; i++) {
        idx = (start + i) % FRAME_COUNT;

        if (refBit[idx] == 0 && modBit[idx] == 0) {
            hand = (idx + 1) % FRAME_COUNT;
            return idx;
        }
    }

    for (i = 0; i < FRAME_COUNT; i++) {
        idx = (start + i) % FRAME_COUNT;

        if (refBit[idx] == 0 && modBit[idx] == 1) {
            hand = (idx + 1) % FRAME_COUNT;
            return idx;
        }
    }

    return start;
}

void access_page(int page, int writeFlag)
{
    int idx, victim;

    if (page < 0 || page >= PAGE_COUNT) {
        printf("Invalid page number.\n");
        return;
    }

    idx = find_page(page);

    if (idx >= 0) {
        refBit[idx] = 1;

        if (writeFlag)
            modBit[idx] = 1;

        printf("Page %d: PAGE HIT.\n", page);
        return;
    }

    printf("Page %d: PAGE FAULT.\n", page);

    victim = choose_victim();

    printf("Victim: Page %d in Frame %d (A=%d, M=%d).\n",
           framePage[victim], victim,
           refBit[victim], modBit[victim]);

    framePage[victim] = page;
    refBit[victim] = 1;
    modBit[victim] = writeFlag ? 1 : 0;

    printf("Page %d loaded into Frame %d.\n", page, victim);
}

void change_bits(void)
{
    int frame, a, m;

    display_frames();

    printf("Frame number (0-3): ");
    if (scanf("%d", &frame) != 1)
        return;

    if (frame < 0 || frame >= FRAME_COUNT) {
        printf("Invalid frame.\n");
        return;
    }

    printf("Reference bit A (0/1): ");
    if (scanf("%d", &a) != 1)
        return;

    printf("Modification bit M (0/1): ");
    if (scanf("%d", &m) != 1)
        return;

    if ((a != 0 && a != 1) || (m != 0 && m != 1)) {
        printf("Bits must be 0 or 1.\n");
        return;
    }

    refBit[frame] = a;
    modBit[frame] = m;

    printf("Page %d updated.\n", framePage[frame]);
}

void enter_sequence(void)
{
    int count, i, page, operation;

    printf("Number of references (1-30): ");
    if (scanf("%d", &count) != 1)
        return;

    if (count < 1 || count > 30) {
        printf("Invalid sequence length.\n");
        return;
    }

    printf("Enter page number and operation separately.\n");

    for (i = 0; i < count; i++) {
        printf("\nReference %d - Page (0-9): ", i + 1);

        if (scanf("%d", &page) != 1)
            return;

        printf("Operation (0=read, 1=write): ");

        if (scanf("%d", &operation) != 1)
            return;

        if (operation != 0 && operation != 1) {
            printf("Invalid operation.\n");
            return;
        }

        access_page(page, operation);
        display_frames();
    }
}

int main(void)
{
    int choice, page, operation;

    printf("ENHANCED CLOCK PAGE-REPLACEMENT\n");
    printf("10 pages, 4 frames.\n");

    display_frames();

    do {
        printf("\n1. Display frames\n");
        printf("2. Change A and M bits\n");
        printf("3. Access one page\n");
        printf("4. Enter page sequence\n");
        printf("0. Exit\n");
        printf("Choice: ");

        if (scanf("%d", &choice) != 1)
            break;

        switch (choice) {
        case 1:
            display_frames();
            break;

        case 2:
            change_bits();
            break;

        case 3:
            printf("Page (0-9): ");

            if (scanf("%d", &page) != 1)
                break;

            printf("Operation (0=read, 1=write): ");

            if (scanf("%d", &operation) != 1)
                break;

            if (operation == 0 || operation == 1)
                access_page(page, operation);
            else
                printf("Invalid operation.\n");

            display_frames();
            break;

        case 4:
            enter_sequence();
            break;

        case 0:
            printf("Program terminated.\n");
            break;

        default:
            printf("Invalid choice.\n");
        }

    } while (choice != 0);

    return 0;
}
