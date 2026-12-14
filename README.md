
# Mobile Store Warranty and Service Management System

## Project Description
A console-based C++ application designed to manage mobile phone registrations, warranty verification, and customer service requests.

## Features
1. Register mobile phones with IMEI, model, owner, and purchase date.
2. Check warranty status on a given date.
3. Raise service requests with issue descriptions.
4. Automatically determine warranty coverage.
5. Save service requests in service.txt.
6. View service history using IMEI.
7. Generate unique sequential service request IDs.

## OOP Concepts Used
- Classes and Objects
- Encapsulation
- Constructors
- Const Data Members
- Const Member Functions
- Static Data Members
- File Handling
- Array of Pointers to Objects

## Technologies
- Language: C++
- Compiler: GCC / MinGW
- File Handling: fstream
- Interface: Console

## How to Run

Compile:

```bash
g++ -std=c++11 main.cpp -o MobileStore
```

Run on Windows:

```bash
MobileStore.exe
```

## Files
- main.cpp - Main source code
- service.txt - Stores service request records
- README.md - Project documentation

## Note
Phone registrations are stored in memory during program execution. Service request records are saved permanently in service.txt.
