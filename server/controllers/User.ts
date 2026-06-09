import type { Request, Response } from "express";
import { prisma } from "../lib/prisma.js";

export async function userCreation(req: Request, res: Response) {
    try {
        console.log("userCreation called");
        const { name, email, password } = req.body;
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
        const user = await prisma.user.create({ data: { name, email, password } })
        return res.status(200).json({ message: "Account created successfully", user })
    } catch (err: any) {
        return res.json({ message: "server faliur", err: err.message });
    }
}