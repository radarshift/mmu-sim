#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include "mmu.h"

#define PAGE_SIZE 4096
#define NUM_VIRTUAL_PAGES 16
#define NUM_PHYSICAL_FRAMES 8

int virt[NUM_VIRTUAL_PAGES] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
int phys[NUM_PHYSICAL_FRAMES] = {0, 0, 0, 0, 0, 0, 0, 0};
bool verbose = false;
int faults = 0;

// quit function to exit the program
void quit() {
    printf("Exiting MMU\n");
    exit(0);
}

// page replacement algorithm that uses the least frequently used page replacement algorithm
void page_replace(int table_index) {
    // start algo
    int min_accesses = phys[0];
    int min_index = 0;

    for (int i = 1; i < 8; i++) {
        if (phys[i] < min_accesses) {
            min_accesses = phys[i];
            min_index = i;
        }
    }

    /*
    virtual page accessed should link to the physical frame that has the least reference count, 
    and then we set the reference count for that physical frame to 1, since the virtual page that is being accessed 
    will be accessed afterwards. Then, the original page that was mapped to that physical frame is now set to -1
    */ 

    
    printf("PageFrame %d had the lowest reference count of %d. Evicted from Page Table.\n", min_index, phys[min_index]);

    // Unmap whichever virtual page currently points to the victim frame.
    for (int i = 0; i < 16; i++) {
        if (virt[i] == min_index) {
            printf("Virtual page table at location %d set to -1 (unmapped)\n", i);
            virt[i] = -1;
            break;
        }
    }

    virt[table_index] = min_index;

    // Reset count for the newly mapped page; decode() accounts for the current access.
    phys[min_index] = 0;

    faults++;
}

// initialize the page table with the mapping given in the textbook
void textbook() {
    virt[0] = 2;
    virt[1] = 1;
    virt[2] = 6;
    virt[3] = 0;
    virt[4] = 4;
    virt[5] = 3;
    virt[9] = 5;
    virt[11] = 7;
}

// verbose function to toggle verbose mode on and off
void v() {
    verbose = !verbose;
    if (verbose) {
        printf("Verbose mode ON\n");
    }
    else {
        printf("Verbose mode OFF\n");
    }
}

// function to dump the page table
void dump() {
    if (virt[0] == -1) {
        printf("Page table is empty. Please use the textbook command to initialize the page table with the mapping given in the textbook.");
        return;
    }

    printf("Virtual-Address\tPhysical-Address\n");
    printf("Index\tMaps To\tIndex\tRef-Count\n");
    for (int i = 15; i >= 0; i--) {
        if (i > 7){
            printf("%d\t%d\n", i, virt[i]);
        }
        else {
            printf("%d\t%d\t%d\t%d\n", i, virt[i], i, phys[i]);
        }
    }
    printf("Number of Page Faults: %d\n", faults);
}

// decode the input number and print the physical address
void decode(int n) {
    if (n < 0 || n > 65535) {
        printf("Invalid number, choose a positive integer from 0-65535\n");
        return;
    }

    int table_index = (n >> 12) & 0xF; // virtual page number: 0..15
    int offset = n & 0x0FFF; // gets the offset for the physical address

    // if the virtual page is not mapped to any physical memory, 
    // then we signal a page fault, and we need to do a page replacement

    if (verbose) printf("Address: %d  Offset: %d  virtBlk: %d  pgTableIdx: %d\n", n, offset, table_index, virt[table_index]);

    if (virt[table_index] == -1) {
        page_replace(table_index);
    }

    int physical_address = ( virt[table_index] << 12) | offset;

    // increment the reference count for the physical frame that the virtual page is mapped to
    // only after confirming that the virtual page is mapped to a physical frame, otherwise we would be incrementing 
    // the reference count for a physical frame that is not being used
    phys[virt[table_index]]++;
    printf("%d  -->  %d\n", n, physical_address);

    return;
}

// function to handle the input from the user
void handle_input(char *arg) {
    if (strcmp(arg, "dump\n") == 0) {
        dump();
    }
    else if (strcmp(arg, "textbook\n") == 0) {
        textbook();
    }
    else if (strcmp(arg, "on\n") == 0 || strcmp(arg, "off\n") == 0) {
        v();
    }
    else if (strcmp(arg, "?\n") == 0 || strcmp(arg, "help\n") == 0) {
        help();
    }
    else if (strcmp(arg, "q\n") == 0) {
        quit();
    }
    else {
        // try to convert the input to a number
        char *endptr;
        errno = 0;
        long parsed = strtol(arg, &endptr, 10);

        // Accept trailing newline from getline, but reject all other trailing chars.
        if (*endptr != '\n' && *endptr != '\0') {
            printf("Invalid input. Please enter a valid command or a number from 0-65535.\n");
            return;
        }

        if (errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX) {
            printf("Invalid input. Please enter a valid command or a number from 0-65535.\n");
            return;
        }

        int n = (int)parsed;
        decode(n);
    }
}

// function to print the help message
void help() {
    printf("Commands:\n");
    printf("<number>: Decodes the input number and prints the physical address. The input number should be a positive integer from 0-65535.\n");
    printf("dump: Prints the page table in a human readable format.\n");
    printf("textbook: Initializes the page table with the mapping given in the textbook.\n");
    printf("on/off: Toggles verbose mode on and off. In verbose mode, the program will print additional information about the virtual address, offset, virtual block, and page table index when decoding an address.\n");
    printf("?: Prints this help message.\n");
    printf("q: Exits the program.\n");
}