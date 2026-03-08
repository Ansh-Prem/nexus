# 🚀 NEXUS — High-Performance Full-Stack Roll-Based Chat System

A production-style full-stack chat system built with:

- ⚡ **C++ (Boost.Asio + Boost.Beast)** backend
- 🔐 **JWT authentication (HS256)**
- 🗄 **MongoDB (mongocxx driver)**
- ⚛ **React frontend**
- 🌙 Dark/Light theme support
- 📡 Real-time message polling
- 🧠 Clean layered architecture

---

# 📌 Problem Statement

Most educational or campus environments need:

- Secure roll-number based identity
- Simple peer-to-peer communication
- Fast and scalable backend
- Proper authentication
- Real-time chat ordering
- Clean and modern UI

However, most student chat projects:
- Use low-level frameworks
- Ignore security
- Lack proper database indexing
- Do not scale
- Are poorly structured

---

# 🎯 What NEXUS Solves

NEXUS is a **secure, high-performance chat system** where:

- Users are uniquely identified by roll number
- All communication is authenticated via JWT
- Conversations are stored persistently
- Chat list is sorted by last message time
- Access control prevents unauthorized reading
- Backend is asynchronous and scalable
- Frontend is responsive and modern

---

# 🏗 System Architecture

## High-Level Architecture



React Frontend
↓
REST API (Boost.Beast)
↓
JWT Verification
↓
MongoDB (Users / Chats / Messages)


### Core Design Principles

- Layered Architecture
- Stateless Backend
- Token-based authentication
- Indexed MongoDB queries
- Asynchronous event-driven server
- Separation of concerns

---

# ⚙️ Backend (C++ + Boost)

## 🔹 Technologies Used

- Boost.Asio (Async networking)
- Boost.Beast (HTTP server)
- mongocxx (MongoDB driver)
- nlohmann::json
- JWT (HS256)
- BSON date handling

---

## 🔹 Backend Folder Structure
backend/
src/
main.cpp
server/
handlers/
db/
util/



---

## 🔹 Backend Features

### 1️⃣ Asynchronous HTTP Server
- Non-blocking I/O using Boost.Asio
- Handles multiple clients concurrently
- Event-driven architecture

### 2️⃣ JWT Authentication
- HS256 signature verification
- Bearer token extraction
- Route-level protection

### 3️⃣ MongoDB Persistence
Collections:
- `users`
- `chats`
- `messages`

Indexes:
- Unique rollNo
- Unique email
- Chat sorted by updatedAt
- Message sorted by timestamp

### 4️⃣ Chat Design

Each chat:
- Unique deterministic chatId
- Participants array
- lastMessage
- updatedAt (for sidebar sorting)

Messages:
- chatId
- sender
- receiver
- message
- timestamp

---

## 🔐 Security Model

| Layer | Security |
|-------|----------|
| Authentication | JWT required for protected routes |
| Authorization | Token roll must match sender |
| Access Control | Only participants can read messages |
| Data Validation | Required fields checked |
| Mongo Safety | Unique indexes prevent duplicates |

---

# 📡 REST API Endpoints

## 🔹 Authentication

### POST `/register`
Registers a new user.

### POST `/login`
Returns JWT token.

---

## 🔹 Chat

### POST `/start-chat`
Creates chat between two rolls.

Body:
```json
{
  "senderRoll": "2301CS01",
  "receiverRoll": "2301CS02"
}


POST /send-message

Sends a message.
{
  "sender": "2301CS01",
  "receiver": "2301CS02",
  "message": "Hello"
}

GET /messages/{roll1}/{roll2}

Returns conversation between two users.

GET /chat-list/{roll}

Returns sidebar chat list sorted by latest message.



⚛ Frontend (React)
🔹 Technologies Used

React (Functional components)

Context API (Auth + Theme)

Fetch API

Polling every 4 seconds

Mongo Extended JSON date parsing

🔹 Frontend Folder Structure

frontend/
  src/
    components/
    context/
    services/
    pages/
    styles/

🧠 Engineering Design Decisions
Why C++ Backend?

High performance

Full control over memory

Async event loop scalability

Production-level networking

Why Boost.Beast?

Full HTTP protocol support

Integrated with Boost.Asio

Clean separation of request and response

Why Store updatedAt in Chat?

Avoid scanning entire messages collection for sidebar sorting.

Why Deterministic Chat ID?

Prevents duplicate chat creation.

Why Polling Instead of WebSockets?

Simplicity and predictable server load.

🚀 How To Run
1️⃣ Backend Setup
Install Dependencies

Boost

MongoDB

mongocxx driver

Build
cd backend
mkdir build
cd build
cmake ..
cmake --build . -j
Run
./nexus

Server runs on:

http://localhost:8080
2️⃣ Frontend Setup
cd frontend
npm install
npm run dev

Open:

http://localhost:5173
🧪 Testing Guide

Register two users

Login

Start chat

Send messages

Observe sidebar sorting

Open in two browser windows

Confirm polling updates

📊 Performance Considerations

Indexed queries

No full collection scans

Upsert instead of duplicate insert

Async server model

Stateless token-based requests

🧩 Advanced Improvements (Future Work)

WebSocket real-time push

Pagination

Read receipts

Redis caching

Refresh tokens

Docker deployment

CI/CD pipeline

Rate limiting

Unit tests


📌 Resume Highlights

Built high-performance async HTTP server in C++

Designed JWT-based authentication from scratch

Implemented MongoDB indexing strategy

Developed full-stack real-time chat system

Engineered layered architecture with clean separation of concerns

Integrated React frontend with secure backend

🏁 Conclusion

NEXUS demonstrates:

Advanced C++ systems programming

RESTful API design

Secure authentication

MongoDB performance optimization

Modern frontend integration

Full-stack engineering maturity

This is not a toy project —
This is a production-style system built from scratch.



👨‍💻 Author

ANSH PREM


