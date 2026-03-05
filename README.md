# Chatroom Application (Client-Server)

**Name:** Sainath Patil
**Date:** March 5, 2026

## Project Description

This project is a **Chatroom Application implemented using C programming and Socket Programming on Linux**.
It follows a **Client-Server architecture** where multiple clients can connect to a central server and communicate with each other.

The application supports **user authentication, group chat, and private chat** between users.
The server manages user accounts, tracks online users, and forwards messages to the appropriate clients.

The project also uses **multithreading (POSIX threads)** so the server can handle multiple clients simultaneously.

## Features

* User **Signup and Login**
* **Group Chat** with all online users
* **Private (Single) Chat** between two users
* **Online/Offline user notifications**
* **Logout functionality**
* Server handles **multiple clients using threads**
* User credentials stored in a **database file**

## Technologies Used

* C Programming
* Linux System Programming
* Socket Programming (TCP)
* POSIX Threads (pthreads)
* File Handling

## Working of the Project

### 1. Server Initialization

* The server starts and creates a **TCP socket**.
* It binds to **port 6969** and waits for client connections.
* The server reads user credentials from **database.txt** at startup.

### 2. Client Connection

* The client creates a socket and connects to the server using the server IP address and port.
* After connection, the client displays the **main menu**.

### 3. Signup

* A new user can create an account.
* The server stores the username and password in **database.txt**.
* If the username already exists, signup fails.

### 4. Login

* The client sends login credentials to the server.
* The server verifies the username and password.
* If valid, the user is added to the **online user list**.

### 5. Online User Notification

* When a user logs in, all other online users receive a **notification**.
* The newly logged-in user also receives the list of already online users.

### 6. Group Chat

* A user can send messages to **all online users**.
* The server forwards the message to every connected client except the sender.

### 7. Single Chat

* A user can send a **private message** to a specific user.
* The server checks if the receiver is online.
* If online, the message is delivered; otherwise the sender receives a failure message.

### 8. Logout

* When a user logs out or disconnects:
* The server removes the user from the **online list**.
* Other users receive a **user offline notification**.

## File Structure

* `server.c` – Server implementation
* `client.c` – Client implementation
* `header.h` – Common header file containing structures and function declarations
* `database.txt` – Stores registered usernames and passwords

## Conclusion

This project demonstrates the implementation of a **multi-user chat system using socket programming in C**. It shows concepts like **TCP communication, multithreading, user authentication, and inter-client messaging**, which are important in network and system programming.
