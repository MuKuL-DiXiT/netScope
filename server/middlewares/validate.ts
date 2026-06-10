import type { Request, Response, NextFunction } from "express";
import { z } from "zod";
import type { ZodSchema } from "zod";
import { prisma } from "../lib/prisma.js";

// Validation schema for Sign Up
export const signUpSchema = z.object({
    name: z.string().min(2, { message: "Name must be at least 2 characters long" }),
    email: z.string().email({ message: "Invalid email format" }),
    password: z.string().min(6, { message: "Password must be at least 6 characters long" }),
});

// Validation schema for OTP Verification
export const verifyOTPSchema = z.object({
    email: z.string().email({ message: "Invalid email format" }),
    otp: z.string().length(6, { message: "OTP must be exactly 6 digits" }),
});

// Validation schema for Login
export const loginSchema = z.object({
    email: z.string().email({ message: "Invalid email format" }),
    password: z.string().min(1, { message: "Password is required" }),
});

// Generic request body validation middleware
export const validateBody = (schema: ZodSchema) => {
    return (req: Request, res: Response, next: NextFunction) => {
        const validation = schema.safeParse(req.body);
        if (!validation.success) {
            return res.status(400).json({
                message: "Validation failed",
                errors: validation.error.flatten().fieldErrors,
            });
        }
        // Replace req.body with the parsed (validated) data
        req.body = validation.data;
        next();
    };
};

// Middleware to check if user already exists
export const checkExistingUser = async (req: Request, res: Response, next: NextFunction) => {
    try {
        const { email } = req.body;
        const userExists = await prisma.user.findFirst({
            where: {
                email,
            },
        });

        if (userExists) {
            return res.status(400).json({
                message: "Email already exists",
            });
        }
        next();
    } catch (err: any) {
        return res.status(500).json({ message: "Server failure", error: err.message });
    }
};
