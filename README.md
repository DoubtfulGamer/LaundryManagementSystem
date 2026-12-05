# Laundry Management System

A console-based hostel laundry management application written in C++. It manages students, laundry collections and distributions, outstanding fines, password-based staff access, and maintenance announcements.

## Features

- Password-protected staff login with three attempts
- First-run password setup and masked password entry
- Password encryption before saving to `password.txt`
- Student registration and removal
- Laundry collection records for clothes and bedsheets
- Automatic fine calculation
- Fine tracking and clearing during distribution
- Pending and distributed record management
- Record filtering by status
- Maintenance announcements for collection and distribution rounds
- CSV-based persistent storage
- Runtime polymorphism for collection, distribution, and maintenance services

## How It Works

The application presents an interactive menu. Before the first use, it prompts for a password and stores an encrypted version in `password.txt`.

Data is loaded from and saved to these CSV files:

| File | Purpose |
|---|---|
| `password.txt` | Stores the encrypted login password |
| `students.csv` | Stores registered student numbers and names |
| `records.csv` | Stores laundry submissions and their status |
| `fines.csv` | Stores outstanding student fines |

## Requirements

- Windows operating system
- C++ compiler with C++11 or newer support
- Console environment

The project uses `<windows.h>` and Windows Console API calls for masked password input, so it is designed for Windows.

## Build

From a terminal in the project directory:

```powershell
g++ -std=c++11 main.cpp -o LaundryManagementSystem.exe
```

Run the executable:

```powershell
.\LaundryManagementSystem.exe
```

If you use a different compiler or IDE, compile `main.cpp` as the entry point and include `laundrynamespace.h` from the same directory.

## First Run

1. Start the program.
2. Enter a password when prompted.
3. Restart the program.
4. Enter the same password at login.

The password is hidden as it is typed.

## Menu

```text
1. Send Maintenance Announcement
2. Collection
3. Distribution
4. Add Student
5. Remove Student
6. Display All Fines
7. Filter Records by Status
8. View All Students
9. Verify Records
10. Change Password
0. Exit
```

### Collection

Enter a registered student number, then provide the number of clothes and bedsheets.

Fine rules implemented by the program:

- The first 10 clothes are free.
- Each extra cloth costs Rs. 8.
- Free bedsheets decrease as the number of submitted clothes increases.
- Each extra bedsheet costs Rs. 12.

### Distribution

Enter a registered student number to view pending items and outstanding fines. If a fine is due, it can be marked as paid before or during distribution.

### Record Status

Laundry records are initially marked `Pending`. They can be changed to `Distributed` through distribution or bulk record verification.

## Project Files

| File | Description |
|---|---|
| `main.cpp` | Main menu, database classes, services, authentication, and application logic |
| `laundrynamespace.h` | Configuration constants and shared utility functions |
| `miniprj.cpp` | Earlier or standalone implementation prototype |

## Example CSV Format

`students.csv`

```csv
reg_no,Name
101001,Student Name
```

`records.csv`

```csv
reg_no,cloth_count,bedsheet_count,FineAmount,Date,Status
101001,8,2,0,07Apr2026,Pending
```

`fines.csv`

```csv
reg_no,Name,Fine
101001,Student Name,20
```

## Limitations

- The password uses custom Caesar-style encryption, not a cryptographic password hash. It provides obfuscation rather than strong security.
- CSV data is stored locally and is not suitable for concurrent multi-user access.
- Names containing commas may require additional CSV escaping.
- The implementation is Windows-specific.

## License

No license has been specified for this repository.
