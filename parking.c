#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define TOTAL_SLOTS 20
#define DATA_FILE   "parking.dat"
#define DATA_MAGIC  0x50524B32   /* marks a valid parking.dat of this version */

#define FREE      0
#define OCCUPIED  1
#define RESERVED  2

#define BIKE  1
#define CAR   2
#define TRUCK 3

const int RATE[4] = {0, 10, 20, 40};

struct Slot {
    int  slotNo;
    int  type;
    int  status;           
    char vehicleNo[16];
    int  entryHour, entryMin;
};

struct ParkingLot {
    int  magic;
    struct Slot slots[TOTAL_SLOTS];
    int  vehiclesServed;
    int  revenue;          /* whole rupees */
};


int readInt(const char *prompt, int lo, int hi) {
    char buf[64], extra;
    int v;
    while (1) {
        printf("%s", prompt);
        if (fgets(buf, sizeof buf, stdin) == NULL)
            exit(0);
        if (sscanf(buf, "%d %c", &v, &extra) == 1 && v >= lo && v <= hi)
            return v;
        printf("Invalid input. Enter a number between %d and %d.\n", lo, hi);
    }
}

void readVehicleNo(char *out) {
    char buf[64];
    int i, ok;
    while (1) {
        printf("Enter vehicle number (e.g. TN01AB1234): ");
        if (fgets(buf, sizeof buf, stdin) == NULL)
            exit(0);
        buf[strcspn(buf, "\r\n")] = '\0';
        ok = (strlen(buf) >= 4 && strlen(buf) <= 15);
        for (i = 0; buf[i] != '\0' && ok; i++) {
            if (!isalnum((unsigned char)buf[i]) && buf[i] != '-')
                ok = 0;
            buf[i] = (char)toupper((unsigned char)buf[i]);
        }
        if (ok) {
            strcpy(out, buf);
            return;
        }
        printf("Invalid vehicle number. Use 4-15 letters/digits.\n");
    }
}

void readTime(const char *label, int *h, int *m) {
    printf("%s\n", label);
    *h = readInt("  Hour   (0-23): ", 0, 23);
    *m = readInt("  Minute (0-59): ", 0, 59);
}

const char *typeName(int t) {
    switch (t) {
        case BIKE:  return "Bike";
        case CAR:   return "Car";
        case TRUCK: return "Truck";
    }
    return "?";
}

const char *statusName(int s) {
    switch (s) {
        case FREE:     return "Free";
        case OCCUPIED: return "Occupied";
        case RESERVED: return "Reserved";
    }
    return "?";
}

int readType(void) {
    printf("Vehicle type: 1. Bike  2. Car  3. Truck\n");
    return readInt("Enter type: ", 1, 3);
}

void initLot(struct ParkingLot *lot) {
    int i;
    memset(lot, 0, sizeof *lot);
    lot->magic = DATA_MAGIC;
    for (i = 0; i < TOTAL_SLOTS; i++) {
        lot->slots[i].slotNo = i + 1;
        if (i < 5)       lot->slots[i].type = BIKE;   
        else if (i < 15) lot->slots[i].type = CAR;    
        else             lot->slots[i].type = TRUCK;  
        lot->slots[i].status = FREE;
    }
}

void saveLot(const struct ParkingLot *lot) {
    FILE *fp = fopen(DATA_FILE, "wb");
    if (fp == NULL) {
        printf("Warning: could not save data to file.\n");
        return;
    }
    fwrite(lot, sizeof *lot, 1, fp);
    fclose(fp);
}

/* Returns 1 if the loaded data looks sane, 0 if it is corrupted or old. */
int lotIsValid(struct ParkingLot *lot) {
    int i, expectedType;
    struct Slot *s;

    if (lot->magic != DATA_MAGIC || lot->vehiclesServed < 0 || lot->revenue < 0)
        return 0;
    for (i = 0; i < TOTAL_SLOTS; i++) {
        s = &lot->slots[i];
        expectedType = (i < 5) ? BIKE : (i < 15) ? CAR : TRUCK;
        if (s->slotNo != i + 1 || s->type != expectedType)
            return 0;
        if (s->status < FREE || s->status > RESERVED)
            return 0;
        s->vehicleNo[sizeof s->vehicleNo - 1] = '\0';
        if (s->status != FREE && strlen(s->vehicleNo) < 4)
            return 0;
        if (s->status == OCCUPIED &&
            (s->entryHour < 0 || s->entryHour > 23 ||
             s->entryMin < 0 || s->entryMin > 59))
            return 0;
    }
    return 1;
}

