# Bank Management System

A small command-line bank account in C. It was built in 2024 as a first-year **team project** by [zena-learngithub](https://github.com/zena-learngithub) and me, Omer Kamal, to practise file handling, input checking and program structure. It manages one account, protected by a PIN, and keeps the balance in a text file between runs. The first version is kept in the history as it was committed.

## What it does

- Deposit money
- Withdraw money (refused, with the file left unchanged, if the balance is too low)
- Check the balance
- Ask for the PIN before every operation, and exit after 3 wrong PINs in one session

Amounts are stored in whole cents, so values like 99.50 are never rounded. An amount must be greater than 0 and have at most two decimals.

## Build and run

You need a C compiler such as GCC (MinGW on Windows).

```
git clone https://github.com/Omer123tt/bank_management_system.git
cd bank_management_system
gcc -Wall -Wextra -std=c11 main.c -o bank
./bank
```

On Windows, run `bank.exe`. The program reads its two data files from the folder it is started in, so run it from the project folder.

You can also open `bank_management_system.cbp` in Code::Blocks and build it there.

## Test account

The PIN for the test account is **1929** and the starting balance is 15000.00. Change them by editing the two data files.

## Files

```
bank_management_system/
├── main.c                       the whole program
├── bank_management_system.cbp   Code::Blocks project file
├── bank_user_data.txt           the account PIN
├── saved_money.txt              the balance, for example 15000.00
└── README.md
```

## What I changed (2026)

- **Withdraw bug:** the balance file was opened for writing before the balance was checked, so a withdrawal with too little money wiped the stored balance. The balance is now checked first and the file is only rewritten after a successful withdrawal.
- **Input:** every `scanf` was replaced with length-limited line reading and strict checks, so long input, letters, negative numbers and amounts with more than two decimals are rejected instead of misread.
- **Correctness:** money is kept in whole cents instead of `float`, every function returns a value, every file is closed, and errors are shown with a clear message.
- **PIN:** the program exits after 3 wrong PINs and never prints the PIN.
- **Text:** fixed the typos in the menu and messages ("Diposite", "WrongPIN", "Your have").
- **Added:** a `.gitignore` for build output and this README.

## Security notes

This is a learning project, not a real banking system.

- The PIN is stored in plain text in `bank_user_data.txt`, and the balance in a plain file anyone with access to the folder can edit.
- The PIN is visible on screen while you type it.
- A real system would store only a salted hash of the PIN (for example with Argon2 or bcrypt), keep secrets and balances out of plain files, and record every transaction.

What the program does to stay safe within those limits:

- All input is read with a fixed length limit, so long input cannot overflow a buffer.
- Every input is checked before use; letters, negative numbers and amounts with more than two decimals are rejected.
- After 3 wrong PINs the program exits.
- The PIN is never printed, and it is compared in a way that does not stop early at the first wrong digit.
- The balance file is only rewritten after a withdrawal has been checked, and the in-memory balance only changes if the file was saved.
