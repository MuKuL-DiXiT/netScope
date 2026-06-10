import { Router } from "express";
import ping from "../controllers/ICMP.js";
import { authenticator } from "../middlewares/authenticator.js";
const router = Router();
router.post("/ping", authenticator, ping);
export default router;