void loadLot(struct ParkingLot *lot) {
    FILE *fp = fopen(DATA_FILE, "rb");
    if (fp != NULL) {
        if (fread(lot, sizeof *lot, 1, fp) == 1 && lotIsValid(lot)) {
            fclose(fp);
            printf("Previous parking data loaded.\n");
            return;
        }
        fclose(fp);
        printf("Saved data was unreadable or from an older version. Ignoring it.\n");
    }
    initLot(lot);
    printf("Starting with an empty parking lot.\n");
}

struct Slot *findFreeSlot(struct ParkingLot *lot, int type) {
    int i;
    for (i = 0; i < TOTAL_SLOTS; i++)
        if (lot->slots[i].type == type && lot->slots[i].status == FREE)
            return &lot->slots[i];
    return NULL;
}

struct Slot *findByVehicle(struct ParkingLot *lot, const char *vno, int status) {
    int i;
    for (i = 0; i < TOTAL_SLOTS; i++)
        if (lot->slots[i].status == status &&
            strcmp(lot->slots[i].vehicleNo, vno) == 0)
            return &lot->slots[i];
    return NULL;
}

void clearSlot(struct Slot *s) {
    s->status = FREE;
    s->vehicleNo[0] = '\0';
    s->entryHour = s->entryMin = 0;
}

void parkVehicle(struct ParkingLot *lot) {
    char vno[16];
    struct Slot *s;
    int type, h, m;

    readVehicleNo(vno);
    if (findByVehicle(lot, vno, OCCUPIED) != NULL) {
        printf("This vehicle is already parked.\n");
        return;
    }

    s = findByVehicle(lot, vno, RESERVED);
    if (s != NULL) {
        printf("Reservation found. Using reserved slot %d (%s).\n",
               s->slotNo, typeName(s->type));
    } else {
        type = readType();
        s = findFreeSlot(lot, type);
        if (s == NULL) {
            printf("Sorry, no free %s slot available.\n", typeName(type));
            return;
        }
    }

    readTime("Enter entry time:", &h, &m);
    s->status = OCCUPIED;
    strcpy(s->vehicleNo, vno);
    s->entryHour = h;
    s->entryMin = m;
    saveLot(lot);
    printf("Vehicle %s parked at slot %d (%s) at %02d:%02d.\n",
           vno, s->slotNo, typeName(s->type), h, m);
}

void exitVehicle(struct ParkingLot *lot) {
    char vno[16];
    struct Slot *s;
    int h, m, minutes, hours, fee, nextDay = 0;

    readVehicleNo(vno);
    s = findByVehicle(lot, vno, OCCUPIED);
    if (s == NULL) {
        printf("No parked vehicle found with number %s.\n", vno);
        return;
    }

    readTime("Enter exit time:", &h, &m);
    minutes = (h * 60 + m) - (s->entryHour * 60 + s->entryMin);
    if (minutes < 0) {              /* exit is earlier on the clock: next day */
        minutes += 24 * 60;
        nextDay = 1;
    }

    hours = (minutes + 59) / 60;      
    if (hours == 0)
        hours = 1;                    
    fee = hours * RATE[s->type];

    printf("\n------ PARKING BILL ------\n");
    printf("Vehicle No : %s\n", s->vehicleNo);
    printf("Type       : %s\n", typeName(s->type));
    printf("Slot       : %d\n", s->slotNo);
    printf("Entry      : %02d:%02d\n", s->entryHour, s->entryMin);
    printf("Exit       : %02d:%02d%s\n", h, m, nextDay ? " (next day)" : "");
    printf("Duration   : %d min (billed %d hr @ Rs.%d)\n",
           minutes, hours, RATE[s->type]);
    printf("Amount     : Rs.%d\n", fee);
    printf("--------------------------\n");

    lot->revenue += fee;
    lot->vehiclesServed++;
    clearSlot(s);
    saveLot(lot);
}

void viewSlots(const struct ParkingLot *lot) {
    int i;
    const struct Slot *s;
    printf("\n%-5s %-7s %-10s %-15s %s\n",
           "Slot", "Type", "Status", "Vehicle No", "Entry");
    printf("---------------------------------------------------\n");
    for (i = 0; i < TOTAL_SLOTS; i++) {
        s = &lot->slots[i];
        printf("%-5d %-7s %-10s %-15s ",
               s->slotNo, typeName(s->type), statusName(s->status),
               s->status == FREE ? "-" : s->vehicleNo);
        if (s->status == OCCUPIED)
            printf("%02d:%02d\n", s->entryHour, s->entryMin);
        else
            printf("-\n");
    }
}

