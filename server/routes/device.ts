import { Router } from "express";
import { addDevice } from "../controllers/Device.js";
import { authenticator } from "../middlewares/authenticator.js";
const router = Router();
router.post("/add", authenticator,addDevice)
export default router;