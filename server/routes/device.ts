import { Router } from "express";
import { addDevice } from "../controllers/Device.js";
const router = Router();
router.post("/add", addDevice)
export default router;