# Smart Parking Management System

A console program written in C that manages a small parking lot: it allocates a free slot by vehicle type, records entry times, reserves slots, calculates the parking fee when a vehicle leaves, and reports occupancy and revenue. All data is saved to a file, so nothing is lost when the program closes. It is built as a learning project to practise structures, arrays, pointers, functions, file handling and input validation.

**Course:** CS25C11 – Programming in C Laboratory
**Department:** Computer Science and Engineering, St Joseph's College of Engineering
**Section:** B.E CSE-AML | **Academic Year:** 2026-2030

## Features

- Park a vehicle with automatic slot allocation by vehicle type
- Exit a vehicle and print a parking bill, including stays that go past midnight
- View every slot with its type, status, vehicle number and entry time
- Search for a vehicle by its number and see where it is parked
- View the free slots of each vehicle type
- Reserve a slot in advance and cancel a reservation
- Parking summary: free, occupied and reserved slots, occupancy percentage, vehicles served and total revenue
- Saves data automatically to `parking.dat` after every change, and checks the file when loading it so a corrupted or outdated file is ignored instead of causing wrong results
- Rejects invalid vehicle numbers, times and menu choices, and asks again
- Exits cleanly when the input ends

## Requirements

- A C compiler such as `gcc` or `clang`
- A terminal

No extra libraries are needed. The program uses only `stdio.h`, `stdlib.h`, `string.h` and `ctype.h`.

## Building

```bash
gcc parking.c -o parking -Wall -Wextra
```

On Windows with MinGW:

```bash
gcc parking.c -o parking.exe -Wall -Wextra
```

A successful build prints nothing.

## Running

On Linux or macOS:

```bash
./parking
```

On Windows:

```bash
parking.exe
```

The program creates `parking.dat` in the folder you run it from.

## Parking Lot Layout and Rates

| Vehicle Type | Slot Numbers | Number of Slots | Rate per Hour |
|--------------|--------------|-----------------|---------------|
| Bike         | 1 – 5        | 5               | Rs.10         |
| Car          | 6 – 15       | 10              | Rs.20         |
| Truck        | 16 – 20      | 5               | Rs.40         |

The time parked is rounded up to the next full hour, and a minimum of one hour is always charged. If the exit time is earlier on the clock than the entry time, the vehicle is treated as leaving the next day (for example, entry 23:30 and exit 01:10 is 100 minutes).

## Menu

```
===== SMART PARKING MANAGEMENT SYSTEM =====
1. Park Vehicle
2. Exit Vehicle and Generate Bill
3. View All Slots
4. Search Vehicle
5. View Available Slots
6. Reserve a Slot
7. Cancel Reservation
8. Parking Summary and Revenue
9. Exit
Enter your choice:
```

| Option | What it asks for | What it does |
|--------|------------------|--------------|
| 1 | Vehicle number, vehicle type, entry time | Parks the vehicle in the first free slot of its type. If the vehicle has a reservation, its reserved slot is used and the type is not asked. |
| 2 | Vehicle number, exit time | Prints the bill, adds the fee to the revenue and frees the slot. An exit time earlier than the entry time is billed as the next day. |
| 3 | Nothing | Shows a table of all 20 slots with their status. |
| 4 | Vehicle number | Shows the slot and entry time of a parked vehicle, or its reserved slot if it has not arrived yet. |
| 5 | Nothing | Lists the free slot numbers for bikes, cars and trucks with counts. |
| 6 | Vehicle number, vehicle type | Holds a free slot of that type for the vehicle. |
| 7 | Vehicle number | Cancels the reservation and frees the slot. |
| 8 | Nothing | Shows the occupancy and revenue summary. |
| 9 | Nothing | Saves the data and exits. |

## Sample Session

![Sample session of the Smart Parking Management System](docs/sample-session.png)

The same session as text:

```
Enter your choice: 1
Enter vehicle number (e.g. TN01AB1234): TN01AB1234
Vehicle type: 1. Bike  2. Car  3. Truck
Enter type: 2
Enter entry time:
  Hour   (0-23): 9
  Minute (0-59): 30
Vehicle TN01AB1234 parked at slot 6 (Car) at 09:30.

Enter your choice: 2
Enter vehicle number (e.g. TN01AB1234): TN01AB1234
Enter exit time:
  Hour   (0-23): 12
  Minute (0-59): 15

------ PARKING BILL ------
Vehicle No : TN01AB1234
Type       : Car
Slot       : 6
Entry      : 09:30
Exit       : 12:15
Duration   : 165 min (billed 3 hr @ Rs.20)
Amount     : Rs.60
--------------------------
```

