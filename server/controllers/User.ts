import type { Request, Response } from "express";
import { prisma } from "../lib/prisma.js";
import bcrypt from "bcrypt";
import jwt from "jsonwebtoken";
import { sendOTPEmail } from "../utility/mail.js";

export async function signUp(req: Request, res: Response) {
    try {
        console.log("signUp called");

        const { name, email, password } = req.body;

        const hashedPassword = await bcrypt.hash(password, 10);

        // Generate 6-digit numeric OTP
        const otp = Math.floor(100000 + Math.random() * 900000).toString();
        const otpExpires = new Date(Date.now() + 10 * 60 * 1000); // 10 minutes from now

        const user = await prisma.user.create({
            data: {
                name,
                email,
                password: hashedPassword,
                isVerified: false,
                otp,
                otpExpires,
            },
        });

        // Trigger nodemailer OTP email (asynchronous execution, do not await blocking response)
        sendOTPEmail(email, otp);

        const { password: _, otp: __, otpExpires: ___, ...userWithoutSensitiveData } = user;

        return res.status(201).json({
            message: "Account created successfully. Please verify your email with the OTP sent to your inbox.",
            user: userWithoutSensitiveData,
        });
    } catch (err: any) {
        return res.status(500).json({ message: "Server failure", error: err.message });
    }
}

export async function verifyOTP(req: Request, res: Response) {
    try {
        console.log("verifyOTP called");
        const { email, otp } = req.body;

        const user = await prisma.user.findUnique({
            where: { email },
        });

        if (!user) {
            return res.status(404).json({ message: "User not found" });
        }

        if (user.isVerified) {
            return res.status(400).json({ message: "Email is already verified" });
        }

        const isOtpValid = user.otp === otp;
        const isOtpNotExpired = user.otpExpires && new Date(user.otpExpires) > new Date();

        if (!isOtpValid || !isOtpNotExpired) {
            return res.status(400).json({ message: "Invalid or expired OTP" });
        }

        // OTP is valid: verify user and clear OTP fields
        const updatedUser = await prisma.user.update({
            where: { email },
            data: {
                isVerified: true,
                otp: null,
                otpExpires: null,
            },
        });

        // Generate JWT token
        const jwtSecret = process.env.JWT_SECRET || "default_jwt_secret";
        const token = jwt.sign(
            { id: updatedUser.id, email: updatedUser.email },
            jwtSecret,
            { expiresIn: "7d" }
        );

        // Store JWT token in cookie
        res.cookie("token", token, {
            httpOnly: true,
            secure: process.env.NODE_ENV === "production",
            sameSite: "strict",
            maxAge: 7 * 24 * 60 * 60 * 1000, // 7 days
        });

        const { password: _, otp: __, otpExpires: ___, ...userWithoutSensitiveData } = updatedUser;

        return res.status(200).json({
            message: "Email verified successfully and logged in.",
            user: userWithoutSensitiveData,
        });
    } catch (err: any) {
        return res.status(500).json({ message: "Server failure", error: err.message });
    }
}

export async function login(req: Request, res: Response) {
    try {
        console.log("login called");
        const { email, password } = req.body;

        const user = await prisma.user.findUnique({
            where: { email },
        });

        if (!user) {
            return res.status(400).json({ message: "Invalid email or password" });
        }

        if (!user.isVerified) {
            return res.status(400).json({
                message: "Email is not verified. Please verify your email first before logging in.",
            });
        }

        const isPasswordCorrect = await bcrypt.compare(password, user.password);
        if (!isPasswordCorrect) {
            return res.status(400).json({ message: "Invalid email or password" });
        }

        // Generate JWT token
        const jwtSecret = process.env.JWT_SECRET || "default_jwt_secret";
        const token = jwt.sign(
            { id: user.id, email: user.email },
            jwtSecret,
            { expiresIn: "7d" }
        );

        // Store JWT token in cookie
        res.cookie("token", token, {
            httpOnly: true,
            secure: process.env.NODE_ENV === "production",
            sameSite: "strict",
            maxAge: 7 * 24 * 60 * 60 * 1000, // 7 days
        });

        const { password: _, otp: __, otpExpires: ___, ...userWithoutSensitiveData } = user;

        return res.status(200).json({
            message: "Logged in successfully",
            user: userWithoutSensitiveData,
        });
    } catch (err: any) {
        return res.status(500).json({ message: "Server failure", error: err.message });
    }
}

export async function logout(req: Request, res: Response) {
    try {
        console.log("logout called");
        res.clearCookie("token", {
            httpOnly: true,
            secure: process.env.NODE_ENV === "production",
            sameSite: "strict"
        });
        return res.status(200).json({ message: "Logged out successfully" });
    } catch (err: any) {
        return res.status(500).json({ message: "Server failure", error: err.message });
    }
}

import type { AuthenticatedRequest } from "../middlewares/authenticator.js";

export async function deleteAccount(req: AuthenticatedRequest, res: Response) {
    try {
        console.log("deleteAccount called");
        const userId = req.user?.id;
        if (!userId) {
            return res.status(401).json({ message: "Unauthorized" });
        }

        // Delete user (cascade deletes all related devices, pings, alerts in db)
        await prisma.user.delete({
            where: { id: userId },
        });

        // Clear the token cookie
        res.clearCookie("token", {
            httpOnly: true,
            secure: process.env.NODE_ENV === "production",
            sameSite: "strict"
        });

        return res.status(200).json({ message: "Account and all associated data deleted successfully" });
    } catch (err: any) {
        return res.status(500).json({ message: "Server failure", error: err.message });
    }
}