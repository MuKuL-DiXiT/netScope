import type { Response } from "express";
import { prisma } from "../lib/prisma.js";
import { pingHost } from "../utility/pingHost.js";
import type { AuthenticatedRequest } from "../middlewares/authenticator.js";

export async function addDevice(req: AuthenticatedRequest, res: Response) {
    try {
        const { name, hostname, ipAddress } = req.body;

        const userId = req.user?.id;

        if (!ipAddress || !userId) {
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