## How It Works

- Each slot is stored in a `struct Slot` (slot number, type, status, vehicle number, entry time). All 20 slots, the number of vehicles served and the revenue are grouped in a `struct ParkingLot`.
- `findFreeSlot()` searches the array for the first free slot of a given type and returns a **pointer** to it, or `NULL` if none is free.
- `findByVehicle()` searches for a vehicle number with a given status (occupied or reserved) and also returns a pointer or `NULL`. The `->` operator is then used to read or change the slot directly.
- The lot is passed to every function by pointer, so the functions change the original data instead of a copy.
- The fee is calculated as: billed hours = (minutes + 59) / 60 using integer division, with a minimum of 1 hour. Fee = billed hours × rate per hour. For example, 165 minutes in a car slot gives 3 hours, so 3 × 20 = Rs.60.
- `saveLot()` writes the whole lot to `parking.dat` with `fwrite()` after every change, and `loadLot()` reads it back with `fread()` when the program starts. The lot starts with a magic number, and `lotIsValid()` checks it along with the slot numbers, types, statuses, vehicle numbers and entry times. If anything is wrong, or the file comes from an older version of the program, the file is ignored and the program starts with an empty lot.
- The revenue is stored as a whole number of rupees (`int`), because every fee is a whole number.
- All numbers are read with `fgets()` and `sscanf()` and checked against a range, so letters or out-of-range values cannot crash the program.
- The main loop repeats the menu until you choose 9.

## Input Rules

- **Menu choice:** a whole number from 1 to 9.
- **Vehicle number:** 4 to 15 characters, letters, digits and hyphens only, with no spaces. Lowercase letters are converted to uppercase, so `tn01ab1234` and `TN01AB1234` are the same vehicle.
- **Vehicle type:** 1 for Bike, 2 for Car, 3 for Truck.
- **Time:** hour from 0 to 23 and minute from 0 to 59, entered one at a time.
- Wrong input prints a message and asks the same question again.

## Resetting the Data

Close the program and delete `parking.dat`. The next run starts with an empty lot. If you change the slot count or the structures in the code, an old `parking.dat` is detected and ignored, but it is still cleaner to delete it before running again.

## Known Limitations

- The number of slots is fixed at 20.
- Entry and exit times are typed in by hand. An exit time earlier than the entry time is treated as the next day, so a stay of more than 24 hours cannot be billed correctly.
- A reservation has no time limit and no charge.
- Each vehicle number can be parked or reserved only once at a time.
- Text interface only. There is no database, sensor or payment system.
- `parking.dat` is a binary file and may not work if copied to a computer with a different compiler or operating system.

## Troubleshooting

| Problem | Likely cause | Fix |
|---------|--------------|-----|
| `Invalid input. Enter a number between 1 and 9.` | The menu input is not a number from 1 to 9. | Type a number from 1 to 9. |
| `Invalid vehicle number. Use 4-15 letters/digits.` | The number is too short or long, or has spaces or symbols. | Enter it without spaces, for example `TN01AB1234`. |
| `This vehicle is already parked.` | The same vehicle number is already in a slot. | Use option 4 to see where it is, or exit it first with option 2. |
| `No parked vehicle found with number ...` | The vehicle is not parked, or the number was typed wrongly. | Check the number with option 3. |
| `Saved data was unreadable or from an older version. Ignoring it.` | `parking.dat` is corrupted or was made by an older version of the program. | Nothing to do. The program starts with an empty lot and overwrites the file on the next change. |
| `Sorry, no free Truck slot available.` | All slots of that type are taken or reserved. | Free a slot with option 2 or 7, or check option 5. |
| `Warning: could not save data to file.` | The folder is read-only or the disk is full. | Run the program from a folder where you can create files. |
| Old vehicles appear after restarting | `parking.dat` from an earlier run was loaded. | Delete `parking.dat` to start fresh. |

## Project Files

```
README.md                                This file
parking.c                                Source code
LICENSE                                  MIT License
.gitignore                               Keeps the built program and parking.dat out of the repository
docs/sample-session.png                  Screenshot used in this README
```

## License

Released under the MIT License. See the `LICENSE` file.
