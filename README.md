#  POP3 Email Server and Client

**Author:** Krsto Zarić  
**Index:** RA229/2020  
**Course:** Međuračunarske komunikacije i računarske mreže 1  
**Faculty:** Faculty of Technical Sciences, University of Novi Sad  

---

##  Project Description

This project demonstrates the implementation of a **POP3 email communication system**, consisting of a **server** and a **client** application, developed in **Microsoft Visual C++**.

The goal was to build a functional POP3 server that communicates with a client using the POP3 protocol over **TCP**, while implementing **Playfair cipher encryption** for secure data exchange.

The project was created as part of the course *“Computer Networks and Inter-Computer Communications 1”* at the Faculty of Technical Sciences, University of Novi Sad.

---

##  System Overview

The system includes two main modules:

###  Server
- Implements a single **finite-state machine** (`SrAuto`) for managing POP3 states.  
- Uses a background thread (`ServerListener`) to handle client requests.  
- Stores user emails in a local **MailBox** directory.  
- Performs **decryption** of incoming messages using the Playfair cipher.

###  Client
- Sends POP3 commands (`USER`, `PASS`, `STAT`, `LIST`, `RETR`, etc.) to the server.  
- Encrypts outgoing data using the Playfair cipher.  
- Displays server responses in a console interface.  

Communication between the client and server uses **WinSock API**.

---

##  Encryption

- The **Playfair cipher** is used for both encryption and decryption.  
- Only uppercase English letters are supported.  
- Special characters (`SPACE`, `+`, `-`, etc.) are encoded alphabetically.  
- Usernames and passwords must contain an **even number of characters**.  

---

##  Testing

Testing was performed locally, running the server and client in separate console windows.

---

### Example Session
**Server:**

[CONNECTED] New client connected on port 110
[RECEIVED] USER KRSTO
[RECEIVED] PASS ABCD
[INFO] Authentication successful


**Client:**

[ENCRYPTING] Sending USER command...
[ENCRYPTING] Sending PASS command...
[RESPONSE] +OK Logged in



[ENCRYPTING] Sending USER command...
[ENCRYPTING] Sending PASS command...
[RESPONSE] +OK Logged in


