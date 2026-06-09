import type { Request, Response } from "express";
import { prisma } from "../lib/prisma.js";
import { pingHost } from "../utility/pingHost.js";

export async function addDevice(req: Request, res: Response) {
    try {
        const { name, hostname, ipAddress } = req.body;

        const userId = "cmq6twarx0000pis84ft5bnb4";

        if (!ipAddress) {
            return res.status(400).json({
                message: "Invalid data or no data provided",
            });
        }

        const existingIp = await prisma.device.findFirst({
            where: {
                ipAddress,
                userId,
            },
        });

        if (existingIp) {
            return res.status(409).json({
                message: "Device already added",
            });
        }

        const isOnline = await pingHost(ipAddress);

        const device = await prisma.device.create({
            data: {
                name,
                hostname,
                ipAddress,
                status: isOnline ? "ONLINE" : "OFFLINE",
                userId,
            },
        });

        return res.status(201).json({
            success: true,
            message: "Device added successfully",
            device,
        });
    } catch (err: any) {
        return res.status(500).json({
            success: false,
            message: "Server failure",
            error: err.message,
        });
    }
}