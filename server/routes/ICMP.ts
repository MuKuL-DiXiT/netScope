import { Router } from "express";
import ping from "../controllers/ICMP.js";
const router = Router();
router.post("/ping", ping);
export default router;