void searchVehicle(struct ParkingLot *lot) {
    char vno[16];
    struct Slot *s;

    readVehicleNo(vno);
    s = findByVehicle(lot, vno, OCCUPIED);
    if (s != NULL) {
        printf("Vehicle %s is parked at slot %d (%s), entry time %02d:%02d.\n",
               s->vehicleNo, s->slotNo, typeName(s->type),
               s->entryHour, s->entryMin);
        return;
    }
    s = findByVehicle(lot, vno, RESERVED);
    if (s != NULL)
        printf("Vehicle %s has reserved slot %d (%s) but has not arrived.\n",
               s->vehicleNo, s->slotNo, typeName(s->type));
    else
        printf("Vehicle %s not found.\n", vno);
}

void viewAvailable(const struct ParkingLot *lot) {
    int t, i, count;
    printf("\n--- AVAILABLE SLOTS ---\n");
    for (t = BIKE; t <= TRUCK; t++) {
        count = 0;
        printf("%-6s: ", typeName(t));
        for (i = 0; i < TOTAL_SLOTS; i++) {
            if (lot->slots[i].type == t && lot->slots[i].status == FREE) {
                printf("%d ", lot->slots[i].slotNo);
                count++;
            }
        }
        if (count == 0)
            printf("none");
        printf("  (%d free)\n", count);
    }
}

void reserveSlot(struct ParkingLot *lot) {
    char vno[16];
    struct Slot *s;
    int type;

    readVehicleNo(vno);
    if (findByVehicle(lot, vno, OCCUPIED) != NULL ||
        findByVehicle(lot, vno, RESERVED) != NULL) {
        printf("This vehicle is already parked or has a reservation.\n");
        return;
    }
    type = readType();
    s = findFreeSlot(lot, type);
    if (s == NULL) {
        printf("Sorry, no free %s slot to reserve.\n", typeName(type));
        return;
    }
    s->status = RESERVED;
    strcpy(s->vehicleNo, vno);
    saveLot(lot);
    printf("Slot %d (%s) reserved for %s.\n", s->slotNo, typeName(type), vno);
}

void cancelReservation(struct ParkingLot *lot) {
    char vno[16];
    struct Slot *s;

    readVehicleNo(vno);
    s = findByVehicle(lot, vno, RESERVED);
    if (s == NULL) {
        printf("No reservation found for %s.\n", vno);
        return;
    }
    printf("Reservation for slot %d cancelled.\n", s->slotNo);
    clearSlot(s);
    saveLot(lot);
}

void showSummary(const struct ParkingLot *lot) {
    int i, occ = 0, res = 0, fre = 0;
    for (i = 0; i < TOTAL_SLOTS; i++) {
        if (lot->slots[i].status == OCCUPIED)      occ++;
        else if (lot->slots[i].status == RESERVED) res++;
        else                                       fre++;
    }
    printf("\n--- PARKING SUMMARY ---\n");
    printf("Total slots       : %d\n", TOTAL_SLOTS);
    printf("Occupied          : %d\n", occ);
    printf("Reserved          : %d\n", res);
    printf("Free              : %d\n", fre);
    printf("Occupancy         : %.1f%%\n", occ * 100.0 / TOTAL_SLOTS);
    printf("Vehicles served   : %d\n", lot->vehiclesServed);
    printf("Total revenue     : Rs.%d\n", lot->revenue);
}

int main(void) {
    struct ParkingLot lot;
    int choice;

    loadLot(&lot);

    do {
        printf("\n===== SMART PARKING MANAGEMENT SYSTEM =====\n");
        printf("1. Park Vehicle\n");
        printf("2. Exit Vehicle and Generate Bill\n");
        printf("3. View All Slots\n");
        printf("4. Search Vehicle\n");
        printf("5. View Available Slots\n");
        printf("6. Reserve a Slot\n");
        printf("7. Cancel Reservation\n");
        printf("8. Parking Summary and Revenue\n");
        printf("9. Exit\n");
        choice = readInt("Enter your choice: ", 1, 9);

        switch (choice) {
            case 1: parkVehicle(&lot);        break;
            case 2: exitVehicle(&lot);        break;
            case 3: viewSlots(&lot);          break;
            case 4: searchVehicle(&lot);      break;
            case 5: viewAvailable(&lot);      break;
            case 6: reserveSlot(&lot);        break;
            case 7: cancelReservation(&lot);  break;
            case 8: showSummary(&lot);        break;
            case 9: printf("Data saved. Thank you for using the system!\n");
                    break;
        }
    } while (choice != 9);

    saveLot(&lot);
    return 0;
}
