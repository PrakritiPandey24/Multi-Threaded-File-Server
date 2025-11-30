# Multi-Threaded File Server (C)

A beginner-level file server implemented in C.  
It supports two basic operations between a client and server:

- **GET filename** — download a file from the server  
- **PUT filename** — upload a file to the server  

Each client connection runs in its own thread, and all file access is protected using a shared mutex for safety.

---

## Features
- Multi-threaded client handling  
- Very simple GET/PUT protocol  
- Safe file paths (prevents "../" traversal)  
- Files stored inside a `storage/` folder  

---

## Tech Stack
- C (GCC)
- POSIX Threads (pthreads)
- Linux Sockets (TCP)
- File I/O (open, read, write)
- Built and tested on Pop!_OS (Ubuntu-based)

---

## Future Improvements
- Add more file operations (delete, rename, list)
- Support multiple users
- Add an authentication method
- Create a terminal based client program 
