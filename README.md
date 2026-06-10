# netScope

netScope is a modern network monitoring and device management application. It provides real-time device status tracking, latency and packet loss logs via ICMP/ping monitoring, and user alert notifications.

## Project Structure

The project is split into two main directories:
- **`client`**: The Next.js frontend application.
- **`server`**: The Express + TypeScript backend server.

---

## 🖥️ Client (Frontend)

Built using **Next.js (App Router)**, **TypeScript**, **Tailwind CSS**, and **Axios**.

### Setup
1. Navigate to the client directory:
   ```bash
   cd client
   ```
2. Install dependencies:
   ```bash
   npm install
   ```
3. Configure environment variables. Create or edit a `.env.local` file:
   ```env
   BASE_URL=http://localhost:8000
   NEXT_PUBLIC_BASE_URL=http://localhost:8000
   ```
4. Run the development server:
   ```bash
   npm run dev
   ```
   The application will be available at [http://localhost:3000](http://localhost:3000).

---

## ⚙️ Server (Backend)

Built using **Express**, **TypeScript**, **Prisma (PostgreSQL)**, **Socket.io**, and **Nodemailer**.

### Setup
1. Navigate to the server directory:
   ```bash
   cd server
   ```
2. Install dependencies:
   ```bash
   npm install
   ```
3. Configure environment variables. Create a `.env` file:
   ```env
   PORT=8000
   DATABASE_URL="postgresql://<username>:<password>@localhost:5432/<db_name>?schema=public"
   NODE_ENV="development"
   JWT_SECRET="your_jwt_secret"
   EMAIL_USER="your_email@gmail.com"
   EMAIL_PASS="your_app_specific_password"
   CLIENT_URL="http://localhost:3000"
   ```
4. Run Prisma migrations to set up the database schema:
   ```bash
   npx prisma migrate dev
   ```
5. Run the development server:
   ```bash
   npm run dev
   ```
   The backend will run on port `8000` (configurable via `PORT` env variable).
